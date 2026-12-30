"""ledger_integrity: union ledger loads, retired_to_cast sites and their re-derivation.

    python3 -m unittest tools.lint.test_ledger_integrity
"""
from contextlib import redirect_stdout
import hashlib
import io
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import ledger_integrity as I  # noqa: E402


def git(root, *args):
    env = dict(os.environ, GIT_AUTHOR_NAME='t', GIT_AUTHOR_EMAIL='t@invalid',
               GIT_COMMITTER_NAME='t', GIT_COMMITTER_EMAIL='t@invalid')
    return subprocess.run(['git', *args], cwd=root, env=env, check=True,
                          capture_output=True, text=True).stdout.strip()


def loads(**members):
    zero = dict(lb=0, lbu=0, lh=0, lhu=0, lw=0, sb=0, sh=0, sw=0, unmapped=0)
    return {name: dict(zero, **counts) for name, counts in members.items()}


def row(rid, sites=(), status='retired', path='f', member_loads=None):
    return dict(id=rid, status=status, path=path, members=[dict(name='s', type='s16'), dict(name='u', type='u16')],
                retired_to_cast=list(sites), loads=member_loads or loads(s={}, u={}))


class ParseTests(unittest.TestCase):
    def test_forms(self):
        p = I.parse_entry('src/a.c:12 (s16)')
        self.assertEqual((p['kind'], p['line'], p['second'], p['cast']), ('site', 12, None, '(s16)'))
        p = I.parse_entry('src/a.c:289,291 *(u8 *)& width casts of x and y')
        self.assertEqual((p['line'], p['second'], I.squash(p['cast'])), (289, 291, '*(u8*)&'))
        p = I.parse_entry('src/a.c:226,3 (u16)')
        self.assertEqual((p['second'], p['extra']), (None, 3))
        self.assertEqual(I.parse_entry('src/a.c:9 (S_8017_0 *)')['cast'], '(S_8017_0 *)')
        self.assertEqual(I.parse_entry('src/a.c:9 (u8 *)&effect->x')['cast'], '(u8 *)')
        self.assertEqual(I.parse_entry('src/a.c (former member sites)')['kind'], 'note')
        self.assertEqual(I.parse_entry('src/a.c (u16) (cast gone)')['kind'], 'note')
        self.assertEqual(I.parse_entry('src/a.c:46')['kind'], 'nocast')
        p = I.parse_entry(dict(site='src/a.c:5', cast='(Handler)run', to='handler'))
        self.assertEqual((p['kind'], p['line'], p['cast']), ('site', 5, '(Handler)'))

    def test_cast_fields(self):
        self.assertEqual(I.cast_fields('x = (s16)p->a + (s16)q.b;', '(s16)'), {'a', 'b'})
        self.assertEqual(I.cast_fields('((S_1 *)p)->unk_96 = 0;', '(S_1*)'), {'unk_96'})


class SiteTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        (self.root / 'src').mkdir()
        (self.root / 'src/a.c').write_text('int a;\nx = (s16)p->f;\ny = *(u8 *)&p->g;\nz = *(u8 *)&p->h;\n')
        self.texts = I.Texts(self.root)

    def test_check_entry(self):
        check = lambda e: I.check_entry(e, self.texts)  # noqa: E731
        self.assertEqual(check('src/a.c:2 (s16)'), 'ok')
        self.assertEqual(check('src/a.c:2 ( s16 ) value cast'), 'ok')
        self.assertEqual(check('src/a.c:1 (s16)'), 'stale')
        self.assertEqual(check('src/a.c:9 (s16)'), 'noline')
        self.assertEqual(check('src/b.c:1 (s16)'), 'nofile')
        self.assertEqual(check('src/a.c:3,4 *(u8 *)& both'), 'ok')
        self.assertEqual(check('src/a.c:2,4 *(u8 *)& both'), 'stale')     # second line checked too
        self.assertEqual(check('src/a.c:2,1 (s16)'), 'ok')                # small n is a count
        self.assertEqual(check('src/a.c:4'), 'ok')
        self.assertEqual(check('src/a.c (former member sites)'), 'note')


class LoadsTests(unittest.TestCase):
    def test_zeroed_rows_and_count_drop_fail(self):
        base = [row('a', member_loads=loads(s=dict(lh=3), u=dict(lhu=1))), row('b')]
        head = [row('a'), row('b')]                      # the B2 shape: regenerated all-zero
        result = I.check_loads(base, head)
        self.assertEqual(result['zeroed'], ['a'])
        self.assertEqual(len(result['problems']), 2)

    def test_missing_loads_key_counts_as_zero(self):
        base = [dict(id='a', status='retired')]
        head = [row('a', member_loads=loads(s=dict(lh=2)))]
        self.assertEqual(I.check_loads(base, head)['problems'], [])

    def test_weak_evidence_counts_loads_not_stores(self):
        rows = [row('a', member_loads=loads(s=dict(lh=1, sh=9))),
                row('b', member_loads=loads(s=dict(lh=4), u=dict(lhu=3))),
                row('c', member_loads=loads(s=dict(lh=2), u=dict(lhu=2))),
                row('d'), row('e', status='unproven', member_loads=loads(s=dict(lh=1)))]
        weak = I.weak_evidence(rows, [row('c')])
        self.assertEqual(weak['all'], dict(rows=3, under5=2, one=1))
        self.assertEqual(weak['no_load_data'], 1)
        self.assertEqual(weak['newly_retired'], dict(rows=2, under5=1, one=1))


class EvidenceLoadTests(unittest.TestCase):
    def test_prose_numbers_are_compared_with_the_loads_field(self):
        agree = row('a', member_loads=loads(s=dict(lh=2), u=dict(lhu=4, unmapped=1)))
        agree['evidence'] = 'u16: retail loads 2 lh versus 4 lhu, 1 unmapped; signed reads take (s16) casts.'
        wrong = row('b', member_loads=loads(s=dict(lh=9), u=dict(lhu=1)))
        wrong['evidence'] = 'Its mapped retail loads are 9 lh and 3 lhu, with two other reads unmapped.'
        no_loads_word = row('c', member_loads=loads(s={}, u={}))
        no_loads_word['evidence'] = 'Scoped object comparison was byte-equal for 33 recipes and 4 lh sites.'
        no_field = dict(id='d', evidence='retail loads 2 lh', status='retired')
        self.assertEqual(I.evidence_load_mismatches([agree, wrong, no_loads_word, no_field]),
                         [('b', 'lhu', [3], 1)])
        # either of two quoted numbers may be the current one (BASE and HEAD both quoted)
        agree['evidence'] = 'loads were 2 lh and 3 lhu, now 2 lh and 4 lhu'
        self.assertEqual(I.evidence_load_mismatches([agree]), [])


