"""Configure records bind the overlay lists they read (recipe_cache.RECORD_LISTS), one kind of list at a time."""
import contextlib
import ctypes
import json
import os
import re
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from tools.build import content_cache, mkbuild as B
from tools.build import recipe_cache as R
from gate import overlay_module_gate  # noqa: F401 (installs the import path of the gate modules)

FLAGS, ROWBASE = 'config/overlays/town.as_flags.jsonl', 'config/overlays/town.rowbase.jsonl'
MODULES, PLACEMENTS = 'config/overlays/modules.json', 'config/overlays/module_placements.json'
LINK, EVIDENCE = 'config/link/town/a.json', 'docs/evidence/a.json'
LISTS = (FLAGS, ROWBASE, MODULES, PLACEMENTS, LINK, EVIDENCE)
OTHER = 'config/overlays/town.overlay.yaml'


class RecordListTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        for name in (*LISTS, OTHER, 'src/a.c'):
            self.write(name, 'one')
        self.made = []

    def write(self, name, text):
        (self.root/name).parent.mkdir(parents=True, exist_ok=True)
        (self.root/name).write_text(text)

    def run_cache(self, saved=None):
        """One checkpoint per list, one that reads every list, and one that reads a source only."""
        names = [n for n in content_cache.inventory(self.root, ('src', 'config', 'docs'))]
        cache = R.RecipeCache(self.root, content_cache.hashes(self.root, names), {}, saved)
        self.made = []
        def memo(key, *files, **options):
            def produce():
                self.made.append(key)
                return [(self.root/n).read_text() for n in files]
            return cache.memo(key, produce, **options)
        for name in LISTS:
            memo(name, name)
        memo('all', *LISTS)
        memo('source', 'src/a.c')
        return dict(guard=cache.guard, closure_guard=cache.closure_guard, records=cache.records)

    def test_an_edited_list_makes_only_its_readers_again(self):
        for name in LISTS:
            with self.subTest(name):
                saved = self.run_cache()
                self.write(name, 'two')
                self.run_cache(saved)
                self.assertEqual(self.made, [name, 'all'])

    def test_any_other_configuration_makes_everything_again(self):
        saved = self.run_cache()
        self.run_cache(saved)
        self.assertEqual(self.made, [])
        self.write(OTHER, 'two')
        self.run_cache(saved)
        self.assertEqual(self.made, [*LISTS, 'all', 'source'])

    def test_a_link_list_added_or_removed_reaches_every_reader_of_the_link_lists(self):
        saved = self.run_cache()
        self.write('config/link/dungeon/b.json', 'one')
        again = self.run_cache(saved)
        self.assertEqual(self.made, [LINK, 'all'])
        (self.root/'config/link/dungeon/b.json').unlink()
        self.run_cache(again)
        self.assertEqual(self.made, [LINK, 'all'])

    def test_a_record_names_its_list(self):
        records = self.run_cache()['records']
        for name in LISTS:
            self.assertIn(R.grouped(name), records[name]['inputs'])
            self.assertIn(R.grouped(name), records['all']['inputs'])
            self.assertNotIn(R.grouped(name), records['source']['inputs'])

    def test_declared_dependencies_have_to_name_every_list(self):
        cache = R.RecipeCache(self.root, {}, {})
        read = lambda: (self.root/MODULES).read_text()
        with self.assertRaisesRegex(ValueError, 'without declaring it'):
            cache.memo('model', read, lambda value: [self.root/'src/a.c'])
        self.assertEqual(cache.memo('model', read, lambda value: [self.root/MODULES]), 'one')

    def test_many_names_are_judged_like_one_and_missing_files_are_not_opened(self):
        (self.root/'src/link.c').symlink_to('a.c')
        (self.root/'src/gone.c').symlink_to('nowhere.c')
        names = ['src/a.c', 'src/b.c', 'src', 'none/x.h', 'src/a.c/x.h', 'src/link.c', 'src/gone.c', 'src/../src/a.c']
        safe = names[:-1]
        self.assertEqual(R.RecipeCache.hashes_at(self.root, safe), {n: self.one(n) for n in safe})
        with self.assertRaisesRegex(ValueError, 'unsafe'):
            R.RecipeCache.hashes_at(self.root, names)
        with patch.object(R.RecipeCache, 'hash_at', side_effect=AssertionError):
            self.assertEqual(R.RecipeCache.hashes_at(self.root, ['src/b.c', 'none/x.h']), {'src/b.c': None, 'none/x.h': None})

    def one(self, name):
        try:
            return R.RecipeCache.hash_at(self.root, name)
        except NotADirectoryError:  # a name below a file: absent as well
            return None

    def test_records_written_before_the_lists_left_the_guard_are_not_used(self):
        import gzip
        path = self.root/'old.gz'
        path.write_bytes(gzip.compress(json.dumps(dict(codec=2, guard='x', records={}, artifacts={})).encode()))
        self.assertEqual(R.load(path), {})


