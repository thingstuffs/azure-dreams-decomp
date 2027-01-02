#!/usr/bin/env python3
"""Tests of tools/lint/one_form.py."""
import contextlib
import io
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import one_form as O  # noqa: E402

HEAD = '''typedef void (*Handler)(void);
struct Node { struct Node *next; Handler handler; void (*draw)(s32 n); s32 flags; s32 mixed; };
struct Other { u8 *mixed; s32 timer; };
Node *find(Node *from, s32 count);
'''


class OneForm(unittest.TestCase):
    @staticmethod
    def tree(d, source, name='src/a.c'):
        for n, text in ((name, source), ('include/a.h', HEAD)):
            p = Path(d) / n
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text(text)

    def found(self, source, name='src/a.c'):
        with tempfile.TemporaryDirectory() as d:
            self.tree(d, source, name)
            return [(c, line) for c, f, _, line, _ in O.scan(d) if f == name]

    def body(self, *lines, head='void f(Node *node, s32 n) {'):
        return [(c, line - 1) for c, line in self.found('\n'.join([head, *('    ' + x for x in lines), '}']) + '\n')]

    def test_zero_beside_a_pointer(self):
        self.assertEqual(self.body('node->next = 0;', 'if (node == 0 || node->handler != 0) {', '}', 'node->draw = 0;', 'find(0, 0);', 'Node *last = 0;'),
                         [('null', 1), ('null', 2), ('null', 2), ('null', 4), ('null', 5), ('null', 6)])
        self.assertEqual(self.body('return 0;', head='Node *f(void) {'), [('null', 1)])

    def test_zero_that_is_a_number(self):
        self.assertEqual(self.body('node->flags = 0;', 'n = 0;', 'node->mixed = 0;', 'u8 *cursor = NULL;', '*cursor = 0;', 'cursor[0] = 0;', 'if (*cursor == 0) return;',
                                   '*(s32 *)cursor = 0;', 'n = dx * count; count = 0;', 'find(node, 0);', 'node = NULL;', 'node->next->flags = 0;'), [])
        self.assertEqual(self.body('return 0;', head='s32 f(Node *node) {'), [])
        self.assertEqual(self.body('/* node = 0; */', 'g("node = 0;");'), [])

    def test_shift_counts(self):
        self.assertEqual(self.body('n = n << 0x10;', 'n >>= 0xC;', 'n = n << 16 >> 3;', 'n = 0x10 >> n;'), [('shift', 1), ('shift', 2)])
        self.assertEqual(self.found('#define UP(v) ((v) << 0x10)\n'), [('shift', 1)])

    def test_positions_sizes_and_times(self):
        self.assertEqual(self.body('node->timer = 0x10;', 'rect.x = -0x20;', 'p->z.w.i -= 0x30;', 'if (p->action_timer >= 0x40 && n) {', '}', 'height = 0x20;',
                                   'x = WORLD_UNITS(-0x40);', 'rect.w = 0x40;'), [('quantity', i) for i in (1, 2, 3, 4, 6, 7, 8)])

    def test_calls_that_take_a_position(self):
        self.assertEqual(self.body('SetGeomOffset(0xA0, 120);', 'SetGeomOffset(160, 0x78);', 'r = RECT_WORD(832, 0x100);', 'p = GetTPage(0x2, 0x1, 640, 256);',
                                   'p = GetTPage(2, 1, 0x280, 256);', 'p = GetTPage(2, 1, 640, 0x100);', 'c = GetClut(x, ROW_Y);', 'MoveImage(&r, 96, 0x1FA);'),
                         [('quantity', i) for i in (1, 2, 3, 5, 6, 8)])

    def test_positions_in_a_texture(self):
        self.assertEqual(self.body('p->u0 = 0x40;', 'part.rect.v3 += 0x20;', 'tex_u -= 0x60;', 'p->texture_v_step = 0x10;', 'q->tex3.bytes.u = 0x1F;', 'if (right_u >= 0x80) {', '}'),
                         [('quantity', i) for i in (1, 2, 3, 4, 5, 6)])
        self.assertEqual(self.body('v = 0x40;', 'p->z.v = 0x40;', 'shade_u = 0x40;', 'base_u = 0x40;', 'uv = 0x40;', 'clut_or_right_u = 0x40;', 'p->u0 = n & 0x3F;',
                                   'uv = v << 8 | 0x40;', 'p->u0 = 64;'), [])

    def test_minus_one_in_a_byte(self):
        self.assertEqual(self.body('p->v3 += 0xFF;', 'p->v3 += 0xFE;', 'p->v3 = 0xFF;', 'p->x += 0xFF;'), [('quantity', 2), ('quantity', 3), ('quantity', 4)])

    def test_numbers_that_stay_hex(self):
        self.assertEqual(self.body('node->flags = 0x10;', 'p->x = n & 0x3F;', 'p->x = (n & 0x3F) - 0x20;', 'p->angle_x = 0x400;', 'p->velocity_x.w.i = 0x20;',
                                   'p->x.v = 0x20000;', 'p->rotation.vx = 0x100;', 'p->z.v = 0x800;', 'p->color_x = 0x80;', 'p->x = 16;', 'p->hC = 0x10;', 'p->x = 0x1000;'), [])
        self.assertEqual(self.body('s32 x = g() & 0xFF;', 'x -= 0x80;', 'x = g() & 0xFF;', 'x -= 0x80;'), [('quantity', 2)])      # a declaration is not read
        self.assertEqual(self.found('enum Size { ROW_HEIGHT = 0x10, COLUMN_WIDTH = 0x20 };\n'), [])

    def test_an_enum_of_one(self):
        self.assertEqual(self.found('enum { ROWS = 5 };\nenum Kind {\n    KIND = 1, /* the kind */\n};\nenum Two { ONE, TWO };\n'), [('enum', 1), ('enum', 2)])
        self.assertEqual(self.body('enum { INNER = 1 };'), [])

    def test_parameters_of_callbacks(self):
        four = 'void f(ActorRecord *%s, ObjectPosition *%s, SpriteFrameState *%s, ActorRecord *%s)%s\n'
        self.assertEqual(self.found(four % ('body', 'position', 'unused_sprite', 'actor', ' {\n}')), [])
        self.assertEqual(self.found(four % ('actor', 'position', 'sprite', 'entity', ' {\n}')), [('callback', 1)])
        self.assertEqual(self.found(four % ('body', 'motion', 'sprite', 'actor', ';')), [('callback', 1)])
        self.assertEqual(self.found('void f(struct Shot *shot, struct ObjectPosition *motion,\n       SpriteFrameState *sprite);\n'), [('callback', 1)])
        self.assertEqual(self.found('void f(struct Shot *shot, struct ObjectPosition *position,\n       SpriteFrameState *sprite);\n'), [])
        self.assertEqual(self.found('void f(Shot *, ObjectPosition *, SpriteFrameState *);\nvoid g(ObjectPosition *from, ObjectPosition *to);\n'), [])

    def test_brace_and_empty_lines(self):
        self.assertEqual(self.found('void f(void)\n{\n}\n'), [('brace', 2)])
        self.assertEqual(self.found('void f(void) {\n}\n\nstruct A\n{\n    s32 a;\n};\n'), [])
        self.assertEqual(self.found('s32 a;\n\n\ns32 b;\n\ns32 c;\n'), [('empty', 2)])

    def test_a_header_is_included_once(self):
        a, b = '#include "a.h"\n', '#include "b.h"\n'
        for text, want in ((a + b, 0), (a + b + a, 1), (a + a + a, 2), (a + '#include "x/a.h"\n#include <a.h>\n', 0),
                           ('#ifndef G\n#define G\n' + a + b + a + '#endif\n', 1), (a + '#if X\n' + a + '#endif\n', 1),      # the first holds there too
                           ('#if X\n' + a + '#else\n' + a + '#endif\n', 0), ('#ifdef X\n' + a + '#endif\n' + a, 0), ('# include "a.h"\n\t#include  "a.h"\n', 1)):
            with self.subTest(text=text):
                self.assertEqual(len(O.include_places(text)), want)
        self.assertEqual([c for c, _ in O.places('src/x.c', a + b + a, O.Pointers([]))], ['include'])
        self.assertEqual([c for c, _ in O.places('src/sdk/x.c', a + a, O.Pointers([]))], ['include'])

    def test_the_library_keeps_its_numbers_and_names(self):
        self.assertEqual(self.found('enum { ONE = 1 };\nvoid f(Node *node) {\n    node->timer = 0x10 << 0x4;\n    node->next = 0;\n}\n', 'src/sdk/a.c'), [('null', 4)])

    def run_main(self, d, *more):
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            return O.main(['--root', d, *more]), out.getvalue()

    def test_the_list_may_only_shrink(self):
        with tempfile.TemporaryDirectory() as d:
            self.tree(d, 's32 f(s32 n) {\n    return n << 0x4 << 0x2;\n}\n')
            self.assertEqual(self.run_main(d)[0], 1)
            known = Path(d) / O.KNOWN
            known.parent.mkdir(parents=True)
            known.write_text('# head\nclass\tfile\tname\tcount\treason\nshift\tsrc/a.c\tf\t2\ta reason\n')
            self.assertEqual(self.run_main(d)[0], 0)
            self.tree(d, 's32 f(s32 n) {\n    return n << 0x4 << 2;\n}\n')
            self.assertEqual(self.run_main(d)[0], 1)                    # a row with more than there is
            self.assertEqual(self.run_main(d, '--write-known')[0], 0)
            self.assertIn('shift\tsrc/a.c\tf\t1\ta reason', known.read_text())
            self.tree(d, 's32 f(s32 n) {\n    return n << 0x4 << 0x2;\n}\n')
            code, text = self.run_main(d, '--write-known')              # never adds
            self.assertEqual(code, 1)
            self.assertIn('src/a.c:2: f: shift:', text)
            self.assertIn('\t1\t', known.read_text())

    LIST = 'class\tfile\tname\tcount\treason\n'

    def listed(self, d, *rows):
        known = Path(d) / O.KNOWN
        known.parent.mkdir(parents=True, exist_ok=True)
        known.write_text(self.LIST + ''.join('\t'.join(r) + '\n' for r in rows))

    def test_a_place_does_not_hide_behind_one_that_went(self):
        with tempfile.TemporaryDirectory() as d:
            self.tree(d, 's32 f(s32 n) {\n    return n;\n}\n\ns32 g(s32 n) {\n    return n << 0x4;\n}\n')
            self.listed(d, ('shift', 'src/a.c', 'f', '1', 'a reason'))
            code, text = self.run_main(d)
            self.assertEqual(code, 1)
            self.assertIn('src/a.c:6: g: shift:', text)
            self.assertIn('src/a.c: f: shift is listed 1 time(s) and found 0', text)

    def test_the_name_of_a_place(self):
        with tempfile.TemporaryDirectory() as d:
            self.tree(d, 'enum Kind { ONE = 1 };\nenum { TWO = 2 };\n#define UP(v) \\\n    ((v) << 0x10)\ns32 table[1 << 0x4];\n')
            self.assertEqual([x[2] for x in O.scan(d)], ['Kind', 'TWO', 'UP', '-'])

    def test_doubled_rows_and_rows_without_a_reason(self):
        with tempfile.TemporaryDirectory() as d:
            self.tree(d, 's32 f(s32 n) {\n    return n << 0x4;\n}\n')
            row = ('shift', 'src/a.c', 'f', '1', 'a reason')
            for rows, word in ((row, row), 'stands twice'), ((row[:4] + ('',),), 'no reason'), ((row, ('null', 'src/a.c', 'f', '0', 'x')), 'counts 0'):
                self.listed(d, *rows)
                code, text = self.run_main(d)
                self.assertEqual(code, 1, rows)
                self.assertIn(word, text)

    def test_a_tree_without_sources(self):
        with tempfile.TemporaryDirectory() as d, contextlib.redirect_stderr(io.StringIO()):
            self.assertEqual(self.run_main(d)[0], 2)

    def test_the_list_against_the_base(self):
        two = 's32 f(s32 n) {\n    return n << 0x4 << 0x2;\n}\n'
        with tempfile.TemporaryDirectory() as d:
            def git(*a):
                subprocess.run(['git', '-C', d, '-c', 'user.name=t', '-c', 'user.email=t@t', *a], check=True, capture_output=True)
            git('init', '-q')
            self.tree(d, two)
            git('add', '-A')
            git('commit', '-qm', 'no list')
            self.listed(d, ('shift', 'src/a.c', 'f', '1', 'a reason'))
            self.tree(d, two.replace('0x2', '2'))
            self.assertEqual(self.run_main(d, '--base', 'HEAD')[0], 0)         # the first list
            git('add', '-A')
            git('commit', '-qm', 'a list')
            self.assertEqual(self.run_main(d, '--base', 'HEAD')[0], 0)
            self.tree(d, two)                                                 # a count raised by hand
            self.listed(d, ('shift', 'src/a.c', 'f', '2', 'a reason'))
            self.assertEqual(self.run_main(d)[0], 0)
            code, text = self.run_main(d, '--base', 'HEAD')
            self.assertEqual(code, 1)
            self.assertIn('shift | src/a.c | f: 1 more than the list at the base', text)
            self.tree(d, two.replace('0x2', '2').replace(' f(', ' g('))       # the routine has another name
            self.listed(d, ('shift', 'src/a.c', 'g', '1', 'a reason'))
            self.assertEqual(self.run_main(d, '--base', 'HEAD')[0], 0)
            self.tree(d, two.replace('0x2', '2').replace(' f(', ' g(') + 's32 f(s32 n);\n')      # ... and f still stands
            self.assertEqual(self.run_main(d, '--base', 'HEAD')[0], 1)
            self.tree(d, two.replace('0x2', '2'))                             # the file is another, and the old one still stands
            self.tree(d, two.replace('0x2', '2'), 'src/b.c')
            self.listed(d, ('shift', 'src/b.c', 'f', '1', 'a reason'))
            (Path(d) / 'src/a.c').write_text('')
            self.assertEqual(self.run_main(d, '--base', 'HEAD')[0], 1)
            (Path(d) / 'src/a.c').unlink()
            self.assertEqual(self.run_main(d, '--base', 'HEAD')[0], 0)
            self.tree(d, 's32 f(s32 n) {\n\n\n    return n;\n}\n')           # another class is never the same row
            (Path(d) / 'src/b.c').unlink()
            self.listed(d, ('empty', 'src/a.c', '-', '1', 'a reason'))
            self.assertEqual(self.run_main(d, '--base', 'HEAD')[0], 1)
            self.tree(d, two.replace('0x2', '2').replace(' f(', ' g('))
            self.tree(d, two.replace('0x2', '2').replace(' f(', ' g('), 'src/b.c')
            self.listed(d, ('shift', 'src/a.c', 'g', '1', 'a reason'), ('shift', 'src/b.c', 'g', '1', 'a reason'))
            self.assertEqual(self.run_main(d, '--base', 'HEAD')[0], 1)         # one row became two


if __name__ == '__main__':
    unittest.main()