class RepoTests(unittest.TestCase):
    """BASE/HEAD comparisons and re-derivation through the file's history."""

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        root = self.root = Path(self.tmp.name)
        (root / 'src').mkdir()
        (root / 'ledger').mkdir()
        self.source = root / 'src/a.c'
        self.source.write_text('void f(S *p)\n{\n    x = (s16)p->f;\n    y = (u16)p->g;\n}\n')
        rows = [row('r1', ['src/a.c:3 (s16)'], path='f'),
                row('r2', ['src/a.c:4 (u16)', 'src/a.c:1 (u16) stale already'], path='g')]
        self.write(rows)
        git(root, 'init', '-q')
        git(root, 'add', '-A')
        git(root, 'commit', '-qm', 'base')

    def write(self, rows):
        (self.root / I.LEDGER).write_text(''.join(json.dumps(r, sort_keys=True) + '\n' for r in rows))

    def run_main(self, *args):
        with redirect_stdout(io.StringIO()) as out:
            code = I.main(['HEAD', '--root', str(self.root), *args])
        return code, out.getvalue()

    def test_fail_new_ignores_entries_already_stale_on_base(self):
        self.source.write_text('/* moved */\n' + self.source.read_text())
        code, out = self.run_main('--fail-new')
        self.assertEqual(code, 1)
        self.assertIn('NEW STALE r1: src/a.c:3 (s16)', out)
        self.assertNotIn('stale already', out)
        code, out = self.run_main('--fail-all')
        self.assertIn('stale already', out)
        self.assertEqual(self.run_main()[0], 0)          # report-only by default

    def test_a_failing_citation_names_the_tools_that_make_it_true(self):
        # an own-type cast dropped on a cited line: the gate names the refresh and the amend paths, so the cast is
        # not put back by hand to satisfy the citation
        self.source.write_text('void f(S *p)\n{\n    x = p->f;\n    y = (u16)p->g;\n}\n')
        code, out = self.run_main('--fail-new')
        self.assertEqual(code, 1)
        self.assertIn('NEW STALE r1: src/a.c:3 (s16)', out)
        self.assertIn('FIX: a cast that moved or was removed: `python3 tools/lint/ledger_integrity.py HEAD --rederive '
                      '--write`', out)
        self.assertIn('`python3 tools/typing/union_view_retire.py --mode recite --since HEAD --id ID --apply`', out)
        self.assertIn("`python3 tools/typing/union_view_retire.py --mode amend --id ID --casts [SITE ...] --note 'why' "
                      "--apply`", out)
        last = out.rstrip().splitlines()[-1]
        self.assertTrue(last.startswith('ledger integrity FAIL (1 union cast citation(s): `python3 '
                                        'tools/lint/ledger_integrity.py HEAD --rederive --write`'), last)
        self.assertLess(len(last), 300)
        # the rederive path the message names makes the ledger true: the entry is marked (cast gone)
        self.run_main('--rederive', '--write')
        code, out = self.run_main('--fail-new')
        self.assertEqual(code, 0, out)
        self.assertNotIn('FIX:', out)
        self.assertTrue(out.rstrip().endswith('ledger integrity PASS'))

    def floors(self, rows):
        (self.root / I.FLOOR_LEDGER).write_text(''.join(json.dumps(r, sort_keys=True) + '\n' for r in rows))

    @staticmethod
    def floor(name, caller, owner='include/x.h'):
        return dict(name=name, owner=owner, definition=dict(path='src/x/def.c', proto='void %s(void)' % name),
                    evidence=dict(header=owner, tool='t'), blocking=[dict(path=caller, spelling='void %s()' % name)],
                    partitions=[dict(sites=[caller])], reason='example %s:3 against src/x/def.c' % caller)

    def test_floor_rows_citing_a_missing_file_fail_new(self):
        (self.root / 'src/x').mkdir()
        (self.root / 'src/x/def.c').write_text('void g(void) {}\n')
        (self.root / 'src/x/old.c').write_text('void g();\n')
        self.floors([self.floor('g', 'src/x/old.c', owner='include/x.h'), self.floor('h', 'src/gone.c')])
        git(self.root, 'add', '-A'); git(self.root, 'commit', '-qm', 'floors')
        # src/gone.c is already missing on BASE: reported, not new; the planned owner header include/x.h
        # (tools/headers/plan.py header_for of src/x/def.c) does not exist and is not evidence
        code, out = self.run_main('--fail-new')
        self.assertEqual(code, 0, out)
        self.assertIn('floor cited paths: 1 rows cite a missing src/include file (new vs BASE 0)', out)
        self.assertEqual(self.run_main('--fail-all')[0], 1)
        # a rename that leaves the row naming the old file is new
        git(self.root, 'mv', 'src/x/old.c', 'src/x/new.c')
        code, out = self.run_main('--fail-new')
        self.assertEqual(code, 1, out)
        self.assertIn('NEW FLOOR PATH g: src/x/old.c', out)
        self.floors([self.floor('g', 'src/x/new.c'), self.floor('h', 'src/gone.c')])
        self.assertEqual(self.run_main('--fail-new')[0], 0)
        # an owner header that is not the planned one is evidence and must exist
        self.floors([self.floor('g', 'src/x/new.c', owner='include/elsewhere.h'), self.floor('h', 'src/gone.c')])
        code, out = self.run_main('--fail-new')
        self.assertEqual(code, 1, out)
        self.assertIn('include/elsewhere.h', out)

    def test_floor_entry_already_stale_stays_old_across_function_and_file_renames(self):
        (self.root / 'src/x').mkdir()
        (self.root / 'config').mkdir()
        (self.root / 'src/x/def.c').write_text('void old_name(void) {}\n')
        (self.root / 'src/x/old.c').write_text('void caller(void) { old_name(); }\n')     # no declaration: stale
        (self.root / 'config/names.tsv').write_text('0x80010000\tfunc_80010000\told_name\tbase\n')
        self.floors([self.floor('old_name', 'src/x/old.c')])
        git(self.root, 'add', '-A'); git(self.root, 'commit', '-qm', 'floors')
        self.assertIn('stale on HEAD 1 (new vs BASE 0)', self.run_main('--fail-new')[1])
        # the function is renamed in place (names.tsv) and its caller file renamed: still the same stale entry
        git(self.root, 'mv', 'src/x/old.c', 'src/x/caller.c')
        (self.root / 'src/x/caller.c').write_text('void caller(void) { new_name(); }\n')
        (self.root / 'src/x/def.c').write_text('void new_name(void) {}\n')
        (self.root / 'config/names.tsv').write_text('0x80010000\tfunc_80010000\tnew_name\trenamed\n')
        self.floors([self.floor('new_name', 'src/x/caller.c')])
        code, out = self.run_main('--fail-new')
        self.assertEqual(code, 0, out)
        self.assertIn('stale on HEAD 1 (new vs BASE 0)', out)
        # a different function's entry at that path is new
        self.floors([self.floor('new_name', 'src/x/caller.c'), self.floor('other', 'src/x/caller.c')])
        self.assertEqual(self.run_main('--fail-new')[0], 1)

    def test_loads_regression_always_fails(self):
        rows = [row('r1', ['src/a.c:3 (s16)'], path='f', member_loads=loads(s=dict(lh=2)))]
        self.write(rows)
        git(self.root, 'commit', '-qam', 'loads')
        self.write([row('r1', ['src/a.c:3 (s16)'], path='f')])
        code, out = self.run_main()
        self.assertEqual(code, 1)
        self.assertIn('LOADS loads zeroed: r1', out)

    def test_rederive_follows_history_and_marks_gone(self):
        self.source.write_text('/* header */\n#include "x.h"\n' +
                               self.source.read_text().replace('    y = (u16)p->g;\n', '    y = p->g;\n'))
        git(self.root, 'commit', '-qam', 'edit')
        code, out = self.run_main('--rederive', '--write')
        self.assertEqual(code, 0, out)
        rows = I.read_ledger((self.root / I.LEDGER).read_text())
        self.assertEqual(rows[0]['retired_to_cast'], ['src/a.c:5 (s16)'])
        self.assertEqual(rows[1]['retired_to_cast'][0], 'src/a.c (u16) (cast gone)')
        self.assertIn('history', out)
        self.assertEqual(self.run_main('--fail-all')[0], 0)

    def test_rederive_without_history_needs_the_rows_field(self):
        self.source.write_text('void f(S *p)\n{\n    w = (u16)p->other;\n    x = (s16)p->f;\n    y = (u16)p->g;\n}\n')
        rows = [row('r2', ['src/a.c:2 (u16) branch line'], path='g')]   # never true on any commit
        self.write(rows)
        self.run_main('--rederive', '--write')
        rows = I.read_ledger((self.root / I.LEDGER).read_text())
        self.assertEqual(rows[0]['retired_to_cast'], ['src/a.c:5 (u16) branch line'])

    def test_git_opcodes_track_hunk_offsets(self):
        old = ['a', 'b', 'c', 'd', 'e', 'f']
        new = ['a', 'c', 'x', 'y', 'e', 'f', 'g']
        ops = I.git_opcodes(old, new)
        self.assertEqual(ops[0], ('equal', 0, 1, 0, 1))
        self.assertEqual(I.map_line(ops, new, 3, 'c', lambda n: 'field'), (2, 2, 'field'))   # b deleted: c moves up
        self.assertEqual(I.map_line(ops, new, 6, 'f', lambda n: 'field')[0], 6)
        self.assertEqual(I.git_opcodes(['a'], ['a']), [('equal', 0, 1, 0, 1)])

    def test_rederive_offsets_through_deletions_not_nearest_text(self):
        # The entry's field never held on a commit (the cited cast read another member), seven lines
        # then go before it and the member is corrected.  A later cast of the same field and spelling
        # sits nearer the old number than the moved line; the git offset still picks the moved one.
        body = ''.join(f'    pad{n} = {n};\n' for n in range(7))
        original = ('void f(S *p)\n{\n' + body + '    x = (s16)p->g;\n' + ''.join(f'    q{n} = 0;\n' for n in range(4))
                    + '    y = (s16)p->f;\n}\n')
        self.source.write_text(original)
        git(self.root, 'commit', '-qam', 'long')
        self.write([row('r1', ['src/a.c:10 (s16)'], path='f')])
        self.source.write_text(original.replace(body, '').replace('p->g', 'p->f'))
        git(self.root, 'commit', '-qam', 'shrink')
        self.run_main('--rederive', '--write')
        out = I.read_ledger((self.root / I.LEDGER).read_text())[0]
        self.assertEqual(out['retired_to_cast'], ['src/a.c:3 (s16)'])

    def test_duplicates_share_a_line_and_status_is_untouched(self):
        self.source.write_text('\n\n' + self.source.read_text())
        rows = [row('r1', ['src/a.c:3 (s16)', 'src/a.c:3 (s16)'], path='f')]
        rows[0]['evidence'] = 'prose stays'
        self.write(rows)
        self.run_main('--rederive', '--write')
        out = I.read_ledger((self.root / I.LEDGER).read_text())[0]
        self.assertEqual(out['retired_to_cast'], ['src/a.c:5 (s16)', 'src/a.c:5 (s16)'])
        self.assertEqual((out['status'], out['evidence']), ('retired', 'prose stays'))


