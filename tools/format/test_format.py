"""python3 -m unittest test_format.py (needs clang-format of the pinned version in PATH or CLANG_FORMAT)"""
import os, shutil, subprocess, sys, tempfile, unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import format as F  # noqa: E402

PROGRAM = os.environ.get('CLANG_FORMAT') or shutil.which('clang-format')


class Tokens(unittest.TestCase):
    def test_what_c_sees_is_seen(self):
        for a, b in (('a - -b', 'a --b'), ('#define F(x) x\n', '#define F (x) x\n'), ('"a b"', '"a  b"'), ('/* a */', '/* b */'), ('a+++b', 'a+ ++b'), ('#if A\nB\n', '#if A B\n'), ('0x1F', '0x1f'),
                     ('"a\\\nb"', '"a b"'), ('#define X a\\\nb\n', '#define X a b\n'), ('+\\\n+', '+ +'), ('/* a\\\nb */', '/* a b */'), ('#define X a\\\r\nb\n', '#define X a b\n'),
                     ('#include <a b.h>\n', '#include <a  b.h>\n'), ('a<:1:>', 'a< :1:>'), ('a<:1:>', 'a<:1: >'), ('<%', '< %'), ('%:define X\n', '% :define X\n'),
                     ('L"x"', 'L "x"'), ("L'x'", "L 'x'"), ('u8"x"', 'u8 "x"')):
            self.assertNotEqual(F.tokens(a), F.tokens(b), (a, b))

    def test_layout_is_not(self):
        for a, b in (('a+b', 'a\n  + b'), ('/* a\n * b */', '/* a\n   * b */'), ('#define F(x) \\\n  x\n', '#define F(x)    \\\n x\n'),
                     ('a\\\nb', 'ab'), ('#include   <a.h>\n', '#include <a.h>\n'), ('if (a<b>c)', 'if (a < b > c)')):
            self.assertEqual(F.tokens(a), F.tokens(b), (a, b))


class Operators(unittest.TestCase):
    def test_to_the_line_before(self):
        self.assertEqual(F.operators_last('    if (a\n        && b) {'), '    if (a &&\n        b) {')

    def test_a_pointer_is_no_product(self):
        for t in ('    if (a)\n    * p = 1;', '    x = a /* why */\n        + b;', '    else\n    -- a;'):
            self.assertEqual(F.operators_last(t), t)


class Version(unittest.TestCase):
    def test_only_the_pinned_one(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            (root/'src').mkdir(), (root/'include').mkdir()
            for said, code in ((F.VERSION, 0), (F.VERSION + '0', 2), (F.VERSION + '-rc1', 2), ('1' + F.VERSION, 2), ('', 2)):
                (root/'cf').write_text('#!/bin/sh\necho "clang-format version %s"\n' % said)
                (root/'cf').chmod(0o755)
                r = subprocess.run([sys.executable, '-B', str(HERE/'format.py'), '--root', d, '--program', str(root/'cf')], capture_output=True, text=True)
                self.assertEqual(r.returncode, code, said + r.stdout + r.stderr)
            (root/'cf').write_text('#!/bin/sh\necho "clang-format version %s"\nexit 1\n' % F.VERSION)          # it tells the version and fails
            for program in (root/'cf', root/'none'):
                r = subprocess.run([sys.executable, '-B', str(HERE/'format.py'), '--root', d, '--program', str(program)], capture_output=True, text=True)
                self.assertEqual((r.returncode, r.stderr[:18]), (2, 'needs clang-format'), r.stderr)


class Readers(unittest.TestCase):
    def test_every_spelling_of_a_macro_that_makes_a_string(self):
        for text in ('#define NAME(x) #x\n', '%:define NAME(x) %:x\n', '# define NAME(x) %:x\n', '#def\\\nine NA\\\nME(x) \\\n  #x\n'):
            self.assertEqual(F.line_readers([text]), {'__LINE__', 'NAME'}, text)
        for text in ('#define NAME(x) x##1\n', '%:define NAME(x) x %:%: 1\n', '#define NAME "#x"\n'):
            self.assertEqual(F.line_readers([text]), {'__LINE__'}, text)

    def test_a_name_over_two_lines_is_used(self):
        self.assertEqual(F.reads_layout('s = NA\\\nME(a);\n', {'NAME'}), 'NAME')
        self.assertIsNone(F.reads_layout('%:define NAME(x) %:x\n/* NAME */ s = "NAME";\n', {'NAME'}))


@unittest.skipUnless(PROGRAM, 'no clang-format')
class Files(unittest.TestCase):
    def run_on(self, text, refused=None):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            (root/'src').mkdir(), (root/'include').mkdir()
            (root/'src/a.c').write_text(text)
            call = [sys.executable, str(HERE/'format.py'), '--root', d, '--program', PROGRAM]
            r = subprocess.run(call, capture_output=True, text=True)
            if refused:
                self.assertEqual((r.returncode, (root/'src/a.c').read_text()), (1, text), r.stdout)
                self.assertIn(refused, r.stdout)
                return None
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            self.assertEqual(subprocess.run([*call, '--check'], capture_output=True).returncode, 0, 'does not settle')
            return (root/'src/a.c').read_text()

    def test_arguments_under_the_bracket(self):
        self.assertEqual(self.run_on('void f(void) {\n    call_it(a, b,\n        c, d);\n}\n'), 'void f(void) {\n    call_it(a, b,\n            c, d);\n}\n')

    def test_rows_of_a_table_stay(self):
        t = 'u8 table[] = {\n    1, 2, 3, 4,\n    5, 6, 7, 8,\n};\nenum Side { LEFT, RIGHT };\n'
        self.assertEqual(self.run_on(t), t)

    def test_a_wide_line_is_broken_and_a_condition_keeps_its_lines(self):
        out = self.run_on('void f(void) {\n    if (a\n        && b) {\n        x = %s;\n    }\n}\n' % ' + '.join(['a_long_name_of_a_value'] * 8))
        self.assertIn('    if (a &&\n        b) {\n', out)
        self.assertLessEqual(max(map(len, out.split('\n'))), F.WIDTH)

    def test_a_comment_of_a_macro_does_not_join_the_line_before(self):
        rows = ['#define CHOOSE(a, b, x, y) {', '    x = first_long_name(a + b) +', '        second_long_name(a - b);', '    /* Choose the greater. */', '    if (y < x) {', '        y = -a;', '    }']
        text = ''.join('%-60s\\\n' % row for row in rows) + '}\n'
        self.run_on(text, 'a comment of a macro would join another line')
        self.run_on(text.replace('%-60s\\\n' % rows[3], ''))                    # without the comment it is laid out

    def test_what_reads_the_layout_is_refused(self):
        name = '#define NAME(x) #x\n#define TWICE(x) NAME(x x)\n'
        for use in ('    s = NAME(a +  b);', '    s = TWICE(a  -  b);', '    n =  __LINE__;'):
            self.run_on(name + 'void f(void)\n{\n%s\n}\n' % use, 'can depend on the layout')
        self.run_on(name + 'void f(void)\n{\n    /* NAME */ n = "__LINE__";\n}\n')   # defined, not used


if __name__ == '__main__':
    unittest.main()
