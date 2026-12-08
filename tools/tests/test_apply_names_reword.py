"""apply_names.py --reword-evidence: the one path that corrects a names.tsv row's evidence text.

    python3 -m unittest tools/tests/test_apply_names_reword.py
"""
import contextlib
import io
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import apply_names as N  # noqa: E402
from lint import evidence_values  # noqa: E402

HEADER = '# Columns (TAB-separated): addr  old_name  new_name  evidence  [scope]\n'
ROWS = [
    '0x8003E188\tfunc_8003E188\tset_packed_flag\tsrc/engine/a.c: sets a packed flag in a byte table\n',
    '0x8004E21C\tfunc_8004E21C\tdecode_item_code\tsrc/engine/b.c: decodes an item code\n',
    '0x8004E21C\tfunc_8004E21C\tdecode_glyph_rectangle\tsrc/engine/c.c: copies the glyph rectangle\n',
    '0x800160F8\tfunc_800160F8\tapply_first_choice\tsrc/town/a.c: applies the first choice\ttown:0x51E0F8\n',
    '0x800160F8\tfunc_800160F8\tapply_first_choice\tsrc/town/b.c: applies the first choice\ttown:0x52A0F8\n',
    '0x8002512C\tfunc_8002512C\tchoose_random_sign\tcopy_of=0x80024B3C; src/dungeon/w.c: the effect bank copy\n',
    '0x80024B3C\tfunc_80024B3C\tchoose_random_sign\tsrc/dungeon/d.c: returns either sign of its input\n',
    '0x80024B3C\tfunc_80024B3C\tdraw_points\tsrc/dungeon/e.c: another image draws points here\n',
]


class RewordEvidenceTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        (self.root / 'config').mkdir()
        self.table = self.root / 'config/names.tsv'
        self.before = HEADER + ''.join(ROWS)
        self.table.write_text(self.before)

    def reword(self, symbol, text, scope=None, dry_run=False):
        lines = []
        with patch.object(N, 'NAMES', self.table):
            code = N.reword_evidence(symbol, text, scope, dry_run, out=lines.append)
        return code, '\n'.join(lines)

    def changed_lines(self):
        old, new = self.before.splitlines(), self.table.read_text().splitlines()
        self.assertEqual(len(old), len(new))
        return [(a, b) for a, b in zip(old, new) if a != b]

    def test_only_the_evidence_changes_and_both_texts_are_printed(self):
        code, out = self.reword('set_packed_flag', 'src/engine/a.c: sets a packed\n  two-bit state in the flag table\n')
        self.assertEqual(code, 0, out)
        self.assertIn('old evidence: src/engine/a.c: sets a packed flag in a byte table', out)
        self.assertIn('new evidence: src/engine/a.c: sets a packed two-bit state in the flag table', out)
        [(old, new)] = self.changed_lines()
        self.assertEqual(old.split('\t')[:3], new.split('\t')[:3])
        self.assertEqual(new.split('\t')[3], 'src/engine/a.c: sets a packed two-bit state in the flag table')
        # the old symbol names the same row
        code, out = self.reword('func_8003E188', 'src/engine/a.c: sets a two-bit state')
        self.assertEqual(code, 0, out)
        self.assertEqual(len(self.changed_lines()), 1)

    def test_a_reused_address_is_matched_by_the_new_name_not_the_old_symbol(self):
        code, out = self.reword('func_8004E21C', 'src/engine/b.c: decodes a glyph code')
        self.assertEqual(code, 2)
        self.assertIn('2 rows match', out)
        self.assertEqual(self.table.read_text(), self.before)
        code, out = self.reword('decode_glyph_rectangle', 'src/engine/c.c: copies four rectangle bytes of a glyph')
        self.assertEqual(code, 0, out)
        [(old, new)] = self.changed_lines()
        self.assertEqual(new.split('\t')[2], 'decode_glyph_rectangle')

    def test_a_row_whose_old_symbol_and_name_both_repeat_is_named_by_both(self):
        for symbol in ('func_80024B3C', 'choose_random_sign'):
            code, out = self.reword(symbol, 'src/dungeon/d.c: returns its input or its negation')
            self.assertEqual(code, 2)
            self.assertIn('2 rows match', out)
            self.assertIn('name the row by OLD:NEW or --scope', out)
        code, out = self.reword('func_80024B3C:choose_random_sign', 'src/dungeon/d.c: returns its input or its negation')
        self.assertEqual(code, 0, out)
        [(old, new)] = self.changed_lines()
        self.assertEqual(new.split('\t')[:3], ['0x80024B3C', 'func_80024B3C', 'choose_random_sign'])
        self.assertEqual(self.reword('func_80024B3C:draw_glyphs', 'src/dungeon/e.c: x')[0], 2)

    def test_the_scope_column_selects_the_row_and_is_kept(self):
        code, out = self.reword('apply_first_choice', 'src/town/b.c: applies the selected choice')
        self.assertEqual(code, 2)
        self.assertIn("scope 'town:0x52A0F8'", out)
        code, out = self.reword('apply_first_choice', 'src/town/b.c: applies the selected choice', scope='town:0x52a0f8')
        self.assertEqual(code, 0, out)
        [(old, new)] = self.changed_lines()
        self.assertEqual(new.split('\t'), ['0x800160F8', 'func_800160F8', 'apply_first_choice',
                                           'src/town/b.c: applies the selected choice', 'town:0x52A0F8'])
        code, out = self.reword('apply_first_choice', 'src/town/b.c: x', scope='town:0x5000')
        self.assertEqual((code, '0 rows match with that scope' in out), (2, True))

    def test_the_copy_marker_is_kept_and_no_other_marker_is_accepted(self):
        code, out = self.reword('func_8002512C', 'src/dungeon/w.c: the mesh bank copy of the sign chooser')
        self.assertEqual(code, 0, out)
        [(_, new)] = self.changed_lines()
        self.assertEqual(new.split('\t')[3], 'copy_of=0x80024B3C; src/dungeon/w.c: the mesh bank copy of the sign chooser')
        # the caller may repeat the row's own marker; it is not doubled
        code, out = self.reword('func_8002512C', 'copy_of=0x80024B3C; src/dungeon/w.c: the copy')
        self.assertEqual(code, 0, out)
        self.assertEqual(self.changed_lines()[0][1].split('\t')[3], 'copy_of=0x80024B3C; src/dungeon/w.c: the copy')
        written = self.table.read_text()
        for symbol, text in (('func_8002512C', 'copy_of=0x80099999; src/dungeon/w.c: another canonical row'),
                             ('func_80024B3C:choose_random_sign', 'copy_of=0x8002512C; src/dungeon/d.c: made a copy')):
            code, out = self.reword(symbol, text)
            self.assertEqual(code, 2, out)
            self.assertIn('copy_of marker the row does not have', out)
        self.assertEqual(self.table.read_text(), written)

    def test_text_the_evidence_lint_or_the_table_refuses_is_not_written(self):
        for text, why in (('src/engine/a.c: the table holds 3, 7, 9 and 12', 'quotes values (number run'),
                          ('src/engine/a.c: retail bytes are 0x1F', 'quotes values'),
                          ('src/engine/a.c: sets flag # see notes', 'comment mark'),
                          ('  \n ', 'empty')):
            code, out = self.reword('set_packed_flag', text)
            self.assertEqual(code, 2, text)
            self.assertIn(why, out)
            self.assertNotIn('new evidence:', out)
        code, out = self.reword('no_such_name', 'src/engine/a.c: anything')
        self.assertEqual((code, '0 rows match' in out), (2, True))
        self.assertEqual(self.table.read_text(), self.before)

    def test_dry_run_and_unchanged_text_write_nothing(self):
        code, out = self.reword('set_packed_flag', 'src/engine/a.c: sets a two-bit state', dry_run=True)
        self.assertEqual(code, 0)
        self.assertIn('dry run: nothing written', out)
        code, out = self.reword('set_packed_flag', 'src/engine/a.c: sets a packed flag in a byte table')
        self.assertEqual(code, 0)
        self.assertIn('unchanged: nothing written', out)
        self.assertEqual(self.table.read_text(), self.before)

    def test_the_reworded_row_passes_the_evidence_gate(self):
        env = dict(os.environ, GIT_AUTHOR_NAME='t', GIT_AUTHOR_EMAIL='t@invalid',
                   GIT_COMMITTER_NAME='t', GIT_COMMITTER_EMAIL='t@invalid')
        git = lambda *a: subprocess.run(['git', *a], cwd=self.root, env=env, check=True, capture_output=True, text=True)
        git('init', '-q')
        git('add', '-A')
        git('commit', '-qm', 'base')
        self.assertEqual(self.reword('decode_item_code', 'src/engine/b.c: decodes an equipment code into a record')[0], 0)
        self.assertEqual(evidence_values.check(self.root, 'HEAD'), [])
        self.assertEqual(len(list(evidence_values.added_evidence(self.root, 'HEAD'))), 1)

    def test_the_command_line(self):
        evidence = self.root / 'evidence.txt'
        evidence.write_text('src/engine/a.c: sets a two-bit state\n')
        out = io.StringIO()
        with patch.object(N, 'NAMES', self.table), contextlib.redirect_stdout(out):
            with patch.object(sys, 'argv', ['apply_names.py', '--reword-evidence', 'set_packed_flag',
                                            '--evidence-file', str(evidence)]):
                with self.assertRaises(SystemExit) as done:
                    N.main()
            self.assertEqual(done.exception.code, 0)
        self.assertIn('new evidence: src/engine/a.c: sets a two-bit state', out.getvalue())
        for argv in (['--reword-evidence', 'set_packed_flag'], ['--evidence-file', str(evidence)],
                     ['--reword-evidence', 'set_packed_flag', '--evidence-file', str(evidence), 'proposal.tsv'],
                     ['--scope', 'town:0x1']):
            with patch.object(sys, 'argv', ['apply_names.py', *argv]), contextlib.redirect_stderr(io.StringIO()):
                with self.assertRaises(SystemExit) as done:
                    N.main()
                self.assertEqual(done.exception.code, 2)


if __name__ == '__main__':
    unittest.main()