TYPES = 'typedef signed char s8;\ntypedef unsigned char u8;\ntypedef short s16;\n' \
        'typedef unsigned short u16;\ntypedef int s32;\n'


def frow(path, owner='S', members=('s', 'u'), file='src/a.c'):
    return dict(id=f'{file}::{owner}.{path}', owner=owner, path=path, file=file, status='retired',
                members=[dict(name=m) for m in members], retired_to_cast=[])


class FloorBlockingTests(unittest.TestCase):
    """(g) a prototype-floor row's blocking spelling must still be declared at its file."""

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        root = self.root = Path(self.tmp.name)
        (root / 'src').mkdir()
        (root / 'include').mkdir()
        (root / 'ledger').mkdir()
        (root / I.LEDGER).write_text('')
        (root / 'include/w.h').write_text('typedef short s16;\ns32 pick();\n')
        (root / 'src/a.c').write_text('extern s16 find(unsigned short x, unsigned short y); /* narrows */\n')
        self.floors = root / I.FLOORS
        self.rows = [
            dict(name='find', blocking=[dict(declaration='src/a.c', path='src/a.c', reason='param_width',
                                             spelling='s16 find(u16, u16)')]),
            dict(name='pick', blocking=[dict(declaration='include/w.h', path='src/w.c', reason='return_type',
                                             spelling='s32 pick();')]),
        ]
        self.write()
        git(root, 'init', '-q')
        git(root, 'add', '-A')
        git(root, 'commit', '-qm', 'base')

    def write(self):
        self.floors.write_text(''.join(json.dumps(r, sort_keys=True) + '\n' for r in self.rows))

    def run_main(self, *args):
        with redirect_stdout(io.StringIO()) as out:
            code = I.main(['HEAD', '--root', str(self.root), '--no-layouts', *args])
        return code, out.getvalue()

    def test_present_spellings_pass(self):
        # parameter names, typedef aliases and whitespace do not matter
        code, out = self.run_main('--fail-new')
        self.assertEqual(code, 0, out)
        self.assertIn('floor blocking spellings: 2 entries, stale on HEAD 0 (new vs BASE 0)', out)

    def test_respelled_declaration_fails_new(self):
        # the respelled-declaration class: the header's declaration was respelled, the row still cites the old one
        (self.root / 'include/w.h').write_text('typedef short s16;\nvoid pick(void *state, short index);\n')
        code, out = self.run_main('--fail-new')
        self.assertEqual(code, 1, out)
        self.assertIn('NEW FLOOR STALE pick blocking[0] include/w.h', out)
        self.assertEqual(self.run_main()[0], 0)  # report-only without a fail mode

    def test_removed_file_and_new_row_fail(self):
        (self.root / 'src/a.c').unlink()
        self.rows.append(dict(name='gone', blocking=[dict(path='src/a.c', spelling='void gone(void)')]))
        self.write()
        code, out = self.run_main('--fail-new')
        self.assertEqual(code, 1, out)
        self.assertIn('NEW FLOOR NOFILE find blocking[0] src/a.c', out)
        self.assertIn('NEW FLOOR NOFILE gone blocking[0] src/a.c', out)

    def test_stale_on_base_is_not_new(self):
        (self.root / 'include/w.h').write_text('typedef short s16;\n')
        git(self.root, 'commit', '-qam', 'declaration moved, row not updated')
        code, out = self.run_main('--fail-new')
        self.assertEqual(code, 0, out)
        self.assertIn('stale on HEAD 1 (new vs BASE 0)', out)
        code, out = self.run_main('--fail-all')
        self.assertEqual(code, 1, out)
        self.assertIn('FLOOR STALE pick', out)


