"""The data alias path runs entirely against a temporary source/config tree."""
import contextlib
import hashlib
import io
import json
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import apply_names as names  # noqa: E402


class DataNamesTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        for sub in ("config", "include", "ledger", "src/town"):
            (self.root / sub).mkdir(parents=True)
        self.table = self.root / "config/names.tsv"
        self.table.write_text("# aliases\n")
        self.journal = self.root / "ledger/names.jsonl"
        self.source = self.root / "src/town/func_80000000.c"
        self.source.write_text("extern int D_80001234;\nint func_80000000(void) { return D_80001234; }\n")
        self.proposed = self.root / "proposed.tsv"
        self.proposed.write_text("0x80001234\tD_80001234\treadableData\tevidence\n")
        self.row = {"id": "town/func_80000000", "container": "town",
                    "func": "func_80000000", "c_path": str(self.source)}

    def run_names(self, *args, verdict=True):
        verified = []

        def check(row, path, include_root=None):
            verified.append((row["id"], Path(path), include_root))
            return {"exact": verdict, "status": "ok", "total": 0 if verdict else 1}

        with mock.patch.object(names, "ROOT", self.root), \
             mock.patch.object(names, "NAMES", self.table), \
             mock.patch.object(names, "INCLUDE", self.root / "include"), \
             mock.patch.object(names, "JOURNAL", self.journal), \
             mock.patch.object(names, "rows", return_value=[self.row]), \
             mock.patch.object(names, "verify", side_effect=check), \
             mock.patch.object(sys, "argv", ["apply_names.py", str(self.proposed), "--data", *args]), \
             contextlib.redirect_stdout(io.StringIO()):
            names.main()
        return verified

    def reviewed(self, name='current_total', stem='', function='func_80000000'):
        self.proposed.write_text('symbol\tsource\tfunction\tnew_name\tevidence\tslot_stem\n'
            f'D_80001234\tsrc/town/func_80000000.c\t{function}\t{name}\treads the total.\t{stem}\n')
        return ('--batch', '--rewrite', '--defer-verification', '--from-readers')

    def reader_sweep(self):
        from name_scope import Location
        sweep = mock.patch('rename_precheck.CalleeSweep')
        instance = sweep.start().return_value
        self.addCleanup(sweep.stop)
        location = Location('town', 256)
        instance.expected.return_value = {location}
        instance.targets.return_value = [('town/engine', location)]
        return instance

    def test_deferred_journal_keeps_evidence_and_replays_once(self):
        self.reader_sweep()
        dest = self.root / 'build/staged_names.jsonl'
        dest.parent.mkdir()
        self.journal.write_text('{"outcome":"applied","old":"prior"}\n')
        before = self.journal.read_bytes()
        args = (*self.reviewed(), '--staging-journal', str(dest))
        self.run_names(*args, '--dry-run')
        self.assertFalse(dest.exists())
        self.run_names(*args, '--apply')
        self.run_names(*args, '--apply')
        rec = json.loads(dest.read_text())
        self.assertEqual(rec['outcome'], 'staged-unverified')
        self.assertEqual(rec['new'], 'current_total')
        self.assertIn(rec['evidence'], self.table.read_text())
        self.assertEqual(before, self.journal.read_bytes())

    def test_staging_path_cannot_replace_history_or_verification(self):
        dest = self.root / 'build/staged_names.jsonl'
        dest.parent.mkdir()
        dest.write_text('{"outcome":"applied"}\n')
        original = self.source.read_bytes(), self.table.read_bytes(), dest.read_bytes()
        with contextlib.redirect_stderr(io.StringIO()):
            for flags in ([], ['--batch', '--rewrite', '--defer-verification']):
                for path in (self.journal, dest):
                    with self.assertRaises(SystemExit):
                        self.run_names(*flags, '--staging-journal', str(path))
        self.assertEqual(original, (self.source.read_bytes(), self.table.read_bytes(), dest.read_bytes()))

    def test_staging_journal_rollback_on_receipt_failure(self):
        self.reader_sweep()
        dest = self.root / 'work' / 'staged_names.jsonl'
        dest.parent.mkdir()
        before = self.source.read_bytes(), self.table.read_bytes()
        with self.assertRaises(OSError):
            self.run_names(*self.reviewed(), '--apply', '--staging-journal', str(dest),
                           '--proof-log', str(dest.parent))
        self.assertEqual(before, (self.source.read_bytes(), self.table.read_bytes()))
        self.assertFalse(dest.exists())
        self.assertFalse(self.journal.exists())

    def test_reviewed_region_needs_one_reader_and_a_stable_scope(self):
        from name_scope import Location
        sweep = self.reader_sweep()
        sweep.reviewed_region.return_value = {Location('town', 256)}
        args = self.reviewed()
        header, row = self.proposed.read_text().splitlines()
        self.proposed.write_text(header + '\tregion_scope\n' + row + '\ttown:0x100\n')
        other = self.source.with_name('other.c')
        other.write_text('int second(void) { return D_80001234; }\n')
        with self.assertRaisesRegex(ValueError, 'single reader'):
            self.run_names(*args, '--apply')
        other.unlink()
        self.run_names(*args, '--apply')
        before = self.table.read_text()
        self.assertIn('\ttown:0x100\n', before)
        self.run_names(*args, '--apply')
        self.assertEqual(self.table.read_text(), before)
        sweep.reviewed_region.return_value = {Location('town', 512)}
        with self.assertRaisesRegex(ValueError, 'reviewed region changed'):
            self.run_names(*args, '--apply')

    def test_region_header_move_excludes_only_declarations(self):
        from name_scope import Location
        sweep = self.reader_sweep()
        sweep.reviewed_region.return_value = {Location('town', 256)}
        args = self.reviewed()
        head, row = self.proposed.read_text().splitlines()
        self.proposed.write_text(head + '\tregion_scope\n' + row + '\ttown:0x100\n')
        (self.root / 'include/town').mkdir()
        (self.root / 'include/town/data.h').write_text('#ifndef DATA_H\n#define DATA_H\n#endif\n')
        h = self.root / 'include/old.h'
        h.write_text('extern int D_80001234;\n#define COUNT D_80001234\n')
        self.source.write_text('#include "old.h"\nint func_80000000(void) { return D_80001234; }\n')
        other = self.source.with_name('peer.c')
        other.write_text('#include "old.h"\nint peer(void) { return 0; }\n')
        paths = self.root / 'scope.json'
        paths.write_text(json.dumps({'current_total': ['src/town/func_80000000.c']}))
        flags = (*args, '--scope-map', str(paths), '--image-data-header', '--apply')
        with self.assertRaisesRegex(ValueError, 'beyond the declaration'):
            self.run_names(*flags)
        h.write_text('extern int D_80001234;\n')
        self.run_names(*flags)
        self.assertEqual(sweep.reviewed_region.call_args.args[-1], {'src/town/func_80000000.c'})
        self.assertNotIn('D_80001234', h.read_text())

    def test_frontend_imports_use_the_main_data_header(self):
        self.reader_sweep()
        args = self.reviewed()
        (self.root / 'src/frontend').mkdir()
        (self.root / 'include/main').mkdir()
        header = self.root / 'include/main/data.h'
        header.write_text('#ifndef MAIN_H\n#define MAIN_H\n#endif\n')
        (self.root / 'include/common.h').write_text('extern int D_80001234;\n')
        path = 'src/frontend/display.c'
        self.source.rename(self.root / path)
        (self.root / path).write_text('#include "common.h"\nint func_80000000(void) { return D_80001234; }\n')
        self.proposed.write_text(self.proposed.read_text().replace('src/town/func_80000000.c', path))
        paths = self.root / 'scope.json'
        paths.write_text(json.dumps({'current_total': [path]}))
        self.run_names(*args, '--scope-map', str(paths), '--image-data-header', '--apply')
        self.assertIn('#include "main/data.h"', (self.root / path).read_text())
        self.assertIn('extern int current_total;', header.read_text())

    def test_home_scope_checks_copy_targets_and_writes_only_the_home(self):
        from name_scope import Location
        sweep = self.reader_sweep()
        home = Location('town', 256)
        sweep.reader_home.return_value = home, {home, Location('town', 512)}
        args = self.reviewed()
        head, row = self.proposed.read_text().splitlines()
        self.proposed.write_text(head + '\thome_scope\n' + row + '\ttown:0x100\n')
        (self.root / 'include/town').mkdir()
        (self.root / 'include/town/data.h').write_text('#ifndef DATA_H\n#define DATA_H\n#endif\n')
        (self.root / 'include/shared.h').write_text('extern int D_80001234;\n')
        self.source.write_text('#include "shared.h"\nint func_80000000(void) { return D_80001234; }\n')
        paths = self.root / 'scope.json'
        paths.write_text(json.dumps({'current_total': ['src/town/func_80000000.c']}))
        flags = (*args, '--scope-map', str(paths), '--image-data-header', '--apply')
        with self.assertRaisesRegex(ValueError, 'one reader'):
            self.run_names(*args, '--apply')
        self.run_names(*flags)
        self.assertTrue(self.table.read_text().endswith('\ttown:0x100\n'))
        self.proposed.write_text(head + '\thome_scope\n' + row + '\ttown:0x200\n')
        with self.assertRaisesRegex(ValueError, 'reader home changed'):
            self.run_names(*flags)

    def test_reader_writes_proven_location_and_replays(self):
        self.reader_sweep()
        args = self.reviewed()
        before = self.source.read_text()
        self.run_names(*args, '--dry-run')
        self.assertEqual(self.source.read_text(), before)
        self.assertEqual(self.table.read_text(), '# aliases\n')
        self.run_names(*args, '--apply')
        self.assertIn('return current_total;', self.source.read_text())
        alias = self.table.read_text()
        self.assertIn('src/town/func_80000000.c: func_80000000 reads the total.\ttown:0x100\n', alias)
        self.run_names(*args, '--apply')
        self.assertEqual(self.table.read_text(), alias)

    def test_reader_rejects_changed_missing_and_unbound_locations(self):
        from name_scope import Location
        sweep = self.reader_sweep()
        args = self.reviewed()
        for loc in (None, Location('town', 512)):
            sweep.targets.return_value = [('town/engine', loc)]
            with self.assertRaisesRegex(ValueError, 'placement'):
                self.run_names(*args, '--apply')
            self.assertEqual(self.table.read_text(), '# aliases\n')
        sweep.targets.return_value = [('town/engine', Location('town', 256))]
        self.run_names(*args, '--apply')
        sweep.expected.return_value = {Location('town', 512)}
        sweep.targets.return_value = [('town/engine', Location('town', 512))]
        with self.assertRaisesRegex(ValueError, 'scope has changed'):
            self.run_names(*args, '--apply')

    def test_reader_rejects_comment_declaration_wrong_function_and_conditional(self):
        self.reader_sweep()
        args = self.reviewed()
        for code in ('return 0; /* D_80001234 */', 'puts("D_80001234");', 'extern int D_80001234;',
                     '\n#if ENABLED\nreturn D_80001234;\n#endif\n'):
            self.source.write_text('extern int D_80001234;\nint func_80000000(void) { ' +
                                   code + ' }\nint other(void) {return D_80001234;}\n')
            with self.assertRaisesRegex(ValueError, 'reader'):
                self.run_names(*args, '--apply')
            self.assertEqual(self.table.read_text(), '# aliases\n')

    def test_reader_refuses_local_or_member_instead_of_the_global(self):
        self.reader_sweep()
        args = self.reviewed()
        for body in ('int D_80001234 = 1; return D_80001234;', 'return p->D_80001234;'):
            self.table.write_text('# aliases\n')
            self.source.write_text('extern int D_80001234;\nint func_80000000(void) { ' + body + ' }\n')
            with self.subTest(body=body), self.assertRaisesRegex(ValueError, 'cited reader'):
                self.run_names(*args, '--apply')

    def test_reader_scope_cannot_hide_an_existing_owner(self):
        self.reader_sweep()
        args = self.reviewed()
        path = self.root / 'paths.json'
        path.write_text(json.dumps({'current_total': ['src/town/func_80000000.c']}))
        original = self.source.read_bytes()
        for suffix in ('', '\ttown:0x100'):
            self.table.write_text('0x80001234\tD_80001234\tother_data\tprior evidence' + suffix + '\n')
            with self.subTest(suffix=suffix), self.assertRaisesRegex(ValueError, 'owner'):
                self.run_names(*args, '--scope-map', str(path), '--apply')
            self.source.write_bytes(original)
        self.table.write_text('0x80001234\tD_80001234\tother_data\tprior evidence\ttown:0x200\n')
        self.run_names(*args, '--scope-map', str(path), '--apply')
        self.assertIn('return current_total;', self.source.read_text())

    def test_reader_checks_secondary_consumers_even_on_replay(self):
        from name_scope import Location
        sweep = self.reader_sweep()
        args = self.reviewed()
        second = self.source.with_name('second.c')
        second.write_text('extern int D_80001234;\nint second(void) { return D_80001234; }\n')

        def placements(file, address):
            return [('town/engine', None if file.endswith('second.c') else Location('town', 256))]

        sweep.targets.side_effect = placements
        with self.assertRaisesRegex(ValueError, 'placement'):
            self.run_names(*args, '--apply')
        sweep.targets.side_effect = None
        self.run_names(*args, '--apply')
        sweep.targets.side_effect = placements
        with self.assertRaisesRegex(ValueError, 'placement'):
            self.run_names(*args, '--apply')

    def test_table_initializer_is_a_placed_reader(self):
        self.reader_sweep()
        args = self.reviewed(function='entries')
        self.source.write_text('extern int D_80001234;\nint *entries[2] = { &D_80001234, 0 };\n'
                               'int func_80000000(void) { return 0; }\n')
        self.run_names(*args, '--dry-run')
        self.assertEqual(self.table.read_text(), '# aliases\n')
        self.run_names(*args, '--apply')
        self.assertIn('int *entries[2] = { &current_total, 0 };', self.source.read_text())
        alias = self.table.read_text()
        self.assertIn('src/town/func_80000000.c: entries reads the total.\ttown:0x100\n', alias)
        self.run_names(*args, '--apply')
        self.assertEqual(self.table.read_text(), alias)

    def test_table_reader_refuses_missing_designator_extern_conditional_and_slots(self):
        self.reader_sweep()
        cases = (
            ('int *entries[2] = { 0, 0 };\nint use(void) { return D_80001234; }\n', 'cited reader'),
            ('struct S { int D_80001234; } entries = { .D_80001234 = 1 };\n'
             'int use(void) { return D_80001234; }\n', 'cited reader'),
            ('extern int *entries[];\nint use(void) { return D_80001234; }\n', 'reader definition'),
            ('#if ENABLED\nint *entries[1] = { &D_80001234 };\n#endif\n', 'reader definition'),
            ('int *entries[1];\nint use(void) { return D_80001234; }\n', 'no initializer'),
        )
        for code, message in cases:
            self.table.write_text('# aliases\n')
            self.source.write_text('extern int D_80001234;\n' + code)
            with self.subTest(code=code), self.assertRaisesRegex(ValueError, message):
                self.run_names(*self.reviewed(function='entries'), '--apply')
            self.assertEqual(self.table.read_text(), '# aliases\n')
        self.source.write_text('extern int D_80001234;\nint *entries[1] = { &D_80001234 };\n')
        with self.assertRaisesRegex(ValueError, 'registering function'):
            self.run_names(*self.reviewed(name='', stem='town_slot', function='entries'), '--apply')

    def key(self, pair='D_80001234:legacy_total', dry_run=False):
        said = []
        with mock.patch.object(names, 'ROOT', self.root), mock.patch.object(names, 'NAMES', self.table):
            code = names.key_legacy_scope(pair, dry_run, out=said.append)
        return code, said

    def test_legacy_row_is_keyed_from_its_own_placement_then_a_second_object_gets_its_row(self):
        from name_scope import Location
        sweep = self.reader_sweep()
        self.source.write_text('extern int legacy_total;\nint func_80000000(void) { return legacy_total; }\n')
        legacy = '0x80001234\tD_80001234\tlegacy_total\tsrc/town/func_80000000.c: func_80000000 reads it\n'
        self.table.write_text('# aliases\n' + legacy)
        self.assertEqual(self.key(dry_run=True)[0], 0)
        self.assertEqual(self.table.read_text(), '# aliases\n' + legacy)
        self.assertEqual(self.key()[0], 0)
        self.assertEqual(self.table.read_text(), '# aliases\n' + legacy.rstrip('\n') + '\ttown:0x100\n')
        code, said = self.key()
        self.assertEqual(code, 2)
        self.assertIn('already has the scope', said[-1])
        # The other object at the same address, read in another image, now gets its own scoped row.
        second = self.source.with_name('second.c')
        second.write_text('extern int D_80001234;\nint second(void) { return D_80001234; }\n')
        sweep.expected.return_value = {Location('town', 512)}
        sweep.targets.side_effect = lambda file, address: [('town/engine', Location(
            'town', 512 if file.endswith('second.c') else 256))]
        self.proposed.write_text('symbol\tsource\tfunction\tnew_name\tevidence\tslot_stem\n'
                                 'D_80001234\tsrc/town/second.c\tsecond\tsecond_total\treads it too.\t\n')
        paths = self.root / 'paths.json'
        paths.write_text(json.dumps({'second_total': ['src/town/second.c']}))
        self.run_names('--batch', '--rewrite', '--defer-verification', '--from-readers', '--apply',
                       '--scope-map', str(paths))
        self.assertIn('return second_total;', second.read_text())
        self.assertIn('return legacy_total;', self.source.read_text())
        self.assertIn('src/town/second.c: second reads it too.\ttown:0x200\n', self.table.read_text())

    def test_legacy_keying_refuses_unresolved_disagreeing_scoped_and_function_rows(self):
        from name_scope import Location
        sweep = self.reader_sweep()
        self.source.write_text('extern int legacy_total;\nint func_80000000(void) { return legacy_total; }\n')
        legacy = '0x80001234\tD_80001234\tlegacy_total\tsrc/town/func_80000000.c: func_80000000 reads it\n'
        cases = []
        sweep.expected.return_value = set()
        cases.append(('D_80001234:legacy_total', legacy, 'does not resolve the address'))
        for pair, row, why in cases:
            self.table.write_text('# aliases\n' + row)
            code, said = self.key(pair)
            self.assertEqual((code, why in said[-1]), (2, True), said)
        sweep.expected.return_value = {Location('town', 256)}
        sweep.targets.return_value = [('town/engine', Location('town', 512))]
        self.table.write_text('# aliases\n' + legacy)
        code, said = self.key()
        self.assertEqual(code, 2)
        self.assertIn('does not resolve D_80001234 to the row', said[-1])
        sweep.targets.return_value = [('town/engine', Location('town', 256))]
        for pair, row, why in (('D_80001234:legacy_total', legacy.rstrip('\n') + '\ttown:0x100\n', 'already has'),
                               ('func_80001234:legacy_total', legacy, 'data rows'),
                               ('D_80001234:other_name', legacy, '0 rows'),
                               ('D_80001234', legacy, 'OLD:NEW')):
            self.table.write_text('# aliases\n' + row)
            code, said = self.key(pair)
            self.assertEqual((code, why in said[-1]), (2, True), said)
            self.assertEqual(self.table.read_text(), '# aliases\n' + row)

    def image_header_case(self):
        """A shared folder header declares the address; another image's source reads another object there."""
        from name_scope import Location
        sweep = self.reader_sweep()
        (self.root / 'ledger/rows.jsonl').write_text('')
        (self.root / 'include/town').mkdir()
        shared = self.root / 'include/town/shared.h'
        shared.write_text('extern int D_80001234[ ];\n')
        data = self.root / 'include/town/data.h'
        data.write_text('#ifndef TOWN_DATA_H\n#define TOWN_DATA_H\nextern int older;\n\n#endif\n')
        self.source.write_text('#include "town/shared.h"\nint func_80000000(void) { return D_80001234[0]; }\n')
        other = self.source.with_name('other_image.c')
        other.write_text('#include "town/shared.h"\n#include "town/data.h"\nint other(void) { return D_80001234[1]; }\n')
        sweep.targets.side_effect = lambda file, address: [('town/engine', Location(
            'town', 512 if file.endswith('other_image.c') else 256))]
        sweep.disagreements.side_effect = lambda old, address, expected, files: [
            f'{file}: resolves {old} elsewhere' for file in sorted(files) if file.endswith('other_image.c')]
        paths = self.root / 'paths.json'
        paths.write_text(json.dumps({'current_total': ['src/town/func_80000000.c']}))
        return shared, data, other, ('--scope-map', str(paths))

    def test_image_data_header_declares_the_scoped_name_and_keeps_the_shared_header(self):
        shared, data, other, scope = self.image_header_case()
        kept = {p: p.read_text() for p in (shared, other)}
        args = self.reviewed()
        with self.assertRaisesRegex(ValueError, 'without a visible declaration|declaration'):
            self.run_names(*args, *scope, '--apply')
        self.assertEqual(self.table.read_text(), '# aliases\n')
        self.run_names(*args, *scope, '--image-data-header', '--dry-run')
        self.assertEqual(self.table.read_text(), '# aliases\n')
        self.run_names(*args, *scope, '--image-data-header', '--apply')
        self.assertEqual(self.source.read_text(), '#include "town/shared.h"\n#include "town/data.h"\n'
                         'int func_80000000(void) { return current_total[0]; }\n')
        self.assertEqual(data.read_text(), '#ifndef TOWN_DATA_H\n#define TOWN_DATA_H\nextern int older;\n'
                         'extern int current_total[];\n\n#endif\n')
        for p, text in kept.items():
            self.assertEqual(p.read_text(), text)
        self.assertIn('\ttown:0x100\n', self.table.read_text())

    def test_image_header_precedes_inline_member_and_preserves_its_includes(self):
        shared, data, other, scope = self.image_header_case()
        index = self.root / 'ledger/layout_inline.jsonl'
        self.source.write_text(self.source.read_text() + '\n/* wrapper */\n')
        def record(piece, offset):
            original = piece.replace(b'town/shared.h', b'shared.h')
            return dict(tu_new=self.source.relative_to(self.root).as_posix(), member_id='town/member',
                        offset=offset, inlined_bytes=len(piece), bytes=len(original),
                        source_sha256=hashlib.sha256(original).hexdigest(), original_includes=['shared.h'])
        member = self.source.read_bytes().split(b'\n/* wrapper */')[0]
        index.write_text(json.dumps(record(member, 0)) + '\n')
        before = index.read_bytes()
        args = (*self.reviewed(), *scope, '--image-data-header')
        self.run_names(*args, '--dry-run')
        self.assertEqual(index.read_bytes(), before)
        self.run_names(*args, '--apply')
        prefix = b'#include "town/data.h"\n'
        updated = member.replace(b'D_80001234', b'current_total')
        self.assertEqual(self.source.read_bytes(), prefix + updated + b'\n/* wrapper */\n')
        self.assertEqual(json.loads(index.read_text()), record(updated, len(prefix)))

    def test_image_data_header_drops_the_shared_address_declaration_with_its_last_use(self):
        shared, data, other, scope = self.image_header_case()
        other.write_text('#include "town/shared.h"\n#include "town/data.h"\nint other(void) { return 0; }\n')
        shared.write_text('/* shared */\nextern int D_80001234[ ];\nextern int kept;\n')
        self.run_names(*self.reviewed(), *scope, '--image-data-header', '--apply')
        self.assertEqual(shared.read_text(), '/* shared */\nextern int kept;\n')
        self.assertIn('extern int current_total[];\n', data.read_text())
        self.assertIn('return current_total[0];', self.source.read_text())

    def test_image_data_header_refuses_header_scopes_missing_header_and_two_views(self):
        shared, data, other, scope = self.image_header_case()
        args = self.reviewed()
        paths = self.root / 'paths.json'
        paths.write_text(json.dumps({'current_total': ['src/town/func_80000000.c', 'include/town/shared.h']}))
        with self.assertRaisesRegex(ValueError, 'sources under src'):
            self.run_names(*args, *scope, '--image-data-header', '--apply')
        paths.write_text(json.dumps({'current_total': ['src/town/func_80000000.c']}))
        self.source.write_text('#include "town/shared.h"\nextern short D_80001234[];\n'
                               'int func_80000000(void) { return D_80001234[0]; }\n')
        with self.assertRaisesRegex(ValueError, '2 visible declaration views'):
            self.run_names(*args, *scope, '--image-data-header', '--apply')
        self.source.write_text('#include "town/shared.h"\nint func_80000000(void) { return D_80001234[0]; }\n')
        shared.write_text('extern int D_80000004, D_80001234[ ];\n')
        with self.assertRaisesRegex(ValueError, '0 visible declaration views'):
            self.run_names(*args, *scope, '--image-data-header', '--apply')
        shared.write_text('extern int D_80001234[ ];\n')
        self.source.write_text('#include "town/shared.h"\nint func_80000000(void) { return D_80001234[0]; }\n')
        data.unlink()
        with self.assertRaisesRegex(ValueError, 'no image data header'):
            self.run_names(*args, *scope, '--image-data-header', '--apply')
        self.assertEqual(self.table.read_text(), '# aliases\n')
        self.assertIn('return D_80001234[0];', self.source.read_text())

    def test_declaration_only_header_gain_does_not_count_its_consumers(self):
        from rename_precheck import declaration_only
        self.assertTrue(declaration_only('extern int a;\n', 'extern int a;\nextern int b[];\n', 'b'))
        self.assertFalse(declaration_only('extern int b;\n', 'extern int b;\n', 'b'))
        self.assertFalse(declaration_only('', 'extern int b;\n#define USE (b + 1)\n', 'b'))
        self.assertFalse(declaration_only('', 'static inline int f(void) { return b; }\nextern int b;\n', 'b'))
        self.assertFalse(declaration_only('', '/* extern int b; */\n', 'b'))

    def test_scoped_review_must_include_the_reader(self):
        self.reader_sweep()
        args = self.reviewed()
        path = self.root / 'paths.json'
        path.write_text(json.dumps({'current_total': ['include/other.h']}))
        with self.assertRaisesRegex(ValueError, 'omits the cited reader'):
            self.run_names(*args, '--scope-map', str(path), '--apply')

    def decoded_sample(self, target='0x80016010'):
        config = self.root / 'config/decoded'
        (config / 'evidence').mkdir(parents=True)
        manifest = config / 'test.json'
        evidence = config / 'evidence/test.tsv'
        unit = dict(source='src/town/func_80000000.c', placement='first', functions=[],
                    bindings={'D_80001234': target})
        manifest.write_text(json.dumps(dict(image='town/test', address='0x80016000', size=128,
            symbols={}, units=[unit], binding_evidence='config/decoded/evidence/test.tsv'), indent=2))
        evidence.write_text('symbol\taddress\tsize\tsha256\nD_80001234\t0x80016010\t4\t-\n')
        return manifest, evidence

    def shared_decoded_sample(self):
        self.reader_sweep()
        (self.root / 'ledger/rows.jsonl').write_text('')
        manifest, evidence = self.decoded_sample()
        image = json.loads(manifest.read_text())
        image['symbols'] = image['units'][0].pop('bindings')
        other = self.source.with_name('other.c')
        other.write_text(self.source.read_text().replace('func_80000000', 'other'))
        image['units'].append(dict(source='src/town/other.c', functions=[]))
        manifest.write_text(json.dumps(image, indent=2))
        self.proposed.write_text('symbol\tnew_name\tevidence\n'
                                 'D_80001234\tcurrent_total\tsrc/town/other.c: reads the total\n')
        return manifest, evidence, other

    def test_ordinary_data_rename_updates_shared_decoded_symbol_and_evidence(self):
        manifest, evidence, other = self.shared_decoded_sample()
        files = manifest, evidence, self.source, other
        before = [p.read_bytes() for p in files]
        args = '--batch', '--rewrite', '--defer-verification'
        self.run_names(*args, '--dry-run')
        self.assertEqual(before, [p.read_bytes() for p in files])
        self.run_names(*args, '--apply')
        self.run_names(*args, '--apply')
        for p, data in zip(files, before):
            self.assertEqual(p.read_bytes(), data.replace(b'D_80001234', b'current_total'))

    def test_shared_external_target_retires_only_its_empty_fallback(self):
        manifest, evidence, other = self.shared_decoded_sample()
        image = json.loads(manifest.read_text())
        image['symbols']['D_80001234'] = '0x80001234'
        manifest.write_text(json.dumps(image))
        header = 'symbol\taddress\tsize\tsha256\n'
        evidence.write_text(header + 'D_80001234\t0x80001234\t0\t-\n')
        args = '--batch', '--rewrite', '--defer-verification'
        self.run_names(*args, '--dry-run')
        self.assertIn('D_80001234', evidence.read_text())
        self.run_names(*args, '--apply')
        self.run_names(*args, '--apply')
        self.assertEqual(evidence.read_text(), header)
        self.assertEqual(json.loads(manifest.read_text())['symbols'], {'current_total': '0x80001234'})

    def test_ordinary_data_rename_refuses_partial_shared_binding_rewrite(self):
        manifest, evidence, other = self.shared_decoded_sample()
        files = manifest, evidence, self.source, other, self.table
        before = [p.read_bytes() for p in files]
        scope = self.root / 'scope.json'
        scope.write_text(json.dumps({'current_total': ['src/town/other.c']}))
        with self.assertRaisesRegex(ValueError, 'partial shared decoded binding rewrite'):
            self.run_names('--batch', '--rewrite', '--defer-verification', '--scope-map', str(scope), '--apply')
        self.assertEqual(before, [p.read_bytes() for p in files])

    def test_decoded_placement_and_evidence_follow_source_only(self):
        self.reader_sweep()
        args = self.reviewed()
        files = self.decoded_sample()
        before = [p.read_bytes() for p in files]
        self.run_names(*args, '--dry-run')
        self.assertEqual(before, [p.read_bytes() for p in files])
        self.run_names(*args, '--apply')
        self.run_names(*args, '--apply')
        for p, data in zip(files, before):
            self.assertEqual(p.read_bytes(), data.replace(b'D_80001234', b'current_total'))

    def test_decoded_import_tracks_the_placed_binding(self):
        from decoded.import_ranges import text_targets
        self.reader_sweep()
        args = self.reviewed()
        manifest, evidence = self.decoded_sample()
        image = json.loads(manifest.read_text())
        image['import_layout'] = dict(text_symbols=[], text_placements=[
            dict(placement='first', symbol='D_80001234')])
        manifest.write_text(json.dumps(image, indent=2))
        before = manifest.read_bytes(), evidence.read_bytes()
        self.run_names(*args, '--dry-run')
        self.assertEqual(before, (manifest.read_bytes(), evidence.read_bytes()))
        self.run_names(*args, '--apply')
        self.run_names(*args, '--apply')
        for p, data in zip((manifest, evidence), before):
            self.assertEqual(p.read_bytes(), data.replace(b'D_80001234', b'current_total'))
        self.assertEqual(text_targets(json.loads(manifest.read_text()), lambda x: int(x, 0)),
                         {('first', 'current_total'): 0x80016010})

    def test_decoded_import_in_a_different_placement_refuses_the_edit(self):
        self.reader_sweep()
        args = self.reviewed()
        manifest, evidence = self.decoded_sample()
        image = json.loads(manifest.read_text())
        image['import_layout'] = dict(text_symbols=[], text_placements=[
            dict(placement='other', symbol='D_80001234')])
        manifest.write_text(json.dumps(image))
        files = manifest, evidence, self.source, self.table
        before = [p.read_bytes() for p in files]
        with self.assertRaisesRegex(ValueError, 'ambiguous decoded import placement'):
            self.run_names(*args, '--apply')
        self.assertEqual(before, [p.read_bytes() for p in files])

    def test_decoded_evidence_disagreement_refuses_the_whole_edit(self):
        self.reader_sweep()
        args = self.reviewed()
        files = (*self.decoded_sample('0x80016014'), self.source, self.table)
        before = [p.read_bytes() for p in files]
        with self.assertRaisesRegex(ValueError, 'binding evidence'):
            self.run_names(*args, '--apply')
        self.assertEqual(before, [p.read_bytes() for p in files])

    def test_decoded_replay_rechecks_already_named_placement(self):
        self.reader_sweep()
        args = self.reviewed()
        manifest, evidence = self.decoded_sample()
        self.run_names(*args, '--apply')
        evidence.write_text(evidence.read_text().replace('0x80016010', '0x80016014'))
        before = manifest.read_bytes(), evidence.read_bytes()
        with self.assertRaisesRegex(ValueError, 'binding identity'):
            self.run_names(*args, '--apply')
        self.assertEqual(before, (manifest.read_bytes(), evidence.read_bytes()))

    def test_slot_roles_require_matching_calls_and_live_stores(self):
        from apply_names_data import SLOT_SOURCE
        self.reader_sweep()
        register = self.root / SLOT_SOURCE
        register.parent.mkdir(parents=True)
        signature = 'void register_object_slot_with_tables(Obj *o, int slot, int a, int b, int c, int d)'
        body = '{o->state_handlers=a; o->indexed_handlers=b; o->animation_tables.as_pps32=c; o->descriptor=d;}'
        args = self.reviewed(name='', stem='shop')
        call = 'register_object_slot_with_tables(o, 4, first, second, D_80001234, last);'
        source = 'extern int D_80001234;\nvoid func_80000000(void) {' + call + '}\n'
        self.source.write_text(source)
        register.write_text(signature + body.replace('=c;', '=d;'))
        with self.assertRaisesRegex(ValueError, 'store changed'):
            self.run_names(*args, '--apply')
        register.write_text(signature + body)
        for expr in ('D_80001234 + 1', 'f(D_80001234)', 'D_80001234, D_80001234'):
            self.source.write_text(source.replace(call, call.replace('D_80001234', expr)))
            with self.assertRaisesRegex(ValueError, 'registration|argument'):
                self.run_names(*args, '--apply')
        self.source.write_text(source)
        self.run_names(*args, '--apply')
        self.run_names(*args, '--apply')
        self.assertIn('second, shop_animation_tables, last', self.source.read_text())
        self.assertEqual(self.table.read_text().count('shop_animation_tables'), 1)

    def test_distinct_aliases_keep_their_lowering_keys_and_asm_label(self):
        from build.name_inputs import table
        self.source.write_text('extern int D_80001234, D_80001234_2;\n'
                               'extern int D_80001234_initial __asm__("D_80001234");\n'
                               'int read(void) { return D_80001234 + D_80001234_2 + D_80001234_initial; }\n')
        self.proposed.write_text('symbol\tnew_name\tevidence\n'
                                 'D_80001234_2\tsecond_total\tSecond view.\n'
                                 'D_80001234_initial\tinitial_total\tInitial view.\n')
        self.run_names('--batch', '--rewrite', '--defer-verification', '--apply')
        self.assertEqual(table(self.table), {'second_total': 'D_80001234_2',
                                             'initial_total': 'D_80001234_initial'})
        self.assertIn('extern int initial_total __asm__("D_80001234");', self.source.read_text())
        self.assertIn('return D_80001234 + second_total + initial_total;', self.source.read_text())
        self.assertIn('0x80001234\tD_80001234_2\t', self.table.read_text())

    def test_bad_alias_address_or_suffix_refuses_before_writes(self):
        before = self.table.read_bytes()
        for old in ['D_80001234_', 'D_80001234bad', 'D_80001235_R']:
            self.source.write_text(f'extern int {old};\nint read(void) {{ return {old}; }}\n')
            self.proposed.write_text(f'0x80001234\t{old}\tnew_total\tSecond view.\n')
            with self.assertRaisesRegex(ValueError, 'address mismatch'):
                self.run_names('--batch', '--rewrite', '--defer-verification', '--apply')
            self.assertEqual(before, self.table.read_bytes())

    def test_tagged_extern_only_declares_the_outer_object(self):
        from rename_precheck import DeclarationVisibility
        text = 'extern struct Directory { int count; int *items; } current_directory;'
        self.assertEqual(DeclarationVisibility.declarations(text, 'current_directory'),
                         {text.index('current_directory')})
        self.assertFalse(DeclarationVisibility.declarations(text, 'items'))

    def test_data_alias_appends_without_rewrite(self):
        before = self.source.read_text()
        self.assertEqual(self.run_names(), [])
        self.assertIn("D_80001234\treadableData\tevidence", self.table.read_text())
        self.assertEqual(self.source.read_text(), before)

    def test_rewrite_verifies_each_touched_row(self):
        verified = self.run_names("--rewrite")
        self.assertEqual(verified, [(self.row["id"], self.source, self.root / "include")])
        self.assertIn("return readableData;", self.source.read_text())
        self.assertNotIn("D_80001234", self.source.read_text())

    def test_rewrite_renames_the_include_declaration(self):
        header = self.root / "include/town/data.h"
        header.parent.mkdir()
        header.write_text("/* the total */\nextern int D_80001234;\n")
        self.source.write_text('#include "town/data.h"\nint func_80000000(void) { return D_80001234; }\n')
        self.run_names("--rewrite")
        self.assertEqual(header.read_text(), "/* the total */\nextern int readableData;\n")
        self.assertIn("return readableData;", self.source.read_text())

    def test_failed_verification_restores_the_include_declaration(self):
        header = self.root / "include/town/data.h"
        header.parent.mkdir()
        header.write_text("extern int D_80001234;\n")
        self.run_names("--rewrite", verdict=False)
        self.assertEqual(header.read_text(), "extern int D_80001234;\n")

    def test_failed_verification_reverts_source_and_alias(self):
        before = self.source.read_text()
        self.run_names("--rewrite", verdict=False)
        self.assertEqual(self.source.read_text(), before)
        self.assertNotIn("readableData", self.table.read_text())
        self.assertEqual(json.loads(self.journal.read_text())["outcome"], "reverted")

    def test_collision_and_mismatched_address_are_refused(self):
        self.table.write_text("0x80005678\tD_80005678\treadableData\tfirst\n")
        self.run_names("--rewrite")
        self.assertEqual(len(self.table.read_text().splitlines()), 1)
        self.proposed.write_text("0x80005678\tD_80001234\totherData\tevidence\n")
        self.run_names("--rewrite")
        self.assertEqual(len(self.table.read_text().splitlines()), 1)
        self.assertIn("D_80001234", self.source.read_text())

    def test_identifier_used_in_source_is_refused(self):
        self.source.write_text("int alreadyUsed;\n" + self.source.read_text())
        self.proposed.write_text("0x80001234\tD_80001234\talreadyUsed\tevidence\n")
        self.assertEqual(self.run_names("--rewrite"), [])
        self.assertNotIn("alreadyUsed\tevidence", self.table.read_text())
        self.assertIn("D_80001234", self.source.read_text())

    def test_scoped_data_batch_keeps_other_source_and_header(self):
        other = self.root / 'src/dungeon/consumer.c'
        other.parent.mkdir()
        other.write_text('extern int D_80001234;\nint other(void){return D_80001234;}\n')
        header = self.root / 'include/other.h'
        header.write_text('extern int D_80001234;\n')
        original = {p: p.read_bytes() for p in (other, header)}
        self.proposed.write_text('0x80001234\tD_80001234\treadable_data\tevidence\n')
        self.run_names('--batch', '--rewrite', '--defer-verification', '--path-prefix', 'src/town')
        self.assertIn('return readable_data;', self.source.read_text())
        self.assertIn('D_80001234\treadable_data', self.table.read_text())
        for p, text in original.items():
            self.assertEqual(p.read_bytes(), text)

    def scoped_proposals(self, scopes):
        other = self.root / 'src/town/second.c'
        other.write_text('extern int D_80001234;\nint second(void){return D_80001234;}\n')
        self.proposed.write_text('0x80001234\tD_80001234\tfirst_data\tfirst object\n'
                                 '0x80001234\tD_80001234\tsecond_data\tsecond object\n')
        path = self.root / 'scopes.json'
        path.write_text(json.dumps(scopes))
        return other, path

    def test_reused_data_address_has_independent_scopes_and_replays(self):
        other, path = self.scoped_proposals({'first_data': ['src/town/func_80000000.c'],
                                            'second_data': ['src/town/second.c']})
        for option in ('--symbol-scope-map', '--scope-map'):
            self.run_names('--batch', '--rewrite', '--defer-verification', option, str(path))
        self.assertIn('return first_data;', self.source.read_text())
        self.assertIn('return second_data;', other.read_text())
        self.assertEqual(self.table.read_text().count('\tD_80001234\t'), 2)

    def test_reused_address_with_overlapping_or_missing_scopes_refuses_atomically(self):
        for scopes in ({}, {'D_80001234': ['src/town/second.c']},
                       {'first_data': ['src/town/func_80000000.c'],
                        'second_data': ['src/town/func_80000000.c']}):
            other, path = self.scoped_proposals(scopes)
            before = {p:p.read_bytes() for p in (self.table, self.source, other)}
            with self.assertRaises(ValueError):
                self.run_names('--batch', '--rewrite', '--defer-verification', '--symbol-scope-map', str(path))
            self.assertEqual(before, {p:p.read_bytes() for p in before})

    def test_limit_keeps_the_other_overlay_untouched(self):
        other, path = self.scoped_proposals({'first_data': ['src/town/func_80000000.c'],
                                            'second_data': ['src/town/second.c']})
        before = other.read_bytes()
        self.run_names('--batch', '--rewrite', '--defer-verification', '--limit', '1',
                       '--symbol-scope-map', str(path))
        self.assertIn('return first_data;', self.source.read_text())
        self.assertEqual(other.read_bytes(), before)
        self.assertNotIn('\tsecond_data\t', self.table.read_text())

    def test_limit_does_not_hide_an_ambiguous_unscoped_address(self):
        self.scoped_proposals({})
        with self.assertRaisesRegex(ValueError, 'explicit scopes'):
            self.run_names('--batch', '--rewrite', '--defer-verification', '--limit', '1')

    def test_data_scope_refuses_unknown_escaping_and_empty_paths(self):
        self.proposed.write_text('0x80001234\tD_80001234\tfirst_data\tevidence\n')
        path = self.root / 'scopes.json'
        for paths in ([], ['../src/a.c'], ['/src/a.c'], ['src/missing.c']):
            path.write_text(json.dumps({'first_data': paths}))
            with self.assertRaises(ValueError):
                self.run_names('--batch', '--rewrite', '--defer-verification', '--symbol-scope-map', str(path))

    def test_ordinary_data_receipt_keeps_the_original_map_field(self):
        self.proposed.write_text('0x80001234\tD_80001234\tfirst_data\tevidence\n')
        proof = self.root / 'proof.json'
        self.run_names('--batch', '--rewrite', '--defer-verification', '--proof-log', str(proof))
        self.assertEqual(json.loads(proof.read_text())['map'], {'D_80001234': 'first_data'})

    def test_reused_address_receipt_does_not_pick_an_arbitrary_global_alias(self):
        _, path = self.scoped_proposals({'first_data': ['src/town/func_80000000.c'],
                                        'second_data': ['src/town/second.c']})
        proof = self.root / 'proof.json'
        self.run_names('--batch', '--rewrite', '--defer-verification', '--proof-log', str(proof),
                       '--symbol-scope-map', str(path))
        receipt = json.loads(proof.read_text())
        self.assertIsNone(receipt['map'])
        self.assertEqual(receipt['aliases'], {'first_data': 'D_80001234', 'second_data': 'D_80001234'})


if __name__ == "__main__":
    unittest.main()
