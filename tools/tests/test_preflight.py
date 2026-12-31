"""Tests of tools/preflight.py: the pure parts and the idempotence and precondition steps on a scratch git tree."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import types
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT/'tools'))
import preflight as P  # noqa: E402


def git(root, *argv):
    return subprocess.run(['git', *argv], cwd=root, check=True, capture_output=True, text=True).stdout


class Scratch:
    """A small committed tree: BASE commit, then one change commit."""
    def __init__(self):
        self.dir = tempfile.TemporaryDirectory()
        self.root = Path(self.dir.name)
        git(self.root, 'init', '-q')
        git(self.root, 'config', 'user.name', 't')
        git(self.root, 'config', 'user.email', 't@invalid')
        (self.root/'ledger').mkdir()
        (self.root/'ledger/rows.jsonl').write_text('{"id": "a"}\n')
        (self.root/'src').mkdir()
        (self.root/'src/a.c').write_text('int a;\n')
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'base')
        self.base = git(self.root, 'rev-parse', 'HEAD').strip()

    def commit(self, files):
        for name, text in files.items():
            (self.root/name).parent.mkdir(parents=True, exist_ok=True)
            (self.root/name).write_text(text)
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'change')

    def preflight(self, **kw):
        args = types.SimpleNamespace(root=str(self.root), base=self.base, accept_rises=None, header_moves=None, allow_ledger=[],
                                     build='auto', extra_gates=None, receipt=None, keep_going=False, only=None,
                                     skip=None, regenerate=False)
        vars(args).update(kw)
        return P.Preflight(args)


class PureTests(unittest.TestCase):
    def test_refusals_match_accepted_rises(self):
        err = ('src/a.c: pointer_casts 28 > baseline 23\n'
               'src/a.c::f#1: pointer_casts 22 > baseline 15\n'
               'src/b.c::<global>: local_externs 1 > baseline 0\n')
        found, other = P.parse_refusals(err)
        self.assertEqual(other, [])
        self.assertIn(('src/a.c', '<file>', 'pointer_casts', 23, 28), found)
        self.assertIn(('src/b.c', '<global>', 'local_externs', 0, 1), found)
        with tempfile.NamedTemporaryFile('w', suffix='.tsv', delete=False) as t:
            t.write('file\tfunction\tclass\tbefore\tafter\treason\n'
                    'src/a.c\t<file>\tpointer_casts\t23\t28\twhy\nsrc/a.c\tf#1\tpointer_casts\t15\t22\twhy\n')
        try:
            accepted = P.read_rises(t.name)
        finally:
            os.unlink(t.name)
        self.assertEqual(found - accepted, {('src/b.c', '<global>', 'local_externs', 0, 1)})

    def test_added_tokens_net_of_removed(self):
        # the sample tokens are assembled here so that this file does not itself carry them
        first, second = 'run' + '12', 'run' + '99'
        diff = ('diff --git a/ledger/x.jsonl b/ledger/x.jsonl\n+++ b/ledger/x.jsonl\n'
                '+{"evidence": "see %s output"}\n-{"evidence": "see %s output"}\n'
                '+{"evidence": "batchAC9 proof"}\n'
                'diff --git a/tools/prepublish_scan.py b/tools/prepublish_scan.py\n+PATTERN = "%s"\n'
                % (first, first, second))
        self.assertEqual(P.added_tokens(diff), [('ledger/x.jsonl', 'batchAC9')])

    def test_added_tokens_over_the_parts_of_one_table(self):
        part = 'diff --git a/config/g/entries.%s.jsonl b/config/g/entries.%s.jsonl\n'
        one, other = part % ('001', '001'), part % ('003', '003')
        row = '{"evidence": "batchAC9: exact"}\n'
        self.assertEqual(P.added_tokens(one + '-' + row + other + '+' + row), [])
        self.assertEqual(P.added_tokens(one + '-' + row + other + '+' + row + '+' + row), [('config/g/entries.jsonl', 'batchAC9')])
        self.assertEqual(P.added_tokens(one + '-' + row + part.replace('entries', 'views') % ('003', '003') + '+' + row), [('config/g/views.jsonl', 'batchAC9')])

    def test_home_prefix_never_spelled_verbatim(self):
        # the landing's privacy scrub refuses a changed file holding the home prefix
        self.assertNotIn(b'/' b'home/', (ROOT/'tools/preflight.py').read_bytes())

    def test_publish_rises_against_base(self):
        head = P.publish_counts([{'rule': 'email', 'path': 'tools/tests/test_x.py'},
                                 {'rule': 'email', 'path': 'tools/tests/test_x.py'},
                                 {'rule': 'size', 'path': 'unchanged.txt'}], {'tools/tests/test_x.py'})
        base = {('tools/tests/test_x.py', 'email'): 1}
        self.assertEqual(P.publish_rises(head, base), [(('tools/tests/test_x.py', 'email'), 1, 2)])
        self.assertEqual(P.publish_rises(head, {('tools/tests/test_x.py', 'email'): 2}), [])

    def test_stale_build_inputs(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            (root/'config/link').mkdir(parents=True)
            (root/'config/link/kept.json').write_text('{}')
            (root/'build').mkdir()
            (root/'build/build.mk').write_text(
                'build/.state/linkinputs.ok: config/link/kept.json config/link/gone.json\n\tstamp\n'
                'build/x.o: src/x.c\n')
            self.assertEqual(P.stale_build_inputs(root/'build/build.mk', root), ['config/link/gone.json'])

    def test_content_id_leaves_landing_outputs_out(self):
        s = Scratch()
        before = P.content_id(s.root)
        s.commit({'STATUS.md': 'x\n', 'ledger/levels.jsonl': '{}\n', 'src/dungeon/INDEX.md': 'i\n',
                  'tools/lint/debt_baseline.json': '{}\n'})
        self.assertEqual(P.content_id(s.root), before)
        s.commit({'src/a.c': 'int b;\n'})
        self.assertNotEqual(P.content_id(s.root), before)


class StepTests(unittest.TestCase):
    def test_clean_refuses_untracked_file(self):
        s = Scratch()
        pf = s.preflight()
        self.assertIn('no change', pf.step_clean())
        (s.root/'src/new.c').write_text('int n;\n')
        with self.assertRaises(P.StepFailure) as cm:
            pf.step_clean()
        self.assertIn('src/new.c', str(cm.exception))

    def test_regeneration_that_rewrites_a_file_fails_and_restores(self):
        s = Scratch()
        (s.root/'tools').mkdir()
        (s.root/'tools/gen.py').write_text("open('ledger/rows.jsonl','w').write('{\"id\": \"b\"}\\n')\n")
        git(s.root, 'add', '-A')
        git(s.root, 'commit', '-qm', 'tool')
        pf = s.preflight()
        with self.assertRaises(P.StepFailure) as cm:
            pf.regen('registry', ['tools/gen.py'])
        self.assertIn('ledger/rows.jsonl', str(cm.exception))
        self.assertEqual((s.root/'ledger/rows.jsonl').read_text(), '{"id": "a"}\n')
        self.assertEqual(P.status_paths(s.root), [])

    def test_regenerate_mode_keeps_the_rewrite(self):
        s = Scratch()
        (s.root/'tools').mkdir()
        (s.root/'tools/gen.py').write_text("open('ledger/rows.jsonl','w').write('{\"id\": \"b\"}\\n')\n")
        git(s.root, 'add', '-A')
        git(s.root, 'commit', '-qm', 'tool')
        pf = s.preflight(regenerate=True)
        self.assertIn('rewrote ledger/rows.jsonl', pf.regen('registry', ['tools/gen.py']))
        self.assertEqual((s.root/'ledger/rows.jsonl').read_text(), '{"id": "b"}\n')

    def test_regenerate_alone_is_partial_and_keeps_the_full_receipt(self):
        s = Scratch()
        receipt = s.root/'build/preflight/receipt.json'
        receipt.parent.mkdir(parents=True)
        receipt.write_text('full')
        steps = P.Preflight.STEPS
        P.Preflight.STEPS = (('git', 'pre'), ('clean', 'pre'))
        try:
            code = P.main(['--root', str(s.root), '--base', s.base, '--regenerate'])
        finally:
            P.Preflight.STEPS = steps
        self.assertEqual(code, 0)
        self.assertEqual(receipt.read_text(), 'full')
        kept = json.loads((s.root/'build/preflight/receipt.regenerate.json').read_text())
        self.assertEqual(kept['result'], 'PARTIAL')
        self.assertTrue(kept['selection']['regenerate'])

    def test_publish_scan_output_must_agree_with_its_exit_status(self):
        report = json.dumps({'findings': [{'file': 'src/a.c', 'rule': 'x'}]})
        self.assertEqual(len(P.scan_findings(1, report, '', 'scan')), 1)
        self.assertEqual(P.scan_findings(0, '{"findings": []}', '', 'scan'), [])
        for code, out in ((1, ''), (1, 'not json'), (0, ''), (2, '{"findings": []}'), (0, report), (1, '{"findings": []}'),
                          (0, '[]'), (0, '{"findings": null}')):
            with self.assertRaises(P.StepFailure, msg=(code, out)):
                P.scan_findings(code, out, 'Traceback', 'scan')

    def test_publish_scan_reads_the_large_files_a_change_touches(self):
        """A large file is a size finding on both sides, so only its text can say what the change put into it."""
        s, line, mail = Scratch(), 'x' * 99 + '\n', 'write to a.person' + '@' + 'mail.org\n'
        (s.root/'tools').mkdir()
        (s.root/'tools/prepublish_scan.py').write_text((ROOT/'tools/prepublish_scan.py').read_text())
        (s.root/'tools/prepublish_allowlist.txt').write_text('ledger/listed.jsonl size\ntools/* *\n')
        big = line * ((1 << 20) // len(line) + 1)
        for name in ('listed', 'other', 'untouched'):
            (s.root/'ledger'/(name + '.jsonl')).write_text(big + (mail if name != 'listed' else ''))
        git(s.root, 'add', '-A')
        git(s.root, 'commit', '-qm', 'large files, two with an address')
        s.base = git(s.root, 'rev-parse', 'HEAD').strip()
        s.commit({'ledger/other.jsonl': big + line + mail, 'ledger/listed.jsonl': big + line})
        self.assertIn('no rule counts more', s.preflight().step_publish_scan())
        s.commit({'ledger/listed.jsonl': big + mail})
        with self.assertRaisesRegex(P.StepFailure, 'ledger/listed.jsonl email 0 -> 1'):
            s.preflight().step_publish_scan()

    def test_crashing_regeneration_restores_what_it_wrote(self):
        s = Scratch()
        (s.root/'tools').mkdir()
        (s.root/'tools/gen.py').write_text("import sys\nopen('ledger/rows.jsonl','w').write('half')\n"
                                           "open('src/new.c','w').write('x')\nsys.exit(1)\n")
        git(s.root, 'add', '-A')
        git(s.root, 'commit', '-qm', 'tool')
        for regenerate in (False, True):
            pf = s.preflight(regenerate=regenerate)
            with self.assertRaises(P.StepFailure):
                pf.regen('registry', ['tools/gen.py'])
            self.assertEqual((s.root/'ledger/rows.jsonl').read_text(), '{"id": "a"}\n')
            self.assertEqual(P.status_paths(s.root), [])

    def test_base_equal_to_head_is_partial(self):
        s = Scratch()
        steps = P.Preflight.STEPS
        P.Preflight.STEPS = (('git', 'pre'), ('clean', 'pre'))
        out = s.root.parent/(s.root.name+'-receipt.json')
        try:
            code = P.main(['--root', str(s.root), '--base', s.base, '--receipt', str(out)])
            receipt = json.loads(out.read_text())
        finally:
            P.Preflight.STEPS = steps
            out.unlink(missing_ok=True)
        self.assertEqual((code, receipt['result']), (0, 'PARTIAL'))

    def test_landing_unit_modules_are_in_the_preflight_list(self):
        import re
        text = (ROOT/'tools/build/land_make.py').read_text()
        lander = set(re.findall(r"'(tools\.[\w.]*test_\w+)'", text[text.index('    tests = ['):text.index("    env = dict(os.environ, PYTHONPATH")]))
        self.assertTrue(lander and lander <= set(P.LANDING_TESTS), lander - set(P.LANDING_TESTS))

    def test_new_ledger_file_needs_allow(self):
        s = Scratch()
        s.commit({'ledger/new_facts.jsonl': '{}\n'})
        with self.assertRaises(P.StepFailure):
            s.preflight().step_new_ledgers()
        self.assertIn('all allowed', s.preflight(allow_ledger=['ledger/new_facts']).step_new_ledgers())

    def test_receipt_and_exit_status(self):
        s = Scratch()
        out = s.root.parent/(s.root.name+'-receipt.json')
        try:
            code = P.main(['--root', str(s.root), '--base', s.base, '--only', 'git,clean,build-file',
                           '--receipt', str(out)])
            receipt = json.loads(out.read_text())
        finally:
            out.unlink(missing_ok=True)
        self.assertEqual(code, 0)
        self.assertEqual(receipt['result'], 'PARTIAL')   # a selection never makes a landing receipt
        self.assertEqual(receipt['content_id'], P.content_id(s.root))
        self.assertEqual([x['step'] for x in receipt['steps']], ['git', 'clean', 'build-file'])

    def test_missing_private_input_is_a_skip_not_a_pass(self):
        s = Scratch()
        pf = s.preflight()
        with self.assertRaises(P.StepSkip):
            pf.step_extra_gates()

    def unit_step(self, files):
        s = Scratch()
        passes = 'import unittest\nclass T(unittest.TestCase):\n    def test_x(self):\n        pass\n'
        s.commit({'tools/tests/test_a.py': passes, 'tools/tests/test_b.py': passes, **files})
        with patch.object(P, 'LANDING_TESTS', ('tools.tests.test_a', 'tools.tests.test_b')):
            return s.preflight().step_unit()

    def test_a_changed_test_beside_a_module_of_its_directorys_name_runs(self):
        good = 'import unittest\nclass T(unittest.TestCase):\n    def test_x(self):\n        self.assertTrue(%s)\n'
        beside = {'tools/census.py': 'raise ImportError("not this one")\n'}
        self.assertIn('1 changed-tool', self.unit_step({**beside, 'tools/census/tests/test_census.py': good % 'True'}))
        with self.assertRaises(P.StepFailure):
            self.unit_step({**beside, 'tools/census/tests/test_census.py': good % 'False'})

    def test_a_changed_test_that_skips_itself_as_a_whole_is_no_failure(self):
        self.assertIn('1 changed-tool', self.unit_step(
            {'tools/tests/test_x.py': 'import unittest\nraise unittest.SkipTest("no disc here")\n'}))

    def test_a_change_of_the_assembler_front_end_runs_its_tests_in_its_own_directory(self):
        tree = {'tools/maspsx/maspsx/__init__.py': 'VALUE = %d\n', 'tools/maspsx/tests/__init__.py': '', 'tools/maspsx/tests/util.py': 'WANT = 1\n',
                'tools/maspsx/tests/test_value.py': 'import unittest\nfrom maspsx import VALUE\nfrom .util import WANT\n'
                'class T(unittest.TestCase):\n    def test_x(self):\n        self.assertEqual(VALUE, WANT)\n'}
        program = 'tools/maspsx/maspsx/__init__.py'
        self.assertIn('0 changed-tool module(s) + the assembler front end', self.unit_step({**tree, program: 'VALUE = 1\n'}))
        with self.assertRaisesRegex(P.StepFailure, 'tools/maspsx: FAILED'):
            self.unit_step({**tree, program: 'VALUE = 2\n'})
        lab = self.unit_step({'tools/maspsx/aspsx/dead/test_sw.py': 'import util\n'})
        self.assertNotIn('front end', lab)                  # it needs the original assembler

    def test_a_file_listed_as_holding_no_test_is_not_run(self):
        bare = {'tools/lanes/test_hook.py': 'import sys\n'}
        with self.assertRaises(P.StepFailure):
            self.unit_step(bare)
        self.assertIn('0 changed-tool', self.unit_step(
            {**bare, 'tools/tests/known_failures.tsv': '# file\ntools/lanes/test_hook.py\tno-tests\ta hook\towner\n'}))

    def test_bare_numbers_of_items_and_people_are_refused(self):
        self.assertIn(('bare-ids', 'gate'), P.Preflight.STEPS)
        s = Scratch()
        pf = s.preflight()
        (s.root/'tools/lint').mkdir(parents=True, exist_ok=True)
        (s.root/'tools/lint/bare_ids.py').write_text((Path(P.__file__).resolve().parent/'lint/bare_ids.py').read_text())
        (s.root/'tools/lint/bare_ids_known.tsv').write_text('file\troutine\ttext\tcount\treason\n')
        (s.root/'include').mkdir(exist_ok=True)
        (s.root/'src').mkdir(exist_ok=True)
        (s.root/'include/item.h').write_text('s32 has_carried_item(s32 item_kind, s32 item_id);\n')
        (s.root/'src/a.c').write_text('s32 f(void) {\n    return has_carried_item(ITEM_KIND_HERB, ITEM_HEALING_HERB);\n}\n')
        self.assertIn('0 new', pf.step_bare_ids())
        (s.root/'src/a.c').write_text('s32 f(void) {\n    return has_carried_item(1, 8);\n}\n')
        with self.assertRaises(P.StepFailure):
            pf.step_bare_ids()

    def test_a_second_written_form_is_refused(self):
        self.assertIn(('one-form', 'gate'), P.Preflight.STEPS)
        s = Scratch()
        pf = s.preflight()
        (s.root/'tools/lint').mkdir(parents=True, exist_ok=True)
        for name in ('one_form.py', 'bare_ids.py'):
            (s.root/'tools/lint'/name).write_text((Path(P.__file__).resolve().parent/'lint'/name).read_text())
        (s.root/'src').mkdir(exist_ok=True)
        (s.root/'src/a.c').write_text('s32 f(s32 n) {\n    return n << 16;\n}\n')
        self.assertIn('0 new', pf.step_one_form())
        (s.root/'src/a.c').write_text('s32 f(s32 n)\n{\n    return n << 0x10;\n}\n')
        with self.assertRaises(P.StepFailure):
            pf.step_one_form()

    def test_the_names_of_the_callbacks_need_the_disc(self):
        s = Scratch()
        pf = s.preflight()
        for step in ('bound-names', 'callback-names'):
            self.assertIn((step, 'gate'), P.Preflight.STEPS)
        (s.root/'tools/lint').mkdir(parents=True, exist_ok=True)
        for name in ('bound_names.py', 'callback_names.py'):
            (s.root/'tools/lint'/name).write_text((Path(P.__file__).resolve().parent/'lint'/name).read_text())
        (s.root/'config').mkdir(exist_ok=True)
        (s.root/'config/names.tsv').write_text('')
        with self.assertRaisesRegex(P.StepFailure, 'NOT ASKED'):
            pf.step_callback_names()

    def test_a_free_standing_block_is_refused(self):
        self.assertIn(('bare-blocks', 'gate'), P.Preflight.STEPS)
        s = Scratch()
        pf = s.preflight()
        tools = Path(P.__file__).resolve().parent
        for name in ('lint/bare_blocks.py', 'lint/bare_ids.py', 'readability/score.py'):
            (s.root/'tools'/name).parent.mkdir(parents=True, exist_ok=True)
            (s.root/'tools'/name).write_text((tools/name).read_text())
        (s.root/'src').mkdir(exist_ok=True)
        (s.root/'src/a.c').write_text('void f(s32 n) {\n    g(n);\n}\n')
        self.assertIn('0 new', pf.step_bare_blocks())
        (s.root/'src/a.c').write_text('void f(s32 n) {\n    {\n        g(n);\n    }\n}\n')
        with self.assertRaises(P.StepFailure):
            pf.step_bare_blocks()

    def test_a_second_source_for_a_routine_of_a_monster_is_refused(self):
        self.assertIn(('slot-copies', 'gate'), P.Preflight.STEPS)
        s = Scratch()
        pf = s.preflight()
        (s.root/'tools/lint').mkdir(parents=True, exist_ok=True)
        (s.root/'ledger').mkdir(exist_ok=True)
        (s.root/'tools/lint/slot_copies.py').write_text((Path(P.__file__).resolve().parent/'lint/slot_copies.py').read_text())
        rows = [dict(id='dungeon/func_%X' % foff, container='dungeon', func='func_%X' % foff, foff=foff, size=32)
                for foff in (0x9950E8, 0x99B0E8)]
        (s.root/'ledger/rows.jsonl').write_text(''.join(json.dumps(r) + '\n' for r in rows))
        one = [json.dumps(dict(id=r['id'], path='src/a.c')) + '\n' for r in rows]
        (s.root/'ledger/layout.jsonl').write_text(''.join(one))
        self.assertIn('0 problems', pf.step_slot_copies())
        (s.root/'ledger/layout.jsonl').write_text(one[0] + one[1].replace('src/a.c', 'src/b.c'))
        with self.assertRaises(P.StepFailure):
            pf.step_slot_copies()

    def test_declaration_coverage_is_a_report_only_step_after_the_agreement_gate(self):
        names = [name for name, _ in P.Preflight.STEPS]
        self.assertEqual(names.index('decl-coverage'), names.index('decl-agreement') + 1)
        s = Scratch()
        pf = s.preflight(covered_disagreements=['holds.tsv'])
        seen = []
        pf.checked = lambda name, argv, **kw: seen.append((name, argv)) or 'line'
        self.assertEqual(pf.step_decl_coverage(), 'line')
        name, argv = seen[0]
        self.assertEqual((name, argv[:4]), ('decl-coverage', ['tools/lint/decl_agreement.py', '--disagreement-coverage',
                                                              '--root', str(s.root)]))
        self.assertEqual(argv[-2:], ['--covered', str(Path('holds.tsv').resolve())])
        self.assertNotIn('--fail-uncovered', argv)

    def docs_step(self, *answers):
        pf = Scratch().preflight()
        pf.tmp.mkdir(parents=True, exist_ok=True)
        answers = list(answers)
        pf.tool = lambda *argv, **kw: answers.pop(0)
        return pf.step_docs()

    def test_the_pages_are_checked_after_the_steps_that_read_the_source(self):
        names = [name for name, _ in P.Preflight.STEPS]
        self.assertGreater(names.index('docs'), names.index('header-declarations'))
        good = (0, 'figures: 1 old, 0 errors\n', '')
        self.assertEqual(self.docs_step(good, (0, '75 pages; 0 findings\n', '')), '75 pages; 0 findings; figures: 1 old, 0 errors')
        with self.assertRaisesRegex(P.StepFailure, 'link docs/a.md:3 gone.md'):
            self.docs_step(good, (1, 'old\tSTATUS.md:9\tdocs/B.md\tolder\nlink\tdocs/a.md:3\tgone.md\tno file\n1 pages; 1 findings\n', ''))
        with self.assertRaisesRegex(P.StepFailure, 'no block is called'):
            self.docs_step((1, 'ERROR: README.md: no block is called x\nfigures: 0 old, 1 errors\n', ''))

    def test_a_check_of_the_pages_that_takes_too_long_was_not_run(self):
        late = (124, '', 'timeout after 600s')
        with self.assertRaisesRegex(P.StepSkip, 'NOT RUN'):
            self.docs_step(late)
        with self.assertRaisesRegex(P.StepSkip, 'NOT RUN'):
            self.docs_step((0, 'figures: 0 old, 0 errors\n', ''), late)
        code, out, err = P.run([sys.executable, '-u', '-c', 'import sys,time; print("a"); print("b", file=sys.stderr); time.sleep(20)'],
                               '.', timeout=2)
        self.assertEqual((code, out, err), (124, 'a\n', 'b\n\ntimeout after 2s'))

    def test_the_check_of_the_pages_waits_for_a_busy_disk(self):
        pf = Scratch().preflight()
        pf.tmp.mkdir(parents=True, exist_ok=True)
        waits = []
        pf.tool = lambda *argv, timeout=None, **kw: waits.append(timeout) or (0, 'done\n', '')
        pf.step_docs()
        self.assertEqual(len(waits), 2)
        self.assertGreaterEqual(min(waits), 300)    # the same check once took 104 s for 5 s of work

    def test_a_file_laid_out_in_another_way_stops_the_preflight(self):
        self.assertIn(('format', 'gate'), P.Preflight.STEPS)
        s = Scratch()
        tool = 'tools/format/format.py'
        # a stand-in for the program: it refuses each file that holds a tab
        s.commit({tool: 'import sys\nbad = [n for n in sys.argv[4:] if "\\t" in open(sys.argv[2] + "/" + n).read()]\nprint(*bad, "%d files" % len(sys.argv[4:]), sep="\\n")\nsys.exit(bool(bad))\n'})
        s.base = git(s.root, 'rev-parse', 'HEAD').strip()
        s.commit({'src/a.c': 'int a;\nint b;\n', 'docs/x.md': '\t\n'})
        def step():
            pf = s.preflight()
            pf.tmp.mkdir(parents=True, exist_ok=True)
            return pf.step_format()
        self.assertEqual(step(), '1 files')
        s.commit({'src/b.c': '\tint c;\n'})
        with self.assertRaisesRegex(P.StepFailure, 'first src/b.c; run python3'):
            step()
        s.commit({tool: 'import sys\nprint("needs clang-format 1", file=sys.stderr)\nsys.exit(2)\n'})
        with self.assertRaisesRegex(P.StepSkip, 'NOT CHECKED: needs clang-format 1'):       # never a pass
            step()
        git(s.root, 'rm', '-q', tool)
        git(s.root, 'commit', '-qm', 'without')
        with self.assertRaisesRegex(P.StepFailure, 'takes tools/format/format.py out of the tree'):
            step()
        s.base = git(s.root, 'rev-parse', 'HEAD').strip()                                    # a tree that never had it
        s.commit({'src/b.c': 'int c;\n'})
        self.assertEqual(step(), 'the tree has no formatter')

    def test_the_formatter_looks_at_every_file_that_it_was_asked_for(self):
        s = Scratch()
        tool = 'tools/format/format.py'
        s.commit({tool: 'x\n', 'include/b.h': 'int b;\n'})
        for own, says, fits in ((False, '2 files, 0 would change, 0 refused', True), (False, '1 files, 0 would change, 0 refused', False), (False, '', False), (False, 'fine', False), (False, '22 files', False),
                                (True, '3 files, 0 would change, 0 refused', True), (True, '2 files, 0 would change, 0 refused', False), (True, '0 files, 0 would change, 0 refused', False)):
            s.commit({tool: 'print(%r)\n' % says, 'src/a.c': 'int a;\n'})
            s.base = git(s.root, 'rev-parse', 'HEAD^' if own else 'HEAD').strip()
            if not own:                                                                     # two changed files; with `own` the program itself changed, so all three are asked
                s.commit({'src/a.c': 'int c; /* %s */\n' % says, 'src/c.c': 'int d; /* %s */\n' % says})
            pf = s.preflight()
            pf.tmp.mkdir(parents=True, exist_ok=True)
            if fits:
                self.assertEqual(pf.step_format(), says)
            else:
                with self.assertRaisesRegex(P.StepFailure, 'was asked for %d files' % (3 if own else 2)):
                    pf.step_format()

    def test_a_name_that_git_would_quote_is_seen(self):
        s = Scratch()
        s.commit({'src/\u00e9.c': 'int c;\n', 'src/a "b"\t.c': 'int d;\n', 'src/c d.c': 'int e;\n'})
        git(s.root, 'rm', '-q', 'src/a.c')
        git(s.root, 'commit', '-qm', 'without')
        pf = s.preflight()
        self.assertEqual(sorted(pf.changed()), [('A', 'src/a "b"\t.c'), ('A', 'src/c d.c'), ('A', 'src/\u00e9.c'), ('D', 'src/a.c')])
        self.assertIn('+++ b/src/\u00e9.c', P.git(s.root, 'diff', '--no-renames', s.base, 'HEAD'))
        self.assertEqual(s.preflight(base='HEAD').changed(), [])

    def test_the_rules_of_the_layout_taken_away_stop_the_preflight(self):
        s = Scratch()
        s.commit({'tools/format/format.py': 'import pathlib\npathlib.Path("tools/format/clang-format.yaml").read_text()\n', 'tools/format/clang-format.yaml': 'x\n'})
        s.base = git(s.root, 'rev-parse', 'HEAD').strip()
        git(s.root, 'rm', '-q', 'tools/format/clang-format.yaml')
        git(s.root, 'commit', '-qm', 'without')
        pf = s.preflight()
        pf.tmp.mkdir(parents=True, exist_ok=True)
        with self.assertRaises(P.StepFailure):
            pf.step_format()

    def test_headers_that_disagree_stop_the_preflight(self):
        self.assertIn(('header-declarations', 'gate'), P.Preflight.STEPS)
        pf = Scratch().preflight()
        seen = []
        pf.checked = lambda name, argv, **kw: seen.append((name, argv[:2], kw)) or 'line'
        self.assertEqual(pf.step_header_declarations(), 'line')
        self.assertEqual(seen, [('header-declarations', ['tools/lint/decl_agreement.py', '--headers'], {})])

    def test_a_failing_row_database_names_its_first_problem_and_the_layout_read(self):
        # a failed check's last line was only "2 problems": the step now names the first and keeps the layout state
        s = Scratch()
        pf = s.preflight()

        def failing(name, argv, **kw):
            (pf.tmp/'row-db.log').write_text('decoded registry OK: 4 functions\ntown: src/town/a.c missing\n'
                                             'town: frozen baseline for town/a.c missing\n2 problems')
            raise P.StepFailure('2 problems (exit 1; log %s)' % (pf.tmp/'row-db.log'))
        pf.checked = failing
        pf.tool = lambda *argv, **kw: (0, 'ledgers: ledger/layout_inline.jsonl absent\nre-read: passes\n', '')
        with self.assertRaises(P.StepFailure) as caught:
            pf.step_row_db()
        self.assertTrue(str(caught.exception).startswith('first: town: src/town/a.c missing; 2 problems (exit 1;'))
        self.assertTrue(str(caught.exception).endswith('; layout re-read: passes'))
        self.assertIn('--- row layout state\nledgers: ledger/layout_inline.jsonl absent', (pf.tmp/'row-db.log').read_text())
        crash = 'decoded registry OK: 4\n--- stderr\nTraceback (most recent call last):\n  x\nValueError: two rows share a source path: p'
        self.assertEqual(P.first_row_problem(crash), 'ValueError: two rows share a source path: p')

    def test_copy_links_name_the_first_problem_and_a_missing_disc_is_no_pass(self):
        s = Scratch()
        pf = s.preflight()
        self.assertEqual(pf.step_copy_links(), 'no copy links')
        (s.root/'config/link').mkdir(parents=True)
        (s.root/'config/link/copy_links.json').write_text('{}')
        said = []
        pf.tool = lambda *argv, **kw: said.pop()
        said.append((0, 'copy links: 2 records and the calls of 3 homes asked, all agree\n', ''))
        self.assertIn('all agree', pf.step_copy_links())
        said.append((1, 'copy link: a is wrong\ncopy link: b is wrong\ncopy links: 2 records, 2 problems\n', ''))
        with self.assertRaisesRegex(P.StepFailure, '^first: copy link: a is wrong; copy links: 2 records, 2 problems'):
            pf.step_copy_links()
        said.append((2, '', 'copy links NOT CHECKED: the retail container X is needed\n'))
        with self.assertRaisesRegex(P.StepSkip, 'the retail container X is needed'):
            pf.step_copy_links()
        self.assertIn('copy-links', [name for name, _ in P.Preflight.STEPS])

    def test_first_failure_stops(self):
        s = Scratch()
        (s.root/'src/new.c').write_text('int n;\n')
        out = s.root.parent/(s.root.name+'-receipt.json')
        try:
            code = P.main(['--root', str(s.root), '--base', s.base, '--only', 'pre', '--receipt', str(out)])
            receipt = json.loads(out.read_text())
        finally:
            out.unlink(missing_ok=True)
        self.assertEqual(code, 1)
        self.assertEqual([x['step'] for x in receipt['steps']], ['git', 'clean'])
        self.assertEqual(receipt['steps'][-1]['status'], 'FAIL')


class DebtScanRiseTests(unittest.TestCase):
    """A per-file debt-scan rise passes only as an accepted row (class debt-scan:<kind>, exact counts) while that kind's
    total over the changed files does not grow (land_make's own rule); such rows are not debt_check rises."""
    def scratch(self):
        s = Scratch()
        s.commit({'tools/build/land_make.py': (ROOT/'tools/build/land_make.py').read_text(),
                  'include/a.h': 'extern volatile int x;\nextern volatile int y;\n', 'include/b.h': 'extern int z;\n'})
        s.base = git(s.root, 'rev-parse', 'HEAD').strip()
        return s

    def rows(self, s, *rows):
        path = s.root.parent/(s.root.name + '_rises.tsv')
        path.write_text('file\tfunction\tclass\tbefore\tafter\treason\n' + ''.join(
            '%s\t<file>\t%s\t%d\t%d\twhy\n' % r for r in rows))
        self.addCleanup(path.unlink)
        return str(path)

    def test_a_moved_declaration_needs_its_row(self):
        s = self.scratch()
        s.commit({'include/a.h': '', 'include/b.h': 'extern volatile int x;\n'})
        with self.assertRaisesRegex(P.StepFailure, 'new debt in changed C .1.: include/b.h volatile 0 -> 1$'):
            s.preflight().step_debt_scan()
        rises = self.rows(s, ('include/b.h', 'debt-scan:volatile', 0, 1))
        self.assertIn('1 accepted per-file rise', s.preflight(accept_rises=rises).step_debt_scan())
        self.assertEqual(P.read_rises(rises), set())
        self.assertEqual(P.read_rises(rises, scan=True), {('include/b.h', 'volatile', 0, 1)})

    def test_a_row_does_not_pass_a_growing_total(self):
        s = self.scratch()
        s.commit({'include/b.h': 'extern volatile int x2;\n'})
        rises = self.rows(s, ('include/b.h', 'debt-scan:volatile', 0, 1))
        with self.assertRaisesRegex(P.StepFailure, r'include/b.h volatile 0 -> 1 \(total over the changed files 0 -> 1\)'):
            s.preflight(accept_rises=rises).step_debt_scan()

    def test_a_file_list_longer_than_one_argument(self):
        s = self.scratch()
        pf = s.preflight()
        names = ['src/%s_%04d.c' % ('n' * 240, i) for i in range(600)]
        self.assertGreater(sum(map(len, names)), 128 * 1024)
        pf.changed = lambda: [('M', n) for n in names]
        self.assertIn('growth in 600 changed C files', pf.step_debt_scan())

    def test_a_row_with_other_counts_does_not_pass(self):
        s = self.scratch()
        s.commit({'include/a.h': '', 'include/b.h': 'extern volatile int x;\n'})
        rises = self.rows(s, ('include/b.h', 'debt-scan:volatile', 0, 2))
        with self.assertRaisesRegex(P.StepFailure, 'include/b.h volatile 0 -> 1$'):
            s.preflight(accept_rises=rises).step_debt_scan()


class EditedHeaderTests(unittest.TestCase):
    """--header-moves: a header that moved and was edited is counted against its old file, not against nothing."""
    OLD = 'extern volatile int x;\nvoid other(int) __asm__("f");\n'

    def scratch(self, new, table='include/a/x.h\tinclude/b/y.h\n'):
        s = Scratch()
        s.commit({'tools/build/land_make.py': (ROOT/'tools/build/land_make.py').read_text(), 'include/a/x.h': self.OLD})
        s.base = git(s.root, 'rev-parse', 'HEAD').strip()
        git(s.root, 'rm', '-q', 'include/a/x.h')
        s.commit({'include/b/y.h': new})
        path = s.root.parent/(s.root.name + '_moves.tsv')
        path.write_text('old_path\tnew_path\n' + table)
        self.addCleanup(path.unlink)
        return s, str(path)

    def test_a_moved_and_edited_header_keeps_its_counts(self):
        s, moves = self.scratch('extern int added;\n' + self.OLD)
        with self.assertRaisesRegex(P.StepFailure, 'include/b/y.h asm 0 -> 1'):
            s.preflight(header_moves=None).step_debt_scan()
        self.assertIn('growth in 1 changed C files', s.preflight(header_moves=moves).step_debt_scan())

    def test_what_the_edit_adds_fails(self):
        s, moves = self.scratch(self.OLD + 'void more(int) __asm__("g");\n')
        with self.assertRaisesRegex(P.StepFailure, 'include/b/y.h asm 1 -> 2'):
            s.preflight(header_moves=moves).step_debt_scan()

    def test_a_rise_elsewhere_is_not_paid_by_the_old_path(self):
        s, moves = self.scratch(self.OLD)
        s.commit({'include/c.h': 'extern volatile int z;\n'})
        rises = s.root.parent/(s.root.name + '_rises.tsv')
        rises.write_text('file\tfunction\tclass\tbefore\tafter\treason\ninclude/c.h\t<file>\tdebt-scan:volatile\t0\t1\twhy\n')
        self.addCleanup(rises.unlink)
        with self.assertRaisesRegex(P.StepFailure, r'include/c.h volatile 0 -> 1 .total over the changed files 1 -> 2'):
            s.preflight(header_moves=moves, accept_rises=str(rises)).step_debt_scan()

    def test_a_row_that_the_change_does_not_hold_fails(self):
        for table in ('include/a/z.h\tinclude/b/y.h\n', 'include/a/x.h\tinclude/b/z.h\n', 'include/a/x.h\ttools/build/land_make.py\n', 'include/a/x.h\n',
                      'include/a/x.h\tinclude/b/y.h\ninclude/a/x.h\t\n'):
            s, moves = self.scratch(self.OLD, table)
            with self.assertRaisesRegex(P.StepFailure, '--header-moves'):
                s.preflight(header_moves=moves).step_debt_scan()

    def test_a_header_that_went(self):
        s, moves = self.scratch('extern int added;\n', 'include/a/x.h\t\n')
        self.assertIn('no asm', s.preflight(header_moves=moves).step_debt_scan())


class ExactMoveTests(unittest.TestCase):
    """LL8: debt-scan and debt follow exact moves only (tools/lint/exact_moves.py); anything else stays strict."""
    GOTO = 'void f(void) {\n    goto done;\ndone:\n    return;\n}\n'
    TABLE = 'old_path\tnew_path\nsrc/town/func_80001000.c\tsrc/town/f.c\n'

    def scratch(self):
        s = Scratch()
        s.commit({'tools/build/land_make.py': (ROOT/'tools/build/land_make.py').read_text(),
                  'src/town/func_80001000.c': self.GOTO})
        s.base = git(s.root, 'rev-parse', 'HEAD').strip()
        return s

    def move(self, s, text=None, table=True):
        git(s.root, 'mv', 'src/town/func_80001000.c', 'src/town/f.c')
        files = {'ledger/file_moves.tsv': self.TABLE} if table else {}
        if text is not None:
            files['src/town/f.c'] = text
        s.commit(files)

    def test_exact_move_with_a_goto_passes(self):
        s = self.scratch()
        self.move(s)
        self.assertEqual(s.preflight().renamed(), {'src/town/f.c': 'src/town/func_80001000.c'})
        self.assertIn('no asm/volatile', s.preflight().step_debt_scan())

    def test_claimed_move_with_an_added_goto_fails(self):
        s = self.scratch()
        self.move(s, self.GOTO.replace('    return;', '    goto done;\n    return;'))
        with self.assertRaisesRegex(P.StepFailure, 'not exact moves, first src/town/func_80001000.c -> src/town/f.c .the bytes differ'):
            s.preflight().step_debt_scan()

    def test_unclaimed_move_with_an_added_goto_fails(self):
        s = self.scratch()
        self.move(s, self.GOTO.replace('    return;', '    goto done;\n    return;'), table=False)
        with self.assertRaisesRegex(P.StepFailure, 'new debt in changed C .*src/town/f.c goto 0 -> 2'):
            s.preflight().step_debt_scan()

    def test_move_with_an_unrelated_edit_fails(self):
        s = self.scratch()
        self.move(s, '/* a comment */\n' + self.GOTO, table=False)
        with self.assertRaisesRegex(P.StepFailure, 'new debt in changed C .*src/town/f.c goto 0 -> 1'):
            s.preflight().step_debt_scan()

    def test_delete_and_a_similar_add_fail(self):
        # git would call this a rename (60% similar); it is not an exact move
        s = self.scratch()
        git(s.root, 'rm', '-q', 'src/town/func_80001000.c')
        s.commit({'src/town/g.c': self.GOTO.replace('void f(void)', 'void g(int x)').replace('    return;', '    x++;')})
        self.assertEqual(s.preflight().renamed(), {})
        with self.assertRaisesRegex(P.StepFailure, 'new debt in changed C .*src/town/g.c goto 0 -> 1'):
            s.preflight().step_debt_scan()

    def test_debt_allowances_follow_an_exact_move_only(self):
        row = lambda n: [10, {'<global>': [10, n]}]
        blob = json.dumps({'by_class': {'local_externs': 4}, 'by_file': {'src/town': {'func_80001000.c': row(3),
                           'kept.c': row(1)}}, 'classes': ['local_externs'], 'bad_label_sites': [], 'schema_version': 3})
        record = json.loads(P.rekey_debt_allowances(blob, {'src/town/scene/f.c': 'src/town/func_80001000.c'}))
        self.assertEqual(record['by_file'], {'src/town': {'kept.c': row(1)}, 'src/town/scene': {'f.c': row(3)}})
        self.assertEqual({k: v for k, v in record.items() if k != 'by_file'},
                         {k: v for k, v in json.loads(blob).items() if k != 'by_file'})
        self.assertEqual(P.rekey_debt_allowances(blob, {}), blob)

    def test_debt_allowances_refuse_an_occupied_destination(self):
        row = lambda n: [10, {'<global>': [10, n]}]
        blob = json.dumps({'by_class': {'local_externs': 4}, 'by_file': {'src/town': {'func_80001000.c': row(3),
                           'kept.c': row(1)}}, 'classes': ['local_externs'], 'bad_label_sites': [], 'schema_version': 3})
        with self.assertRaisesRegex(P.StepFailure, 'destination src/town/kept.c already has a debt row'):
            P.rekey_debt_allowances(blob, {'src/town/kept.c': 'src/town/func_80001000.c'})


if __name__ == '__main__':
    unittest.main()