class FieldRuleTests(unittest.TestCase):
    """The cited span must reference the row's field; built from real ledger cases."""

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        (self.root / 'src').mkdir()
        (self.root / 'include').mkdir()

    def classify(self, row, entry, source, layouts=False):
        (self.root / 'src/a.c').write_text(source)
        return I.field_class(row, entry, I.Texts(self.root), I.Layouts(self.root, layouts))

    def test_ac133_rederived_line_holding_another_field_is_wrong(self):
        # FadingSpriteSequenceBody.unk_58 re-derived onto the line that casts unk_7C.
        source = ('void f(FadingSpriteSequenceBody *effect, S *effect_data, P *position)\n{\n'
                  '    effect_data->unk_4C = (u16)effect->unk_58;\n'
                  '    position->x.w.i = (u16)effect->unk_7C;\n'
                  '    spawn_x = (s16)(((u16)effect->unk_58 +\n'
                  '              (effect->unk_4C - effect->unk_58) * step / 6);\n}\n')
        row = frow('unk_58', 'FadingSpriteSequenceBody')
        self.assertEqual(self.classify(row, 'src/a.c:4 (u16)', source), 'wrong')
        self.assertEqual(self.classify(row, 'src/a.c:3 (u16)', source), 'field')
        self.assertEqual(self.classify(row, 'src/a.c:5 (u16)', source), 'field')

    def test_ac134_misses_are_wrong(self):
        star = ('    effect_data->unk_5A = effect_data->unk_5E =\n        (u16)effect_data->unk_20;\n'
                '    effect_data->unk_62 = effect_data->unk_66 =\n        (u16)effect_data->unk_22;\n')
        row = frow('unk_20', 'StarEdgeEffectBody')
        self.assertEqual(self.classify(row, 'src/a.c:2 (u16)', star), 'field')
        self.assertEqual(self.classify(row, 'src/a.c:4 (u16)', star), 'wrong')
        route = ('            entity->unk_02 = 0;\n            entity->unk_00 = (u16)entity->unk_00 + 1;\n'
                 '            entity->unk_04 = (u16)entity->unk_02 + 1;\n')
        row = frow('unk_00', 'B32_818CF0E8_S_818CF0E8_0')
        self.assertEqual(self.classify(row, 'src/a.c:2 (u16)', route), 'field')
        self.assertEqual(self.classify(row, 'src/a.c:3 (u16)', route), 'wrong')
        menu = ('    ((FivePointEffectBody *)effect)->unk_4A = (s16) ((u16) ((FivePointEffectBody *)effect)->unk_4A + 1);\n'
                '    next_phase = (u16)((FivePointEffectBody *)effect)->unk_50 + 1;\n')
        row = frow('unk_4A', 'S_800BB55C_0')          # owner retyped; the field name still checks
        self.assertEqual(self.classify(row, 'src/a.c:1 (u16)', menu), 'field')
        self.assertEqual(self.classify(row, 'src/a.c:2 (u16)', menu), 'wrong')

    def test_span_lines_and_shifted_span(self):
        # `,n` is a span of n lines; a one-line shift onto the neighbour's cast is wrong.
        source = ('                if (effect->unk_26 == 1) {\n'
                  '                    (*(s16 *)&effect->unk_16) = 10;\n'
                  '                    (*(s16 *)&effect->unk_1E) = 0;\n'
                  '                    motion->velocity_y = 0;\n'
                  '    if (find_first_entry_matching_keys(owner, (u16)(s8)((u8)effect->unk_4C),\n'
                  '                      (u16)(s8)((u8)effect->unk_4D),\n'
                  '                      motion->z.w.i) != 0) {\n')
        row16, row1e = frow('unk_16', 'S_func_810332A4_1'), frow('unk_1E', 'S_func_810332A4_1')
        self.assertEqual(self.classify(row16, 'src/a.c:2,2 *(s16 *)&', source), 'field')
        self.assertEqual(self.classify(row1e, 'src/a.c:2,2 *(s16 *)&', source), 'field')
        self.assertEqual(self.classify(row16, 'src/a.c:3,2 *(s16 *)&', source), 'wrong')
        row4c, row4d = frow('unk_4C', 'S_func_810332A4_1'), frow('unk_4D', 'S_func_810332A4_1')
        self.assertEqual(self.classify(row4d, 'src/a.c:5,2 (u8)', source), 'field')   # field on line 2 of span
        self.assertEqual(self.classify(row4c, 'src/a.c:6,2 (u8)', source), 'wrong')

    def test_owner_pointer_cast_same_or_next_line(self):
        source = ('    ((S_80175594_1 *)scratch)->unk_104 =\n'
                  '        (render->unk_1A - (*(u16 *)&((S_80175594_1 *)scratch)->unk_34));\n'
                  '    view_angle = ((*(u16 *)&((S_80175594_1 *)scratch)->unk_38) + 0x100) & 0x1FF;\n'
                  '    angle_offset = render->unk_18 - 0x100;\n'
                  '    ((S_80175594_1 *)scratch)->unk_102 = view_angle + angle_offset;\n')
        row = frow('unk_34', 'S_80175594_1', ('s32', 'u16'))
        self.assertEqual(self.classify(row, 'src/a.c:2,2 (S_80175594_1 *)', source), 'field')
        self.assertEqual(self.classify(row, 'src/a.c:3,2 (S_80175594_1 *)', source), 'wrong')  # the master case
        split = '    angle = (S_80175594_1 *)scratch\n        ->unk_34;\n'
        self.assertEqual(self.classify(row, 'src/a.c:1 (S_80175594_1 *)', split), 'field')   # next line
        row = frow('unk_96', 'S_807B040C_1')
        line = ('((S_807B040C_1 *)entity)->unk_88 = (s16)sample(*(u16 *)&((ObjectPosition *)motion)->x.w.i,\n'
                '    *(u16 *)&((ObjectPosition *)motion)->y.w.i, -0x400);\n')
        self.assertEqual(self.classify(row, 'src/a.c:1,2 (S_807B040C_1 *)', line), 'wrong')

    def test_member_and_declarator_aliases(self):
        grid = ('    *(u8 *)&((GridPoint *)((u8 *)base + (motion->unk_34 << 2)))->x;\n'
                '    coord = (u16)step->y;\n    k = (u16)tile->n;\n')
        self.assertEqual(self.classify(frow('unk_00', 'GridPoint', ('x', 'unk_00')), 'src/a.c:1 *(u8 *)&', grid),
                         'alias')
        self.assertEqual(self.classify(frow('unk_02', 'GridPoint', ('y', 'unk_02')), 'src/a.c:2 (u16)', grid),
                         'alias')
        self.assertEqual(self.classify(frow('unk_10', 'Tile', ('n', 'v')), 'src/a.c:3 (u16)', grid), 'alias')
        # Signedness member names are not aliases; an unproven named member is only reported.
        self.assertEqual(self.classify(frow('unk_10', 'Tile', ('s', 'u')), 'src/a.c:3 (u16)', grid), 'renamed?')
        decl = ('typedef struct FollowingColorEffect {\n    u8 pad_00[8];\n    u16 angle_x, angle_y, angle_z;\n'
                '    s16 target_x, target_y, target_z;\n} FollowingColorEffect;\n'
                'void f(FollowingColorEffect *state) {\n    v = (s16)state->angle_y;\n'
                '    w = (u16)state->target_z;\n}\n')
        angle = frow('angle_x', 'FollowingColorEffect')
        self.assertEqual(self.classify(angle, 'src/a.c:7 (s16)', decl), 'alias')
        self.assertEqual(self.classify(angle, 'src/a.c:8 (u16)', decl), 'wrong')
        self.assertEqual(self.classify(frow('target_x', 'FollowingColorEffect'), 'src/a.c:8 (u16)', decl), 'alias')

    def test_entry_text_names_the_member(self):
        source = '    coord = (u16)step->y;\n    if ((s16)effect->ticks_left <= 0) {\n'
        grid = frow('unk_00', 'GridPoint', ('x', 'unk_00'))
        self.assertEqual(self.classify(grid, 'src/a.c:1 (u16) value cast of y', source), 'named')
        self.assertEqual(self.classify(grid, 'src/a.c:1 (u16) value cast', source), 'renamed?')
        row = frow('unk_96', 'S_80975170_0')
        self.assertEqual(self.classify(row, 'src/a.c:2 (s16)effect->ticks_left', source), 'named')
        handler = dict(site='src/a.c:1', cast='(u16)step', to='y')
        self.assertEqual(self.classify(frow('unk_8C', 'ActorRecord'), handler, source), 'named')

    def test_typedef_and_variable_rows(self):
        source = ('    offset = (s16)town_display_offset;\n    offset_bits = (u16)town_display_offset;\n'
                  '    extent = (u16)object->extent - 6;\n')
        row = frow('town_display_offset', 'town_display_offset')
        self.assertEqual(self.classify(row, 'src/a.c:2 (u16)', source), 'typedef')
        self.assertEqual(self.classify(frow('TownExtent', 'TownExtent'), 'src/a.c:3 (u16)', source), 'typedef?')

    def test_nofield_is_reported_not_failing(self):
        source = '    (s16)(origin->field_25 + (u16)dir_step_y[offset >> 1]),\n'
        self.assertEqual(self.classify(frow('field_2A', 'ActorBytesFieldView_80E91000'), 'src/a.c:1 (u16)', source),
                         'nofield')

    @unittest.skipUnless(shutil.which('clang'), 'clang not installed')
    def test_renamed_field_proven_by_record_layout(self):
        source = TYPES + ('typedef struct PositionedGraphicEffectBody {\n    u8 pad_00[0x4];\n    s32 unk_04;\n'
                          '    u8 pad_08[0x5C];\n    s16 phase;\n    s16 frames_left;\n} PositionedGraphicEffectBody;\n'
                          'typedef struct Other { u8 pad[0x60]; s16 phase; } Other;\n'
                          'void f(PositionedGraphicEffectBody *effect, Other *o) {\n'
                          '    effect->phase = (u16)effect->phase + 1;\n    o->phase = (u16)o->phase + 1;\n}\n')
        n = source.count('\n') - 2
        self.assertEqual(self.classify(frow('unk_64', 'S_80026FB0_0'), f'src/a.c:{n} (u16)', source, True),
                         'renamed')
        self.assertEqual(self.classify(frow('unk_64', 'S_80026FB0_0'), f'src/a.c:{n} (u16)', source), 'renamed?')
        # A member found only at another offset is not this row's field.
        self.assertEqual(self.classify(frow('unk_62', 'S_80026FB0_0'), f'src/a.c:{n} (u16)', source, True),
                         'wrong')
        self.assertEqual(self.classify(frow('unk_60', 'S_80026FB0_0'), f'src/a.c:{n + 1} (u16)', source, True),
                         'renamed')

    @unittest.skipUnless(shutil.which('clang'), 'clang not installed')
    def test_named_field_of_a_deleted_owner_cast_under_its_new_name(self):
        # A retired timer row whose view record was deleted when its object was folded into the actor record:
        # the refresh renumbers `update_clown_actor.c:1213 (u16)` and the line now reads action_timer.  Another
        # record of the file declaring a member `timer` says nothing about the deleted owner's field.
        source = TYPES + ('typedef struct ActorRecord { u8 pad[0x70]; s16 action_timer; } ActorRecord;\n'
                          'typedef struct TrailWork { s16 timer; } TrailWork;\n'
                          'void f(ActorRecord *body, TrailWork *t) {\n    s32 countdown;\n'
                          '    countdown = (u16)body->action_timer - 1;\n    t->timer = countdown;\n}\n')
        n = source.count('\n') - 2
        (self.root / 'include/clown.h').write_text(TYPES + 'typedef struct Other { s16 x; } Other;\n')
        row = frow('timer', 'R16_801729D8_S_80173294_0', ('timer',), file='include/clown.h')
        self.assertEqual(self.classify(row, f'src/a.c:{n} (u16)', source, True), 'renamed?')
        self.assertEqual(self.classify(row, f'src/a.c:{n} (u16) value cast of action_timer', source, True), 'named')
        # while the owner's record still declares the field, the cast of another member is wrong
        (self.root / 'include/clown.h').write_text(
            TYPES + 'typedef struct R16_801729D8_S_80173294_0 { u8 pad[0x70]; s16 timer; } R16_801729D8_S_80173294_0;\n')
        self.assertEqual(self.classify(row, f'src/a.c:{n} (u16)', source, True), 'wrong')

    @unittest.skipUnless(shutil.which('clang'), 'clang not installed')
    def test_typedef_member_from_record_layout(self):
        source = TYPES + ('typedef u16 TownExtent;\ntypedef struct O { s16 x; TownExtent extent; } O;\n'
                          'void f(O *object) {\n    extent = (u16)object->extent - 6;\n    x = (u16)object->x;\n}\n')
        n = source.count('\n') - 2
        row = frow('TownExtent', 'TownExtent')
        self.assertEqual(self.classify(row, f'src/a.c:{n} (u16)', source, True), 'typedef')
        self.assertEqual(self.classify(row, f'src/a.c:{n + 1} (u16)', source, True), 'typedef?')


