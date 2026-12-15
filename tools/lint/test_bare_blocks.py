"""bare_blocks: which brace blocks are bare, how they are classed and shaped, and the base/head monitor.

    python3 -m unittest tools/lint/test_bare_blocks.py
"""
from pathlib import Path
import contextlib
import io
import os
import subprocess
import sys
import tempfile
import unittest

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import bare_blocks as B  # noqa: E402


def rows_of(text, headers=()):
    rows, _ = B.scan_text('src/a.c', text, B.MacroIndex(list(headers)))
    return rows


class NotBare(unittest.TestCase):
    def test_control_bodies_initializers_and_tags_are_not_rows(self):
        text = r'''
struct S { int a; };
static int table[2] = { 1, 2 };
void f(int n, struct S *s)
{
    int local[2][2] = { { 1, 2 }, { 3, 4 } };
    struct S copy = { 0 };
    struct T { int b; } t;
    char *text = "{ not a block }";
    /* { nor this } */
    if (n) { n--; } else { n++; }
    for (;;) { break; }
    while (n) { n--; }
    do { n++; } while (n < 3);
    switch (n) { case 0: n = 1; break; }
}
'''
        self.assertEqual(rows_of(text), [])

    def test_knr_body_is_a_function(self):
        text = 'int f(a)\nint a;\n{\n    {\n        int t = a;\n        g(t);\n    }\n    return a;\n}\n'
        rows = rows_of(text)
        self.assertEqual([(r['function'], r['class'], r['line']) for r in rows], [('f', 'scoped_temp', 4)])


class Classes(unittest.TestCase):
    def test_member_address_temporary(self):
        text = '''
void f(Sprite *s, void *table)
{
    g();
    {
        void **slot = &s->frameTable;

        *slot = table;
    }
}
'''
        (row,) = rows_of(text)
        self.assertEqual(row['class'], 'scoped_temp')
        self.assertEqual(row['position'], 'mid')
        self.assertEqual(row['shape'], '{ T **t0 = &E ; *t0 = E }')
        self.assertEqual(row['decls'], 'slot')
        self.assertEqual(row['justified'], 'no')

    def test_return_is_not_a_declaration(self):
        (row,) = rows_of('int f(void)\n{\n    {\n        s32 r = 0;\n        return r;\n    }\n}\n')
        self.assertEqual(row['class'], 'scoped_temp')
        self.assertEqual(row['shape'], '{ T t0 = E ; E t0 }')
        self.assertEqual(row['position'], 'head')

    def test_case_blocks_including_default_and_stacked_labels(self):
        text = '''
void f(int n)
{
    switch (n) {
    case 1: {
        int t = n;
        g(t);
        break;
    }
    case 2:
    case 3: {
        g(n);
        break;
    }
    default: {
        int u = 0;
        g(u);
    }
    }
}
'''
        rows = rows_of(text)
        self.assertEqual([r['class'] for r in rows], ['case_block'] * 3)

    def test_block_opening_a_longer_case_arm_is_classed_by_content(self):
        text = 'void f(S *s, int n)\n{\n    switch (n) {\n    case 1: {\n        int *q = &s->x;\n        *q = 1;\n    }\n        g(n);\n        break;\n    case 2:\n        {\n            g(n);\n        }\n        break;\n    }\n}\n'
        rows = rows_of(text)
        self.assertEqual([(r['class'], r['position']) for r in rows], [('scoped_temp', 'head'), ('case_block', 'head')])
        self.assertIn('case arm that continues', rows[0]['note'])

    def test_member_address_temporaries_at_any_scope(self):
        text = '''
void f(S *s, int n)
{
    u16 *flags;
    int *v = &s->x;

    *v = 1;
    if (n) {
        flags = &s->head.flags;
        *flags |= 0x8000;
    }
    switch (n) {
    case 1:
        if (n) {
            g(n);
        } else {
            short *field = &s->h;

            *field = 1;
        }
        break;
    }
    {
        int *w = &s->y;
        *w = n + *w;
    }
    {
        int *p = &s->z;
        g(p);
    }
}
'''
        _, member_temps = B.scan_text('src/a.c', text, B.MacroIndex([]))
        self.assertEqual(B.temp_counts(member_temps), (1, 3))

    def test_block_after_a_case_statement_is_bare(self):
        text = 'void f(int n)\n{\n    switch (n) {\n    case 1:\n        n++;\n        {\n            int t = n;\n            g(t);\n        }\n    }\n}\n'
        (row,) = rows_of(text)
        self.assertEqual((row['class'], row['position']), ('scoped_temp', 'mid'))

    def test_other_blocks(self):
        text = '''
void f(int n)
{
    n++;
    {
        n = 2;
        g(n);
    }
    out: {
        g(n);
    }
    h(({ int e; e; }));
    {
        int unused;
        g(n);
    }
}
'''
        rows = rows_of(text)
        self.assertEqual([(r['class'], r['position']) for r in rows],
                         [('other', 'mid'), ('other', 'head'), ('other', 'expr'), ('other', 'mid')])
        self.assertEqual(rows[0]['shape'], '{ E = E ; E }')
        self.assertIn('plain label', rows[1]['note'])
        self.assertIn('statement expression', rows[2]['note'])

    def test_nested_bare_blocks_are_two_rows(self):
        text = 'void f(int *p)\n{\n    {\n        int a = 1;\n        {\n            int *q = p;\n            *q = a;\n        }\n    }\n}\n'
        rows = rows_of(text)
        self.assertEqual([r['line'] for r in rows], [3, 5])


