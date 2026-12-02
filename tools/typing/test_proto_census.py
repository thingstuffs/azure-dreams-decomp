"""proto_census / proto_trial: the lexical parts (declarations, calls, argument casts, rewrites).

    python3 -m unittest tools.typing.test_proto_census
"""
from pathlib import Path
import sys
import unittest

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(HERE.parent))
import proto_census as C  # noqa: E402
import proto_trial as T  # noqa: E402

SOURCE = '''#include "a.h"
extern s16 probe(u16 x, u16 y, s16 limit);   /* local view */
s16 probe();

void walk(Pos *p, s32 z) {
    s32 h;

    h = probe((u16)p->x.w.i, ((u16) p->y.w.i), (s16)(z - 0x20));
    if (probe((p->tx << 6) | 0x20, p->ty, z) < 0) {
        h = 0;
    }
    other((u16)(h + 1) | 2);
}
'''


class CensusTest(unittest.TestCase):
    def test_declarations(self):
        rows = C.declarations(SOURCE, 'probe')
        self.assertEqual([(r[0], r[1], r[2]) for r in rows], [(2, 's16', 'u16,u16,s16'), (3, 's16', '')])

    def test_normalise_params(self):
        self.assertEqual(C.normalise_params('s32 x, s32 y, s16 min_height'), 's32,s32,s16')
        self.assertEqual(C.normalise_params('u16, u16, s16'), 'u16,u16,s16')
        self.assertEqual(C.normalise_params('void *p, unsigned short v'), 'void*,unsigned short')
        self.assertEqual(C.normalise_params(''), '')

    def test_calls_and_casts(self):
        found = C.calls(SOURCE, 'probe')
        self.assertEqual(len(found), 2)
        _, line, func, args, ctx, spans = found[0]
        self.assertEqual((line, func), (8, 'walk'))
        self.assertEqual([C.leading_cast(a) for a in args], ['u16', 'u16', 's16'])
        self.assertEqual(ctx, 'h = CALL')
        self.assertEqual([SOURCE[a:b] for a, b in spans], ['(u16)p->x.w.i', '((u16) p->y.w.i)', '(s16)(z - 0x20)'])
        _, _, _, args, ctx, _ = found[1]
        self.assertEqual([C.leading_cast(a) for a in args], ['', '', ''])
        self.assertEqual(ctx, 'if (CALL < 0) { h = 0')

    def test_cast_on_part_is_not_leading(self):
        self.assertEqual(C.leading_cast('(u16)a + b'), '')
        self.assertEqual(C.leading_cast('(u16)(a + b)'), 'u16')
        self.assertEqual(C.leading_cast('(u16)a[3].b'), 'u16')
        self.assertEqual(C.leading_cast('(u16)p->z.w.i - 0x20'), '')

    def test_seen_declarations(self):
        pre = '# 1 "include/a.h"\nextern s32 probe(s32 x, s32 y, s16 limit);\n# 4 "src/u.c"\n\ns16 probe();\n'
        seen = C.seen_declarations(pre, 'probe', '/nonexistent')
        self.assertEqual([s[0] for s in seen], ['include/a.h:1', 'src/u.c:5'])
        self.assertEqual(C.effective(seen), 's32 (s32,s32,s16)')
        self.assertEqual(C.effective([]), 'implicit')


    def test_used_before_declared(self):
        self.assertTrue(C.used_before_declared('void g(void) {\n    h = probe(1, 2, 3);\n}\ns16 probe();\n', 'probe'))
        self.assertFalse(C.used_before_declared('s16 probe(s32 x);\nvoid g(void) {\n    probe(1);\n}\n', 'probe'))
        self.assertFalse(C.used_before_declared('s32 probe(s32 x, s32 y)\n{\n}\n', 'probe'))
        self.assertTrue(C.used_before_declared('void g(void) {\n    if (probe(1) < 0) {\n', 'probe'))