class AnnouncementTests(unittest.TestCase):
    """The gate modules decode a list once per process; the second reader has to record it as well."""
    def test_the_second_reader_of_a_decoded_list_records_it(self):
        import overlay_local_gate as gate
        import gate_read_cache as G
        import linklist
        import overlay_as_flags as flags
        import rowbase_identity as regions
        readers = {
            'config/link': lambda: linklist.load(B.ROOT),
            'config/overlays/town.as_flags.jsonl': lambda: flags.evidence_records('town'),
            'config/overlays/town.rowbase.jsonl': lambda: regions._records('town'),
            'config/overlays/town.rodata_owners.jsonl': lambda: gate.rodata_owner('town', 0)}
        with (patch.object(gate, 'ROOT', B.ROOT), patch.object(flags, 'ROOT', B.ROOT), patch.object(regions, 'ROOT', B.ROOT),
              B.announcing(gate)):
            for name, read in readers.items():
                for turn in ('first', 'second'):
                    with self.subTest(name, turn=turn), G.observing() as seen:
                        read()
                    self.assertIn(os.path.join(B.ROOT, name), seen)


def once(name, key):
    """A read that only the first record of a process names, and that decides nothing in the others. Any other input that
    some readers leave out is a fault: a change of it would keep records that used it."""
    families = r'build_ovl/overlays/(\w+?)(?:_engine)?(?:/overlay_first_pass_results\.json)?|config/overlays/(\w+)\.rowbase\.jsonl'
    listed = re.fullmatch(families, name)
    if listed:  # the identity index of a family walks the rows of all five units and keeps those of its own family
        return key.startswith('row:') and (listed[1] or listed[2]) != key.split(':')[1]
    return (name.startswith('build_ovl/layout_flat/') and name.count('/') == 2  # the same walk: which rows have a source
            # the import of the scorer: its files are copies of tools/gate/, which every record's guard covers
            or name in ('build_ovl/config', 'build_ovl/tools', 'build_ovl/toolchain', 'build_ovl/toolchain/compilers')
            or re.fullmatch(r'build_ovl/tools/\w+\.py', name) is not None
            or name == 'ledger')  # the directory of a ledger file that is read once; the guard covers the file


class OnceTests(unittest.TestCase):
    def test_the_identity_index_takes_the_rows_of_its_family_only(self):
        import overlay_as_flags as flags
        import rowbase_identity as regions
        row = dict(func_vram='func_80010000', foff=0x100, size=16, result='MATCH')
        def index(others, landed):
            rows = lambda unit: [row] if unit.evidence_family == 'town' else others
            with (patch.object(regions, '_rows', rows), patch.object(regions, '_stems', lambda unit: landed),
                  patch.object(regions, 'region_for', lambda *a, **k: dict(delta=0x80000000, region='r0')),
                  patch.dict(flags._INDEX_CACHE, clear=True)):
                return flags.identity_index('town')
        alone = index([], set())
        self.assertEqual(list(alone.row_qid), [flags._norm_func_key('func_80010000')])
        self.assertEqual(index([dict(row, foff=0x200)], {'func_80010000'}), alone)

    def test_a_list_of_the_records_own_family_is_never_left_out(self):
        self.assertTrue(once('config/overlays/dungeon.rowbase.jsonl', 'row:main:1:2:3'))
        for name in ('config/overlays/town.rowbase.jsonl', 'build_ovl/overlays/town/overlay_first_pass_results.json',
                     'config/overlays/dungeon.as_flags.jsonl', 'config/link/', 'config/overlays/modules.json', 'src/a.c'):
            self.assertFalse(once(name, 'row:town:1:2:3'), name)
        self.assertFalse(once('build_ovl/overlays/dungeon_engine/overlay_first_pass_results.json', 'row:dungeon:1:2:3'))


def recorded(reverse, out):
    """A configure from nothing that keeps, for each record, the inputs it names. `reverse` turns the order of rows and
    modules round, so that another checkpoint is the first to read each file. No ledger is refused meanwhile, so that a
    reader that would swallow the refusal shows in the files opened, which are kept as well."""
    kept, original, make = {}, B.checkpoint, B.RecipeCache.memo
    def checkpoint(key, *args, **options):
        value = original(key, *args, **options)
        return list(reversed(value)) if reverse and (key == 'modules' or key.startswith('matches:')) else value
    def memo(self, key, *args, **options):
        value = make(self, key, *args, **options)
        if key.split(':')[0] in ('row', 'module', 'matches', 'modules', 'placements', 'graph'):
            kept[key] = sorted(self.records.get(key, {}).get('inputs', ['not kept']))
        return value
    B.checkpoint, B.RecipeCache.memo, B.unread_inputs_enforced = checkpoint, memo, contextlib.nullcontext
    with opened_ledgers(B.ROOT) as seen:
        B.generate(full=True)
    Path(out).write_text(json.dumps(dict(records=kept, opened=sorted(seen))))