class Macros(unittest.TestCase):
    HEADER = r'''
#define SET_SLOT(obj, value) { \
    void **slot_ = &(obj)->frameTable; \
    *slot_ = (value); \
}
#define BUMP(x) do { int t_ = (x); g(t_); } while (0)
#define NOT_A_BLOCK(x) ((x) + 1)
'''

    def test_written_out_macro_body_is_macro_expansion(self):
        text = '''
void f(Sprite *s, void *table, int n)
{
    g(n);
    {
        void **slot_ = &s->frameTable;
        *slot_ = table;
    }
    {
        int t_ = n + 1;
        g(t_);
    }
    {
        void **slot_ = &s->other;
        *slot_ = table;
    }
}
'''
        rows = rows_of(text, [self.HEADER])
        self.assertEqual([(r['class'], r['macro']) for r in rows],
                         [('macro_expansion', 'SET_SLOT'), ('macro_expansion', 'BUMP'), ('scoped_temp', '')])

    def test_macro_use_is_not_a_row(self):
        self.assertEqual(rows_of('void f(Sprite *s)\n{\n    g();\n    SET_SLOT(s, 0);\n}\n', [self.HEADER]), [])

    def test_file_local_macro(self):
        text = '#define LOCAL(a) { int z = (a); g(z); }\nvoid f(int n)\n{\n    g(n);\n    {\n        int z = n;\n        g(z);\n    }\n}\n'
        (row,) = rows_of(text)
        self.assertEqual((row['class'], row['macro']), ('macro_expansion', 'LOCAL'))


class Justification(unittest.TestCase):
    def test_bytes_marker_before_or_inside(self):
        text = '''
void f(int *p)
{
    g();
    /* SCOPE: the store must not be scheduled past the read below */
    {
        int *q = p;
        *q = 1;
    }
    {
        /* SCOPE: same reason */
        int *r = p;
        *r = 2;
    }
    /* an ordinary comment */
    {
        int *s = p;
        *s = 3;
    }
}
'''
        rows = rows_of(text)
        self.assertEqual([r['justified'] for r in rows], ['yes', 'yes', 'no'])
        bytes_marked = text.replace('SCOPE:', 'BYTES:')
        self.assertEqual([r['justified'] for r in rows_of(bytes_marked)], ['no', 'no', 'no'])
        self.assertIn('SCOPE: the store', rows[0]['note'])