class TrialTextTest(unittest.TestCase):
    def test_redundant(self):
        self.assertTrue(T.redundant('u16', 'u16'))
        self.assertTrue(T.redundant('u16', 's16'))      # (s16)(u16)v == (s16)v
        self.assertFalse(T.redundant('s32', 's32'))     # may convert a pointer: never stripped
        self.assertFalse(T.redundant('u32', 's16'))
        self.assertFalse(T.redundant('u16', 's32'))
        self.assertFalse(T.redundant('s16', 's32'))

    def test_parse_proto(self):
        self.assertEqual(T.parse_proto('s16 probe(u16 x, u16 y, s16 limit);', 'probe'), ('s16', ['u16', 'u16', 's16']))
        self.assertEqual(T.parse_proto('extern s32 probe(s32, s32, s32)', 'probe'), ('s32', ['s32', 's32', 's32']))

    def test_cast_span_strip(self):
        text = 'f(((u16) p->y.w.i), (s16)(z - 1))'
        _, _, _, args, _, spans = C.calls('void g(void) {\n' + text + ';\n}\n', 'f')[0]
        base = len('void g(void) {\n')
        out = text
        for a, b in reversed(spans):
            s, e = T.cast_span('void g(void) {\n' + text, a, b)
            out = out[:s - base] + out[e - base:]
        self.assertEqual(out, 'f((p->y.w.i), (z - 1))')

    def test_respell_definition(self):
        text = 's32 probe(s32 x, s32 y, s16 limit) {\n    return x;\n}\n'
        self.assertEqual(T.respell_definition(text, 'probe', 's16', ['u16', 'u16', 's16']),
                         's16 probe(u16 x, u16 y, s16 limit) {\n    return x;\n}\n')

    def test_toggles_and_render(self):
        text = ('void walk(Pos *p, s32 z) {\n'
                '    s32 h;\n'
                '    h = (s16)probe((u16)p->x.w.i, p->y.w.i + 1, (s16)(z - 0x20));\n'
                '}\n')
        trial = T.Trial('.', 'probe', 'include/a.h', 's32 probe(s32 x, s32 y, s16 limit);')
        tg = trial.toggles(text, ['u16', 'u16', 's16'], 's16')
        kinds = sorted((t['kind'], t['arg'], t['cast']) for t in tg)
        # (s16) on the result stays under an s32 return; (u16) on x stays under an s32 parameter; (s16) on the
        # s16 parameter is redundant; y saw a u16 parameter and has no cast: an added (u16) can restore it
        self.assertEqual(kinds, [('add', 1, 'u16'), ('strip', 2, 's16')])
        on = [t['kind'] == 'strip' for t in tg]
        self.assertIn('probe((u16)p->x.w.i, p->y.w.i + 1, z - 0x20)', trial.render(text, tg, on))
        on = [True] * len(tg)
        self.assertIn('probe((u16)p->x.w.i, (u16)(p->y.w.i + 1), z - 0x20)', trial.render(text, tg, on))
        trial16 = T.Trial('.', 'probe', 'include/a.h', 's16 probe(u16 x, u16 y, s16 limit);')
        tg = trial16.toggles(text, ['s32', 's32', 's16'], 's32')
        self.assertEqual(sorted((t['kind'], t['arg'], t['cast']) for t in tg),
                         [('strip', -1, 's16'), ('strip', 0, 'u16'), ('strip', 2, 's16')])
        out = trial16.render(text, tg, [True] * len(tg))
        self.assertIn('h = probe(p->x.w.i, p->y.w.i + 1, z - 0x20);', out)

    def test_added_cast_wraps_whole_argument(self):
        text = 'void f(void) {\n    probe((a << 6) | 0x20, (b), c);\n}\n'
        trial = T.Trial('.', 'probe', 'include/a.h', 's32 probe(s32 x, s32 y, s32 z);')
        tg = trial.toggles(text, ['u16', 'u16', 's32'], 's32')
        out = trial.render(text, tg, [True] * len(tg))
        self.assertIn('probe((u16)((a << 6) | 0x20), (u16)(b), c)', out)

    def test_result_redundant(self):
        self.assertTrue(T.result_redundant('s16', 's16'))
        self.assertTrue(T.result_redundant('s32', 's16'))
        self.assertFalse(T.result_redundant('u16', 's16'))
        self.assertFalse(T.result_redundant('s16', 's32'))

    def test_insertion_before_first_call(self):
        text = '#include "a.h"\nvoid f(void) {\n    probe(1, 2, 3);\n}\n#include "b.h"\nvoid g(void) {}\n'
        out = T.add_line_after_includes(text, 'extern s16 probe();', 'probe')
        self.assertTrue(out.startswith('#include "a.h"\nextern s16 probe();\nvoid f'))
        self.assertTrue(T.add_include('void f(void) { probe(); }\n', 'include/x.h', 'probe').startswith('#include "x.h"'))

    def test_delete_and_include(self):
        text, gone = T.delete_declarations(SOURCE, 'probe')
        self.assertEqual([g[0] for g in gone], [2, 3])
        self.assertNotIn('local view', text)
        self.assertIn('#include "a.h"\n#include "dungeon/level.h"\n', T.add_include(text, 'include/dungeon/level.h'))


if __name__ == '__main__':
    unittest.main()