class FieldRuleRepoTests(unittest.TestCase):
    """--fail-new / --fail-all and --rederive under the field rule."""

    SOURCE = ('/* header */\nvoid f(Body *effect, S *effect_data, P *position)\n{\n'
              '    effect_data->unk_4C = (u16)effect->unk_58;\n'
              '    effect_data->unk_4E = (u16)effect->unk_7C;\n'
              '                    (*(s16 *)&effect->unk_16) = 10;\n'
              '                    (*(s16 *)&effect->unk_1E) = 0;\n'
              '    z = (u16)dir_step_y[d];\n}\n')

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        root = self.root = Path(self.tmp.name)
        (root / 'src').mkdir()
        (root / 'ledger').mkdir()
        self.source = root / 'src/a.c'
        self.source.write_text(self.SOURCE)
        rows = [frow('unk_58', 'Body'), frow('unk_16', 'Body')]
        rows[0]['retired_to_cast'] = ['src/a.c:4 (u16)']
        rows[1]['retired_to_cast'] = ['src/a.c:6,2 *(s16 *)&']
        self.write(rows)
        git(root, 'init', '-q')
        git(root, 'add', '-A')
        git(root, 'commit', '-qm', 'base')

    def write(self, rows):
        (self.root / I.LEDGER).write_text(''.join(json.dumps(r, sort_keys=True) + '\n' for r in rows))

    def run_main(self, *args):
        with redirect_stdout(io.StringIO()) as out:
            code = I.main(['HEAD', '--root', str(self.root), '--no-layouts', *args])
        return code, out.getvalue()

    def drop_header(self):
        # One line removed above: both cited lines still hold the cast spelling, now
        # applied to the neighbouring field (the shape the old token check passed).
        self.source.write_text(self.SOURCE.replace('/* header */\n', ''))

    def test_wrong_field_fails_new_but_not_when_already_wrong_on_base(self):
        self.assertEqual(self.run_main('--fail-all')[0], 0)
        self.drop_header()
        code, out = self.run_main('--fail-new')
        self.assertEqual(code, 1, out)
        self.assertIn('NEW WRONG src/a.c::Body.unk_58: src/a.c:4 (u16)', out)
        self.assertIn('NEW WRONG src/a.c::Body.unk_16: src/a.c:6,2 *(s16 *)&', out)
        self.assertIn('stale 0', out)
        self.assertIn('wrong 2', out)
        git(self.root, 'commit', '-qam', 'moved')
        self.assertEqual(self.run_main('--fail-new')[0], 0)           # already wrong on BASE
        self.assertEqual(self.run_main('--fail-all')[0], 1)

    def test_report_only_classes_never_fail(self):
        rows = I.read_ledger((self.root / I.LEDGER).read_text())
        rows.append(dict(frow('unk_2A', 'Body'), retired_to_cast=['src/a.c:8 (u16)']))
        self.write(rows)
        code, out = self.run_main('--fail-all', '--list')
        self.assertEqual(code, 0, out)
        self.assertIn('nofield 1', out)

    def test_rederive_moves_wrong_entries_onto_their_field(self):
        self.drop_header()
        git(self.root, 'commit', '-qam', 'moved')
        code, out = self.run_main('--rederive', '--write')
        self.assertEqual(code, 0, out)
        rows = I.read_ledger((self.root / I.LEDGER).read_text())
        self.assertEqual(rows[0]['retired_to_cast'], ['src/a.c:3 (u16)'])
        self.assertEqual(rows[1]['retired_to_cast'], ['src/a.c:5,2 *(s16 *)&'])
        self.assertEqual(self.run_main('--fail-all')[0], 0)

    def test_rederive_never_lands_on_another_fields_cast(self):
        # The retyped-cast shape: the row's own cast is retyped away and the cited line now
        # holds the same cast spelling on a neighbouring field.
        self.source.write_text('/* header */\nvoid f(Body *effect, S *effect_data, P *position)\n{\n'
                               '    effect_data->unk_4E = (u16)effect->unk_7C;\n'
                               '    effect_data->unk_4C = effect->unk_58;\n}\n')
        git(self.root, 'commit', '-qam', 'retype')
        rows = I.read_ledger((self.root / I.LEDGER).read_text())[:1]
        self.write(rows)
        self.assertEqual(I.field_class(rows[0], 'src/a.c:4 (u16)', I.Texts(self.root)), 'wrong')
        self.run_main('--rederive', '--write')
        out = I.read_ledger((self.root / I.LEDGER).read_text())[0]
        self.assertEqual(out['retired_to_cast'], ['src/a.c (u16) (cast gone)'])

    def test_rederive_does_not_harvest_the_next_lines_field(self):
        # The retyped-cast mechanism: the row's cast goes (the entry is token-stale), the next line
        # keeps `(u16)effect->unk_7C`; history once harvested unk_7C from the anchor's next
        # line and moved the entry onto it.
        rows = I.read_ledger((self.root / I.LEDGER).read_text())[:1]
        self.source.write_text(self.SOURCE.replace('    effect_data->unk_4C = (u16)effect->unk_58;\n',
                                                   '    effect_data->unk_4C = effect->unk_58;\n'))
        git(self.root, 'commit', '-qam', 'retype')
        self.write(rows)
        self.assertEqual(I.check_entry('src/a.c:4 (u16)', I.Texts(self.root)), 'stale')
        code, out = self.run_main('--rederive', '--write')
        self.assertEqual(code, 0, out)
        out = I.read_ledger((self.root / I.LEDGER).read_text())[0]
        self.assertEqual(out['retired_to_cast'], ['src/a.c (u16) (cast gone)'])

    def test_rederive_never_lands_on_another_objects_cast(self):
        # The create_randomized_source_effect shape: two pointers of one routine each carry a
        # `z.unk_0A`; the cited cast on `position` goes, the same-text cast of the same member on
        # `work_base` stays two lines away.  The field rule alone accepts it (same member name).
        source = ('/* header */\nvoid f(Pos *position, Pos *work_base)\n{\n'
                  '    a = (s16)work_base->z.unk_0A;\n'
                  '    b = (s16)position->z.unk_0A;\n}\n')
        self.source.write_text(source)
        self.write([dict(frow('unk_0A', 'Pos'), retired_to_cast=['src/a.c:5 (s16)'])])
        git(self.root, 'commit', '-qam', 'two objects')
        self.source.write_text(source.replace('b = (s16)position', 'b = position'))
        git(self.root, 'commit', '-qam', 'cast gone')
        row = I.read_ledger((self.root / I.LEDGER).read_text())[0]
        self.assertEqual(I.field_class(row, 'src/a.c:4 (s16)', I.Texts(self.root)), 'field')
        self.assertEqual(I.line_objects(self.source.read_text().splitlines(), 4, '(s16)'), {'work_base'})
        code, printed = self.run_main('--rederive', '--write')
        out = I.read_ledger((self.root / I.LEDGER).read_text())[0]
        # neither moved onto the other pointer's cast nor marked gone (a cast passing the field rule is left):
        # the entry stays stale, so the check stays loud
        self.assertEqual(out['retired_to_cast'], ['src/a.c:5 (s16)'])
        self.assertIn('held 1', printed)
        self.assertEqual(I.check_entry('src/a.c:5 (s16)', I.Texts(self.root)), 'stale')

    def test_rederive_of_a_renamed_pointer_is_held_not_gone(self):
        # a formal renamed with its retype and a line inserted above: the cast is kept under the new spelling
        source = ('/* header */\nvoid f(Pos *position)\n{\n    b = (s16)position->z.unk_0A;\n}\n')
        self.source.write_text(source)
        self.write([dict(frow('unk_0A', 'Pos'), retired_to_cast=['src/a.c:4 (s16)'])])
        git(self.root, 'commit', '-qam', 'one pointer')
        self.source.write_text(source.replace('/* header */\n', '/* header */\n/* two */\n')
                               .replace('position', 'pos'))
        git(self.root, 'commit', '-qam', 'renamed and shifted')
        self.run_main('--rederive', '--write')
        out = I.read_ledger((self.root / I.LEDGER).read_text())[0]
        self.assertEqual(out['retired_to_cast'], ['src/a.c:4 (s16)'])

    def test_operand_objects(self):
        self.assertEqual(I.cast_operands('x = (s16)p->a.b + (s16)e->pos->z.w.i;', '(s16)'),
                         [('p', ['a', 'b']), ('e->pos', ['z', 'w', 'i'])])
        self.assertEqual(I.cast_operands('((S_1 *)p)->unk_96 = (u16)d[i];', '(S_1*)'), [('p', ['unk_96'])])
        self.assertEqual(I.cast_operands('(u16)(h[0]\n .vx) + 1', '(u16)'), [('h[0]', ['vx'])])
        self.assertEqual(I.line_objects(['a = (s16)p->z.k + (s16)q->y.j;'], 1, '(s16)', 'j'), {'q'})


