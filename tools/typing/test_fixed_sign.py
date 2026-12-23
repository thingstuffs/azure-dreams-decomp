#!/usr/bin/env python3
"""Tests for fixed_sign.py (lexical parts: declaration span, read context, respelling)."""
import importlib.util
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import fixed_sign as FS  # noqa: E402


class LexicalTest(unittest.TestCase):
    def test_decl_span_in_the_named_record(self):
        text = ('typedef struct A { Fixed1616 x; } A;\n'
                'typedef struct B {\n    Fixed1616 y;\n    Fixed1616 x; /* c */\n} B;\n')
        start, end, name = FS.decl_span(text, 'B', 'x')
        self.assertEqual(name, 'Fixed1616')
        self.assertGreater(start, text.index('struct B'))
        self.assertEqual(text[start:end], 'Fixed1616')
        self.assertIsNone(FS.decl_span(text, 'B', 'z'))

    def test_context(self):
        def ctx(src):
            a = src.index('@')
            b = src.index('@', a + 1)
            clean = src.replace('@', ' ')
            return FS.context_of(clean, a, b)
        self.assertEqual(ctx('if (@p->x.w.i@ == 3) {'), 'eq')
        self.assertEqual(ctx('if (h < @p->x.w.i@) {'), 'order')
        self.assertEqual(ctx('t = @p->x.w.i@;'), 'copy')
        self.assertEqual(ctx('t = (s16)@p->x.w.i@ + 1;'), 'cast')
        self.assertEqual(ctx('f(a, @p->x.w.i@, b);'), 'arg')
        self.assertEqual(ctx('t = @p->x.w.i@ - 0x20;'), 'arith')
        self.assertEqual(ctx('t = tbl[@p->x.w.i@];'), 'index')

    def test_function_at(self):
        text = 'void f(void) {\n}\nstatic s32 g(Foo *p, s16 a)\n{\n    return p->x;\n}\n'
        self.assertEqual(FS.function_at(text, text.index('return')), 'g')


class RespellTest(unittest.TestCase):
    def test_base_start_and_classes(self):
        text = ('void f(Rec *p, Rec **t, int k) {\n'
                '    a = p->pos.x.unsigned_parts.integer;\n'
                '    t[k]->x.unsigned_parts.integer = 3;\n'
                '    b = (u16)(*p).x.unsigned_parts.integer;\n'
                '    c = (s16) get(p)->x.unsigned_parts.integer;\n'
                '    d = e & p->x.unsigned_parts.integer;\n'
                '    q = &p->x.unsigned_parts.integer;\n'
                '    p->x.unsigned_parts.integer++;\n'
                '}\n')
        sites = FS.part_sites(text)
        self.assertEqual([text[s['start']:s['end']].split('.unsigned_parts')[0].split('->unsigned_parts')[0]
                          for s in sites],
                         ['p->pos.x', 't[k]->x', '(*p).x', 'get(p)->x', 'p->x', 'p->x', 'p->x'])
        self.assertEqual([s['kind'] for s in sites], ['read', 'assign', 'ucast', 'scast', 'read', 'store', 'store'])
        self.assertEqual({s['function'] for s in sites}, {'f'})
        out = FS.render(text, sites, ['cast', 'storecast', 'plain', 'drop', 'plain', 'plain', None])
        self.assertIn('a = (u16)p->pos.x.w.i;', out)
        self.assertIn('t[k]->x.w.i = (u16)(3);', out)
        self.assertIn('b = (u16)(*p).x.w.i;', out)
        self.assertIn('c = get(p)->x.w.i;', out)
        self.assertIn('p->x.unsigned_parts.integer++;', out)

    @unittest.skipUnless(importlib.util.find_spec('capstone'), 'the capstone module is not installed')
    def test_compiled_decision(self):
        import tempfile
        import sign_pun_retire as SP
        repo = Path(__file__).resolve().parents[2]
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'include').mkdir()
            (root / 'src').mkdir()
            (root / 'include/fix.h').write_text(
                'typedef unsigned short u16;\ntypedef short s16;\n'
                'typedef union Fixed1616 { int v; struct { unsigned short frac; short i; } w;\n'
                '    struct { unsigned short fraction; unsigned short integer; } unsigned_parts; } Fixed1616;\n')
            (root / 'src/a.c').write_text(
                '#include "fix.h"\n'
                'int f(Fixed1616 *p, int h) {\n'
                '    return p->unsigned_parts.integer + h;\n'
                '}\n'
                'void g(Fixed1616 *p, Fixed1616 *q) {\n'
                '    q->unsigned_parts.integer = p->unsigned_parts.integer;\n'
                '}\n'
                'int k(Fixed1616 *p) {\n'
                '    return (short)p->unsigned_parts.integer;\n'
                '}\n')
            unit = FS.PartsUnit(root, 'src/a.c', SP.Compiler(root, jobs=1, build_root=repo), ['src/a.c'], {})
            unit.left = ''
            choice = unit.decide()
            self.assertEqual([(s['function'], s['kind'], c) for s, c in zip(unit.sites, choice)],
                             [('f', 'read', 'cast'), ('g', 'assign', 'plain'), ('g', 'read', 'plain'),
                              ('k', 'scast', 'drop')])
            out = FS.render(unit.text, unit.sites, choice)
            self.assertIn('return (u16)p->w.i + h;', out)
            self.assertIn('q->w.i = p->w.i;', out)
            self.assertIn('return p->w.i;', out)


if __name__ == '__main__':
    unittest.main()
