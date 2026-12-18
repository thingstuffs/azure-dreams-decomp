import json
from pathlib import Path
import subprocess
import tempfile
import unittest

from tools.lint import evidence_values


class EvidenceValueTests(unittest.TestCase):
    def test_value_shapes_are_found(self):
        # every value below is invented for the test
        bad = [
            'table bytes 71 72 73 74 75 76 are a frame list',
            'frame list 0x01 0x02 0x03 0x04',
            'three (dx,dy) pairs (7,8),(-7,8),(-7,0)',
            'defines it {9001,9002,9003}',
            'table bytes (IMG 0x1234) hold glyph 0x55',
            'the box is -21, -22, -23, 24',
            'table bytes 0x0777 are the argument',
            'the label reads "some invented words"',
            'table is held as 11/22/33/44 for the rows',
            'table bytes are x 0x11 y 0x22 w 0x33 h 0x44',
            'all eight bytes are 5a so one frame',
            'table bytes are three list pointers (0x80011111, 0x80022222, 0x80033333)',
            'eight word pointers 0x80011111 0x80022222 listed',
            'table bytes hold 0x1234 then',
        ]
        for text in bad:
            with self.subTest(text=text):
                self.assertTrue(evidence_values.findings(text))

    def test_words_offsets_sizes_and_symbol_addresses_pass(self):
        good = [
            'src/x/y.c: indexed by choice_index; 13 eight-byte entries; table at +0x3716 (values not quoted)',
            'table bytes (IMG 0x1234) are a direction table (values checked against the disc, not quoted)',
            'pointer table 0x800DCF0C..0x800DCF20 read by update_status_labels; s16 elements, 8 of them',
            'table bytes are three list pointers into the same bank (addresses not quoted)',
            'zero means nothing awarded yet; counter at +0x34 selects the word',
            'called from func_80174B20 and D_800DD148 at 0x80170874',
        ]
        for text in good:
            with self.subTest(text=text):
                self.assertEqual(evidence_values.findings(text), [])

    def test_only_added_rows_are_checked_and_text_is_not_echoed(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)

            def run(*args):
                subprocess.run(['git', '-C', temp, '-c', 'user.name=t', '-c', 'user.email=t@invalid', *args],
                               check=True, capture_output=True)
            (root / 'config').mkdir()
            (root / 'ledger').mkdir()
            old_tsv = '0x80000000\tfunc_80000000\told_row\tlist 1,2,3,4 kept from the base\n'
            (root / 'config/names.tsv').write_text(old_tsv)
            (root / 'ledger/names.jsonl').write_text('')
            run('init', '-q')
            run('add', '-A')
            run('commit', '-q', '-m', 'base')
            (root / 'config/names.tsv').write_text(
                old_tsv + '0x80000004\tfunc_80000004\tnew_row\ttable bytes 71 72 73 74 75 are a list\n'
                '0x80000008\tfunc_80000008\tclean_row\ttable bytes are a direction table (values not quoted)\n')
            (root / 'ledger/names.jsonl').write_text(
                json.dumps({'addr': '0x8', 'evidence': 'pairs (7,8),(-7,8)'}) + '\n'
                + json.dumps({'addr': '0xC', 'evidence': 'a table of eight s16 pairs'}) + '\n')
            problems = evidence_values.check(root, 'HEAD')
            self.assertEqual([p.split(':')[:2] for p in problems],
                             [['config/names.tsv', '2'], ['ledger/names.jsonl', '1']])
            self.assertNotIn('71 72', '\n'.join(problems))

    def test_a_row_that_only_moves_a_line_cite_is_not_new(self):
        # every value below is invented for the test
        self.assertEqual(evidence_values.without_line_cites('src/a/b.c:7-19: reads; caller at include/c.h:13'),
                         'src/a/b.c: reads; caller at include/c.h')
        self.assertEqual(evidence_values.without_line_cites('ratio 3:4 at +0x10'), 'ratio 3:4 at +0x10')
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)

            def run(*args):
                subprocess.run(['git', '-C', temp, '-c', 'user.name=t', '-c', 'user.email=t@invalid', *args],
                               check=True, capture_output=True)
            (root / 'config').mkdir()
            (root / 'ledger').mkdir()
            tsv = ('0x80000000\tfunc_80000000\tmoved_cite\tsrc/x/y.c:7-19: list 1,2,3,4; caller at src/x/z.c:15\n'
                   '0x80000004\tfunc_80000004\treworded\tsrc/x/y.c:30: list 5,6,7,8\n')
            jsonl = json.dumps({'addr': '0x8', 'evidence': 'pairs (7,8),(-7,8) at src/x/y.c:40'}) + '\n'
            (root / 'config/names.tsv').write_text(tsv)
            (root / 'ledger/names.jsonl').write_text(jsonl)
            run('init', '-q')
            run('add', '-A')
            run('commit', '-q', '-m', 'base')
            (root / 'config/names.tsv').write_text(
                tsv.replace('z.c:15', 'z.c:13').replace('y.c:7-19', 'y.c:8-20')
                .replace('y.c:30: list 5,6,7,8', 'y.c:31: list 5,6,7,9'))
            (root / 'ledger/names.jsonl').write_text(jsonl.replace('y.c:40', 'y.c:44'))
            problems = evidence_values.check(root, 'HEAD')
            # the line-cite-only rows count as the base rows; the row whose text changed is checked
            self.assertEqual([p.split(':')[:2] for p in problems], [['config/names.tsv', '2']])

    def test_rows_that_only_follow_an_exact_move_are_not_new(self):
        # every value below is invented for the test
        back = {'src/town/scene/a.c': 'src/town/func_80001000.c'}
        self.assertEqual(evidence_values.moved_back('src/town/scene/a.c:9: x; src/town/scene/ab.c', back),
                         'src/town/func_80001000.c:9: x; src/town/scene/ab.c')
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)

            def run(*args):
                subprocess.run(['git', '-C', temp, '-c', 'user.name=t', '-c', 'user.email=t@invalid', *args],
                               check=True, capture_output=True)

            def write(rel, text):
                (root / rel).parent.mkdir(parents=True, exist_ok=True)
                (root / rel).write_text(text)
            for name, text in (('func_80001000', 'int a;\n'), ('func_80001004', 'int b;\n'), ('other', 'int c;\n'),
                               ('func_80001008', 'int d;\n'), ('func_8000100C', 'int e;\n')):
                write('src/town/%s.c' % name, text)
            rows = [('moved', 'src/town/func_80001000.c:9: list 1,2,3,4'),
                    ('to_another_file', 'src/town/func_80001004.c: list 5,6,7,8'),
                    ('renamed_and_edited', 'src/town/func_80001008.c: list 9,10,11,12'),
                    ('one_moved_one_swapped', 'src/town/func_80001000.c and src/town/func_8000100C.c: list 13,14,15,16'),
                    ('text_changed', 'src/town/func_80001000.c: list 17,18,19,20')]
            tsv = lambda rs: ''.join('0x8000000%d\tfunc_8000000%d\t%s\t%s\n' % (i, i, n, e) for i, (n, e) in enumerate(rs))
            write('config/names.tsv', tsv(rows))
            write('ledger/names.jsonl', json.dumps({'addr': '0x8', 'evidence': 'list 1,2,3,4 in src/town/func_80001000.c'}) + '\n')
            run('init', '-q')
            run('add', '-A')
            run('commit', '-q', '-m', 'base')
            base = subprocess.run(['git', '-C', temp, 'rev-parse', 'HEAD'], capture_output=True, text=True).stdout.strip()
            (root / 'src/town/scene').mkdir()
            run('mv', 'src/town/func_80001000.c', 'src/town/scene/a.c')          # exact move
            run('mv', 'src/town/func_80001008.c', 'src/town/scene/d.c')          # moved, then edited
            write('src/town/scene/d.c', 'int d2;\n')
            write('ledger/file_moves.tsv', 'old_path\tnew_path\nsrc/town/func_80001000.c\tsrc/town/scene/a.c\n'
                  'src/town/func_80001008.c\tsrc/town/scene/d.c\n')
            write('config/names.tsv', tsv([
                ('moved', 'src/town/scene/a.c:9: list 1,2,3,4'),
                ('to_another_file', 'src/town/other.c: list 5,6,7,8'),
                ('renamed_and_edited', 'src/town/scene/d.c: list 9,10,11,12'),
                ('one_moved_one_swapped', 'src/town/scene/a.c and src/town/other.c: list 13,14,15,16'),
                ('text_changed', 'src/town/scene/a.c: list 17,18,19,21')]))
            write('ledger/names.jsonl', json.dumps({'addr': '0x8', 'evidence': 'list 1,2,3,4 in src/town/scene/a.c'}) + '\n')
            run('add', '-A')
            run('commit', '-q', '-m', 'head')
            problems = evidence_values.check(root, base)
            self.assertEqual([p.split(':')[:2] for p in problems],
                             [['config/names.tsv', str(n)] for n in (2, 3, 4, 5)])
            # without the move table the same move is not exempt
            run('rm', '-q', 'ledger/file_moves.tsv')
            run('commit', '-q', '-m', 'no table')
            self.assertEqual(len(evidence_values.check(root, base)), 6)


if __name__ == '__main__':
    unittest.main()