@contextlib.contextmanager
def opened_ledgers(root):
    """The files under ledger/ that any process opens meanwhile, python or not, as the kernel reports them (inotify).
    An open that mkbuild.unread_inputs_enforced refuses never reaches the kernel."""
    libc, seen = ctypes.CDLL(None, use_errno=True), set()
    fd = libc.inotify_init1(os.O_NONBLOCK | os.O_CLOEXEC)
    if fd < 0:
        raise OSError(ctypes.get_errno(), 'inotify_init1')
    top = Path(root)/'ledger'
    watched = {}
    for directory in [top, *(d for d in top.rglob('*') if d.is_dir())]:
        number = libc.inotify_add_watch(fd, os.fsencode(directory), 0x20)  # IN_OPEN
        if number < 0:
            raise OSError(ctypes.get_errno(), 'inotify_add_watch', str(directory))
        watched[number] = directory.relative_to(root)
    try:
        yield seen
        while True:
            try:
                data = os.read(fd, 1 << 20)
            except BlockingIOError:
                break
            at = 0
            while at < len(data):
                number, mask, _, size = struct.unpack_from('iIII', data, at)
                if mask & 0x4000:  # IN_Q_OVERFLOW
                    raise OSError('the kernel dropped open events: nothing is known about the ledgers')
                if size and not mask & 0x40000000:  # not IN_ISDIR
                    seen.add(str(watched[number]/os.fsdecode(data[at+16:at+16+size].rstrip(b'\0'))))
                at += 16 + size
    finally:
        os.close(fd)


class OpenedLedgerTests(unittest.TestCase):
    def test_every_process_is_seen(self):
        with tempfile.TemporaryDirectory() as d:
            for name in ('rows.jsonl', 'recipe_trades.jsonl', 'unions.jsonl', 'splits/town.jsonl'):
                (Path(d)/'ledger'/name).parent.mkdir(parents=True, exist_ok=True)
                (Path(d)/'ledger'/name).write_text('{}\n')
            with opened_ledgers(d) as seen:
                subprocess.run(['cat', str(Path(d)/'ledger/unions.jsonl')], stdout=subprocess.DEVNULL, check=True)
                (Path(d)/'ledger/splits/town.jsonl').read_text()
        self.assertEqual(seen, {'ledger/unions.jsonl', 'ledger/splits/town.jsonl'})


@unittest.skipUnless(os.environ.get('AZURE_CONFIGURE_READS') == '1', 'opt-in: two configures from nothing')
class OrderTests(unittest.TestCase):
    def test_records_name_the_same_inputs_whichever_row_comes_first_and_no_unlisted_ledger_is_opened(self):
        env = {k: v for k, v in os.environ.items() if k != 'AZURE_CONFIGURE_READS'}
        # The files that the last configure listed as inputs are bound for all records together; a record names only the
        # others. So the configure of this very tree comes first (nothing to do when it is there).
        subprocess.run([sys.executable, '-c', 'from tools.build import mkbuild; mkbuild.generate()'], cwd=B.ROOT, env=env, check=True)
        with tempfile.TemporaryDirectory() as d:
            runs = []
            for reverse in (True, False):  # the ordinary order last: it leaves an ordinary configure behind
                out = os.path.join(d, str(reverse))
                subprocess.run([sys.executable, '-c', 'from tools.tests.test_configure_reads import recorded; '
                                f'recorded({reverse}, {out!r})'], cwd=B.ROOT, env=env, check=True)
                runs.append(json.loads(Path(out).read_text()))
        for run in runs:
            self.assertIn('ledger/rows.jsonl', run['opened'])
            self.assertEqual([n for n in run['opened'] if B.unread_ledger(n)], [],
                             'ledgers that a configure opens and mkbuild.CONFIGURE_LEDGERS leaves out')
        runs = [run['records'] for run in runs]
        self.assertEqual(set(runs[0]), set(runs[1]))
        differ = {}
        for key in runs[0]:
            for name in set(runs[0][key]) ^ set(runs[1][key]):
                if not once(name, key):
                    differ.setdefault(name, []).append(key)
        self.assertFalse(differ, 'inputs only some of their readers record:\n' + '\n'.join(
            f'{len(k)} {n}: {", ".join(sorted(k)[:3])}' for n, k in sorted(differ.items())))


if __name__ == '__main__':
    unittest.main()