# The four developer identifiers rename waves renamed in ACCURACY 154/155 review (base rows from master); the HEAD
# names are the ones those waves chose (door_open_demo_set_sub's is a stand-in).
DEVELOPER_ROWS = [
    ('0x8009F938', 'set_item_equip_00', 184, 'FNO_', 'equip_item_by_kind_and_type'),
    ('0x800909A0', 'to_camera_zero_00', 206, 'FNO_', 'step_camera_view_angle_to_zero'),
    ('0x800C0F50', 'set_no_change_seq', 33, 'S_', 'hold_scene_music'),
    ('0x800A09F4', 'door_open_demo_set_sub', 209, 'FNO_', 'start_door_open_demo'),
]


def developer_row(addr, name, number, prefix):
    return (f'{addr}\tfunc_{addr[2:]}\t{name}\tscript call number {number}: the town call table 0x800D3CC8 entry '
            f'{number} = this function; developer symbol {prefix}{name} (TOWN.BIN symbol dump; rule proven by the '
            f'2026-09-08 research workflow; numbering corrected 2026-09-28 by the symbol-dump parse fix)\n')


class DeveloperNameTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        git(self.root, 'init', '-q')
        (self.root / 'include/sdk').mkdir(parents=True)
        (self.root / 'include/sdk/libgpu.h').write_text('void SetPriority(void *p, s32 a, s32 b);\n')
        (self.root / 'include/script_symbols.h').write_text(''.join(
            f'#define {prefix}{name} {number}\n' for _, name, number, prefix, _ in DEVELOPER_ROWS)
            + '#define Ftt_pad89 3015\n')
        (self.root / 'config').mkdir()
        (self.root / 'ledger').mkdir()
        (self.root / 'ledger/unions.jsonl').write_text('')
        self.base_rows = [developer_row(a, n, k, p) for a, n, k, p, _ in DEVELOPER_ROWS] + [
            '0x80067EF4\tfunc_80067EF4\tSetPriority\tlibgpu, directly before SetDrawMode\n',
            '0x800B0000\tfunc_800B0000\tset_script_flag_tt_pad89\tsets the flag word\n',
            '0x800B1000\tfunc_800B1000\tdispatch_event_d_8_a\ta coined name\n']
        self.names(self.base_rows)
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'base')
        self.base = git(self.root, 'rev-parse', 'HEAD')

    def tearDown(self):
        self.tmp.cleanup()

    def names(self, rows):
        (self.root / 'config/names.tsv').write_text('# header\n' + ''.join(rows))

    def renamed(self, index, new, extra=''):
        addr, name = self.base_rows[index].split('\t')[:3:2]
        return f'{addr}\tfunc_{addr[2:]}\t{new}\t{new} does it{extra} (renamed from {name})\n'

    def test_the_four_review_cases_fail(self):
        rows = [self.renamed(i, new) for i, (_, _, _, _, new) in enumerate(DEVELOPER_ROWS)] + self.base_rows[4:]
        self.names(rows)
        found = I.check_developer_names(self.root, self.base)
        self.assertEqual([(a, n, now) for a, n, now, _ in found],
                         [(a.lower(), n, [new]) for a, n, _, _, new in DEVELOPER_ROWS])
        self.assertIn('FNO_set_item_equip_00 in include/script_symbols.h', found[0][3])
        with redirect_stdout(io.StringIO()) as out:
            self.assertEqual(I.main([self.base, '--root', str(self.root), '--fail-new', '--no-layouts']), 1)
        self.assertIn('DEVELOPER 0x8009f938 set_item_equip_00 -> equip_item_by_kind_and_type', out.getvalue())

    def test_other_developer_families(self):
        rows = self.base_rows[:4] + [self.renamed(4, 'set_draw_priority'), self.renamed(5, 'set_pad_flag'),
                                     self.renamed(6, 'start_event_d')]
        self.names(rows)
        found = {n: why for _, n, _, why in I.check_developer_names(self.root, self.base)}
        self.assertEqual(set(found), {'SetPriority', 'set_script_flag_tt_pad89'})
        self.assertIn('include/sdk', found['SetPriority'])

    def test_owner_decision_and_per_image_rows_pass(self):
        decided = self.renamed(0, 'equip_item_by_kind_and_type',
                               '; owner decision 80: developer symbol renamed for readability')
        twin = '0x800909A0\tfunc_800909A0\tdungeon_camera_reset\tthe dungeon function at this address\n'
        self.names([decided] + self.base_rows[1:] + [twin])
        self.assertEqual(I.check_developer_names(self.root, self.base), [])