class Census(unittest.TestCase):
    def test_same_shape_count_and_member_temps(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            (root / 'src').mkdir()
            (root / 'include').mkdir()
            block = '    g();\n    {\n        int *q = &s->x;\n        *q = 1;\n    }\n'
            (root / 'src/a.c').write_text('void a(S *s)\n{\n' + block + '}\n')
            (root / 'src/b.c').write_text('void b(S *s)\n{\n' + block + '}\n'
                                          'void c(S *s)\n{\n    int *q = &s->x;\n\n    *q = 1;\n}\n')
            rows, member_temps = B.census(root)
        self.assertEqual([r['same_shape_count'] for r in rows], [2, 2])
        self.assertEqual(B.temp_counts(member_temps), (2, 1))


def git(root, *args):
    subprocess.run(['git', '-C', str(root), *args], check=True, capture_output=True,
                   env=dict(os.environ, GIT_AUTHOR_NAME='t', GIT_AUTHOR_EMAIL='t@invalid',
                            GIT_COMMITTER_NAME='t', GIT_COMMITTER_EMAIL='t@invalid'))


def rev(root):
    return subprocess.run(['git', '-C', str(root), 'rev-parse', 'HEAD'], check=True, capture_output=True,
                          text=True).stdout.strip()


class Monitor(unittest.TestCase):
    BASE = 'void f(S *s)\n{\n    g();\n    {\n        int *q = &s->x;\n        *q = 1;\n    }\n}\n'

    def extend(self, statements):
        """BASE with statements added at the end of f."""
        assert self.BASE.endswith('}\n')
        return self.BASE[:-2] + statements + '}\n'

    def run_main(self, *argv):
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            code = B.main(list(argv))
        return code, out.getvalue()

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        (self.root / 'src').mkdir()
        (self.root / 'include').mkdir()
        (self.root / 'include/h.h').write_text('#define SET_X(s, v) { int *q = &(s)->x; *q = (v); }\n')
        (self.root / 'src/a.c').write_text(self.BASE)
        git(self.root, 'init', '-q')
        git(self.root, 'add', '.')
        git(self.root, 'commit', '-qm', 'base')
        self.base = rev(self.root)

    def tearDown(self):
        self.tmp.cleanup()

    def commit(self, text, path='src/a.c'):
        (self.root / path).write_text(text)
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'head')
        return rev(self.root)

    def test_moved_lines_and_renamed_file_are_not_new(self):
        (self.root / 'src/a.c').unlink()
        head = self.commit('/* moved */\n\n' + self.BASE, 'src/b.c')
        code, out = self.run_main('--root', str(self.root), '--base', self.base, '--head', head)
        self.assertEqual(code, 0, out)
        self.assertIn('0 new', out)

    def test_new_scoped_temp_fails_and_marker_or_macro_passes(self):
        added = self.extend('    {\n        int *r = &s->y;\n        *r = 2;\n    }\n')
        head = self.commit(added)
        code, out = self.run_main('--root', str(self.root), '--base', self.base, '--head', head)
        self.assertEqual(code, 1, out)
        self.assertIn('NEW src/a.c:', out)
        marked = added.replace('    {\n        int *r', '    /* SCOPE: keeps the store before the read */\n    {\n        int *r')
        head = self.commit(marked)
        code, out = self.run_main('--root', str(self.root), '--base', self.base, '--head', head)
        self.assertEqual(code, 0, out)
        macro = self.extend('    SET_X(s, 2);\n')
        head = self.commit(macro)
        code, out = self.run_main('--root', str(self.root), '--base', self.base, '--head', head)
        self.assertEqual(code, 0, out)

    def test_written_out_macro_body_and_case_block_are_not_gated(self):
        text = self.extend(('    {\n        int *q = &s->x;\n        *q = 3;\n    }\n'
                                                            '    switch (s->x) {\n    case 1: {\n        int t = 1;\n'
                            '        g(t);\n    }\n    }\n'))
        head = self.commit(text)
        code, out = self.run_main('--root', str(self.root), '--base', self.base, '--head', head, '--list-new')
        self.assertEqual(code, 0, out)
        self.assertIn('new-ok', out)
        self.assertIn('macro_expansion', out)
        self.assertIn('case_block', out)

    def test_edit_inside_an_existing_block_is_not_new(self):
        head = self.commit(self.BASE.replace('        *q = 1;\n', '        *q = 1;\n        g();\n        {\n            g();\n        }\n'))
        code, out = self.run_main('--root', str(self.root), '--base', self.base, '--head', head)
        self.assertEqual(code, 1, out)
        self.assertIn('1 new without', out)
        edited = self.BASE.replace('        *q = 1;\n', '        *q = 1;\n        g();\n')
        head = self.commit(edited)
        code, out = self.run_main('--root', str(self.root), '--base', self.base, '--head', head)
        self.assertEqual(code, 0, out)

    def test_braces_dropped_temporary_is_listed_and_fails_on_request(self):
        unbraced = 'void f(S *s)\n{\n    int *q;\n\n    g();\n    q = &s->x;\n    *q = 1;\n}\n'
        head = self.commit(unbraced)
        code, out = self.run_main('--root', str(self.root), '--base', self.base, '--head', head)
        self.assertEqual(code, 0, out)
        self.assertIn('new-temp src/a.c:3 f member-address temporary q', out)
        code, out = self.run_main('--root', str(self.root), '--base', self.base, '--head', head, '--fail-member-temps')
        self.assertEqual(code, 1, out)
        self.assertIn('NEW-TEMP', out)

    def test_working_tree_head(self):
        (self.root / 'src/a.c').write_text(self.BASE.replace('    g();\n', '    g();\n    {\n        g();\n    }\n'))
        code, out = self.run_main('--root', str(self.root), '--base', self.base)
        self.assertEqual(code, 1, out)
        self.assertIn('other', out)


if __name__ == '__main__':
    unittest.main()