class PlacedDataRows(unittest.TestCase):
    """Data rows of a placed copy against the rows of its home."""

    def check(self, home_row=None, **changes):
        def row(at, **values):
            return dict(func_vram=at, row_kind='data', **values)
        home = [('D_0', 0, 4, 'typed_function_pointer', 'func_10'), ('D_4', 4, 8, 'switch_table', 'func_20'),
                ('D_C', 12, 4, 'alignment', 'func_20')]
        members = [('dungeon/D_0', 'dungeon/D_100'), ('dungeon/D_4', 'dungeon/D_104'), ('dungeon/D_C', 'dungeon/D_10C'),
                   ('dungeon/func_10', 'dungeon/func_110'), ('dungeon/func_20', 'dungeon/func_120')]
        copy = [row('D_100', owner='dungeon/func_110', data_kind='entry', ownership_status='evidenced'),
                row('D_104', owner='dungeon/func_120', data_kind='jump_table', ownership_status='evidenced'),
                row('D_10C', owner='dungeon/func_120', data_kind='alignment', ownership_status='evidenced')]
        copy[1].update(changes)
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / 'config/overlays').mkdir(parents=True)
            self.assertEqual(I.placed_data_row_problems(root), (0, []))
            (root / 'ledger/splits').mkdir(parents=True)
            (root / 'config/overlays/modules.json').write_text(json.dumps(dict(modules=[dict(
                key='m', container='dungeon', owned_data=[dict(foff=foff, size=size, kind=kind) for _, foff, size, kind, _ in home],
                data_members=[dict(id='dungeon/' + name, foff=foff, size=size) for name, foff, size, _, _ in home])])))
            (root / 'config/overlays/module_placements.json').write_text(json.dumps(dict(placements=[dict(
                module='m', members=[dict(home=a, row=b) for a, b in members])])))
            rows = [row(name, owner='dungeon/' + owner, data_kind='native_prefix', ownership_status='evidenced')
                    for name, _, _, _, owner in home]
            rows[1].update(home_row or {})
            (root / 'ledger/splits/dungeon.jsonl').write_text(''.join(json.dumps(r) + '\n' for r in rows + copy))
            return I.placed_data_row_problems(root)

    def test_right_rows_pass(self):
        self.assertEqual(self.check(), (3, []))

    def test_wrong_owner_kind_and_status(self):
        for field, value in (('owner', 'dungeon/func_110'), ('owner', 'dungeon/func_20'), ('data_kind', 'alignment'),
                             ('ownership_status', 'guess')):
            count, problems = self.check(**{field: value})
            self.assertEqual((count, len(problems)), (3, 1), (field, value))
            self.assertIn(f'dungeon/D_104: {field} is {value}', problems[0])

    def test_missing_row(self):
        self.assertIn('is missing', self.check(func_vram='D_999')[1][0])

    def test_wrong_row_of_the_home(self):
        for field, value in (('data_kind', 'entry'), ('ownership_status', 'owner-unresolved')):
            count, problems = self.check(home_row={field: value})
            self.assertEqual((count, len(problems)), (3, 1), (field, value))
            self.assertIn('dungeon/D_4: the row of the home', problems[0])


class DataOwners(unittest.TestCase):
    """The owner of a data row stands in two files."""

    def test_both_files_agree(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / 'config/overlays').mkdir(parents=True)
            (root / 'ledger').mkdir()
            row = dict(id='dungeon/D_0', owner='dungeon/func_10', ownership_status='evidenced')
            (root / 'ledger/rows.jsonl').write_text(json.dumps(row) + '\n')
            for changes, want in (({}, 0), (dict(owner=None), 1), (dict(owner=None, ownership_status='owner-unresolved'), 2)):
                (root / 'config/overlays/dungeon.rodata_owners.jsonl').write_text(
                    json.dumps(dict(row, **changes)) + '\n' + json.dumps(dict(row, id='dungeon/D_retired', owner=None)) + '\n')
                count, problems = I.data_owner_problems(root)
                self.assertEqual((count, len(problems)), (1, want), changes)


class SwitchRecords(unittest.TestCase):
    """Records of the constants that a routine brings along."""

    def check(self, line='0x18\t0x20\town:data\tx\ty', disc=True, more=(), data=bytes(range(64)), entry=True, true_name=None, **changes):
        record = dict(owner='dungeon/func_40', foff='0x8', vma='0x80100008', size=16, rows=['dungeon/D_8'],
                      sha256=hashlib.sha256(data[8:24]).hexdigest())
        record.update(changes)
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            for name in ('config/overlays', 'config/closure', 'ledger', I.placed_copies.CONTAINER_DIR):
                (root / name).mkdir(parents=True)
            self.assertEqual(I.switch_record_problems(root), (0, 0, 0, []))
            if disc:
                (root / I.placed_copies.CONTAINER_DIR / I.placed_copies.CONTAINERS['dungeon']).write_bytes(data)
            (root / 'config/overlays/dungeon.switch_tables.jsonl').write_text(
                ''.join(json.dumps(r) + '\n' for r in (record, *more)))
            (root / 'config/closure/dungeon.000.tsv').write_text('# text\n' + line + '\n')
            (root / 'ledger/rows.jsonl').write_text(json.dumps(dict(id='dungeon/D_0')) + '\n' + json.dumps(
                dict(id='dungeon/func_40', true_name=true_name, foff=0x40)) + '\n')
            entries = {'dungeon/func_40': dict(foff=0x40, vma=0x80100040)} if entry else {}
            with mock.patch.object(I.linklist, 'load', return_value=({}, {}, entries, {})):
                return I.switch_record_problems(root)

    def test_right_record_passes(self):
        self.assertEqual(self.check(), (1, 1, 1, []))
        self.assertEqual(self.check(disc=False), (1, 0, 1, []))

    def test_owner_without_a_link_list(self):
        self.assertEqual(self.check(entry=False, true_name='func_80100040'), (1, 1, 0, []))
        self.assertIn('its owner gives 0x80100108', self.check(entry=False, true_name='func_80100140')[3][0])
        for name in (None, 'update_actor'):
            self.assertIn('no row and no link list', self.check(entry=False, true_name=name)[3][0])
        self.assertIn('no row and no link list', self.check(owner='dungeon/func_DEAD')[3][0])

    def test_padding_in_a_record(self):
        data = bytes(range(20)) + bytes(4) + bytes(40)
        digest = hashlib.sha256(data[8:24]).hexdigest()
        self.assertIn('last word is zero', self.check(data=data, sha256=digest)[3][0])
        with mock.patch.object(I, 'ZERO_LAST_WORD', {('dungeon', 8)}):
            self.assertEqual(self.check(data=data, sha256=digest)[3], [])

    def test_a_short_record_has_the_digest_of_sixteen_bytes(self):
        data = bytes(range(64))
        short, window = (hashlib.sha256(data[8:8 + n]).hexdigest() for n in (8, 16))
        self.assertEqual(self.check(size=8, hash_size=16, sha256=window)[3], [])
        self.assertIn('the 16 bytes', self.check(size=8, hash_size=16, sha256=short)[3][0])
        for changes in (dict(sha256=short), dict(sha256=window), dict(sha256=short, hash_size=8)):
            self.assertIn('needs hash_size 16', self.check(size=8, **changes)[3][0])
        self.assertIn('needs hash_size 16', self.check(hash_size=32)[3][0])

    def test_a_record_that_is_gone_needs_something_that_holds_its_bytes(self):
        def record(foff, size):
            return json.dumps(dict(owner='dungeon/func_40', foff=hex(foff), size=size)) + '\n'
        for name, now, row, line, module, want in (
                ('still there', record(8, 16), '', '', [], 0), ('shorter', record(8, 12), '', '', [], 1), ('gone', '', '', '', [], 1),
                ('taken in by a longer record', record(4, 20), '', '', [], 0), ('half of it', record(4, 12), '', '', [], 1),
                ('a data row and a line', '', dict(id='dungeon/D_8', container='dungeon', func='D_8', foff=8, size=8),
                 '0x10\t0x18\town:data\tx\ty\n', [], 0),
                ('a routine is no data', '', dict(id='dungeon/func_8', container='dungeon', func='func_8', foff=8, size=16), '', [], 1),
                ('constants of a module', '', '', '', [dict(section='.rodata', foff=8, size=16)], 0),
                ('code of a module', '', '', '', [dict(section='.text.*', foff=8, size=16)], 1)):
            with tempfile.TemporaryDirectory() as folder:
                root = Path(folder)
                for part in ('config/overlays', 'config/closure', 'ledger'):
                    (root / part).mkdir(parents=True)
                records = root / 'config/overlays/dungeon.switch_tables.jsonl'
                records.write_text(record(8, 16))
                git(root, 'init', '-q')
                git(root, 'add', '-A')
                git(root, 'commit', '-qm', 'base')
                records.write_text(now)
                (root / 'ledger/rows.jsonl').write_text(json.dumps(row) + '\n' if row else '')
                (root / 'config/closure/dungeon.000.tsv').write_text(line)
                (root / 'config/overlays/modules.json').write_text(json.dumps(dict(modules=[
                    dict(key='m', container='dungeon', allocations=module)])))
                (root / 'config/overlays/module_placements.json').write_text(json.dumps(dict(placements=[])))
                self.assertEqual(len(I.lost_record_problems(root, 'HEAD')), want, name)

    def test_each_fault_is_named(self):
        data = bytes(range(64))
        second = dict(owner='dungeon/func_40', foff='0x10', vma='0x80100010', size=8, hash_size=16, rows=[],
                      sha256=hashlib.sha256(data[16:32]).hexdigest())
        for changes, text in ((dict(sha256='0' * 64), 'digest'), (dict(size=12), 'hash_size 16'), (dict(vma='0x8010000C'), 'loaded at'),
                              (dict(rows=['dungeon/D_0']), 'retired row'), (dict(more=[second]), 'shares bytes'),
                              (dict(line='0x17\t0x20\town:data\tx\ty'), 'ownership line'),
                              (dict(line='0x0\t0x9\town:untyped\tx\ty'), 'ownership line')):
            problems = self.check(**changes)[3]
            self.assertEqual(len(problems), 1, (changes, problems))
            self.assertIn(text, problems[0])


if __name__ == '__main__':
    unittest.main()
