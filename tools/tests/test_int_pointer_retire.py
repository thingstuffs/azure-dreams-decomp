#!/usr/bin/env python3
"""Unit tests for tools/typing/int_pointer_retire.py: small fixtures parsed by clang and compiled by the
tree's own compiler (default cell, no build graph)."""
from pathlib import Path
import shutil
import sys
import tempfile
import unittest

TOOLS = Path(__file__).resolve().parents[1]
REPO = TOOLS.parent
sys.path[:0] = [str(TOOLS / 'typing'), str(TOOLS), str(TOOLS / 'lint')]
import int_pointer_retire as I  # noqa: E402

GCC = REPO / 'toolchain/compilers/gcc-2.7.2-cdk/gcc'
TYPES = ('typedef int s32;\ntypedef unsigned int u32;\ntypedef short s16;\ntypedef unsigned char u8;\n'
         'typedef struct Rec { s32 x; s32 y; } Rec;\ntypedef struct Other { s16 a; s16 b; } Other;\n')


def fixture(test, body):
    td = tempfile.TemporaryDirectory()
    test.addCleanup(td.cleanup)
    root = Path(td.name)
    (root / 'include').mkdir()
    (root / 'src').mkdir()
    (root / 'include/rec.h').write_text(TYPES)
    (root / 'src/a.c').write_text('#include "rec.h"\n' + body)
    return root


def census(root):
    unit, plans, sites, err = I.census_file(root, 'src/a.c')
    return {p.name: p for p in plans}, sites


@unittest.skipUnless(shutil.which('clang'), 'needs clang')
class CensusTest(unittest.TestCase):
    def test_two_objects_and_stride_and_disagreement(self):
        root = fixture(self, 'int f(Rec *r, int i) {\n'
                             '    s32 a = (s32)r;\n    a += i;\n    return ((Rec *)a)->x;\n}\n'
                             'int g(Rec *r) {\n    s32 c = (s32)r;\n    c += 2;\n    return ((Rec *)c)->x;\n}\n'
                             'int h(Rec *r) {\n    s32 d = (s32)r;\n    return ((Rec *)d)->x + ((Other *)d)->a;\n}\n'
                             'int k(Rec *r) {\n    s32 e = (s32)r;\n    return ((Rec *)e)->x + (e & 3);\n}\n')
        plans, _ = census(root)
        self.assertEqual(plans['a'].reason, 'two_objects:step:+=')
        self.assertEqual(plans['c'].reason, 'cursor_stride:2 vs 8')
        self.assertTrue(plans['d'].reason.startswith('votes_disagree'))
        self.assertEqual(plans['e'].reason, 'two_objects:BinaryOperator:&')

    def test_site_roots(self):
        root = fixture(self, 'typedef struct Hold { s32 word; } Hold;\n'
                             'int f(s32 arg, Hold *h) {\n'
                             '    return ((Rec *)arg)->x + ((Rec *)h->word)->y + ((Rec *)0x80010000)->x;\n}\n')
        _, sites = census(root)
        self.assertEqual(sorted(s['root'] for s in sites), ['constant_address', 'member', 'parameter'])

    def test_planned_edits(self):
        root = fixture(self, 'int f(Rec *r) {\n    s32 p;\n    p = (s32)r;\n    if (p != 0) {\n'
                             '        ((Rec *)p)->y = 1;\n        p += 8;\n    }\n    return ((Rec *)p)->x;\n}\n')
        plans, _ = census(root)
        p = plans['p']
        self.assertEqual((p.reason, p.spelling), ('', 'Rec *'))
        text = (root / 'src/a.c').read_text()
        out = I.apply_edits(text, p.edits)
        self.assertIn('Rec *p;', out)
        self.assertIn('p = r;', out)
        self.assertIn('p->y = 1;', out)
        self.assertIn('p += 1;', out)
        self.assertIn('return p->x;', out)

    def test_void_hop_dropped(self):
        root = fixture(self, 'extern void take(void *p);\nint f(Rec *r) {\n    s32 w = (s32)r;\n'
                             '    take((void *)w);\n    return ((Other *)((void *)w))->a + ((Rec *)w)->x;\n}\n')
        plans, _ = census(root)
        out = I.apply_edits((root / 'src/a.c').read_text(), plans['w'].edits)
        self.assertIn('take(w);', out)
        self.assertIn('((Other *)w)->a + w->x', out)

    def test_index_sum_over_byte_pointer(self):
        root = fixture(self, 'extern u8 table[];\nint f(int i) {\n    u32 base = (u32)table;\n'
                             '    return ((Rec *)(i * 8 + base))->x + ((Other *)(base + 4))->a;\n}\n')
        plans, _ = census(root)
        p = plans['base']
        self.assertEqual((p.reason, p.spelling), ('', 'u8 *'))   # offsets and index sums do not vote
        out = I.apply_edits((root / 'src/a.c').read_text(), p.edits)
        self.assertIn('u8 *base = table;', out)
        self.assertIn('((Rec *)(i * 8 + base))->x + ((Other *)(base + 4))->a', out)

    def test_whole_operand_sum_unwrapped(self):
        root = fixture(self, 'typedef struct Cur { u8 *cursor; } Cur;\nint f(Cur *c) {\n'
                             '    u32 key = (u32)c->cursor;\n    int lo = *(u8 *)key;\n'
                             '    int hi = *(u8 *)(key + 1);\n    c->cursor = (u8 *)(key + 2);\n    return lo + hi;\n}\n')
        plans, _ = census(root)
        out = I.apply_edits((root / 'src/a.c').read_text(), plans['key'].edits)
        self.assertIn('u8 *key = c->cursor;', out)
        self.assertIn('int hi = *(key + 1);', out)        # an operand of `*` keeps its parentheses
        self.assertIn('c->cursor = key + 2;', out)        # a whole right-hand side needs none

    def test_overlapping_edits_refused(self):
        with self.assertRaises(ValueError):
            I.apply_edits('abcdef', [(0, 3, 'x'), (2, 4, 'y')])


@unittest.skipUnless(GCC.is_file() and shutil.which('clang'), 'needs clang and the tree compiler')
class TrialTest(unittest.TestCase):
    def run_trial(self, body):
        import sign_pun_retire as SP
        root = fixture(self, body)
        plans, _ = census(root)
        comp = SP.Compiler(root, jobs=2, build_root=REPO)
        verdicts = I.trial_file(root, 'src/a.c', list(plans.values()), comp, None, lambda m: None,
                                require_recipe=False)
        return root, plans, verdicts

    def test_kept_and_text_written(self):
        root, plans, verdicts = self.run_trial(
            'extern Rec *find(void);\nint f(void) {\n    s32 p = (s32)find();\n'
            '    ((Rec *)p)->y = 3;\n    return ((Rec *)p)->x;\n}\n')
        self.assertEqual(verdicts[plans['p']], 'kept')
        text = (root / 'src/a.c').read_text()
        self.assertIn('Rec *p = find();', text)
        self.assertIn('return p->x;', text)

    def test_no_gain_and_no_vote(self):
        # the offset is not a multiple of the record: it is taken from (u8 *)p, a cast for the one removed
        root, plans, verdicts = self.run_trial(
            'extern void *find(void);\nint f(void) {\n    s32 p = (s32)find();\n'
            '    return ((Other *)(p + 2))->a + ((Other *)p)->b;\n}\n'
            'void *g(Rec *r) {\n    s32 q;\n    q = 0;\n    return (void *)q;\n}\n')
        self.assertEqual(verdicts[plans['p']], 'no_gain')
        self.assertEqual(plans['q'].reason, 'no_vote')    # only a null store and a void * use
        self.assertIn('s32 p = (s32)find();', (root / 'src/a.c').read_text())

    def test_open_bridge_cast_kept(self):
        import json
        import sign_pun_retire as SP
        body = ('extern Rec *find(void);\nint f(void) {\n    s32 p = (s32)find();\n'
                '    ((Rec *)p)->y = 3;\n    return ((Rec *)p)->x;\n}\n')
        root = fixture(self, body)
        (root / 'ledger').mkdir()
        (root / 'ledger/bridge_casts.jsonl').write_text(json.dumps(dict(
            file='src/a.c', function='f', cast_text='(s32)find()', ordinal=1, status='open')) + '\n')
        plans, _ = census(root)
        comp = SP.Compiler(root, jobs=2, build_root=REPO)
        verdicts = I.trial_file(root, 'src/a.c', list(plans.values()), comp, None, lambda m: None,
                                require_recipe=False)
        self.assertEqual(verdicts[plans['p']], 'bridge_cast:f:(s32)find()')
        self.assertIn('s32 p = (s32)find();', (root / 'src/a.c').read_text())

    def test_signed_compare_differs(self):
        # a signed compare of two addresses becomes an unsigned pointer compare: the object changes
        root, plans, verdicts = self.run_trial(
            'int f(Rec *r, Rec *end) {\n    s32 p = (s32)r;\n    int n = 0;\n'
            '    while (p < (s32)end) {\n        n += ((Rec *)p)->x;\n        p += 8;\n    }\n    return n;\n}\n')
        self.assertEqual(verdicts[plans['p']], 'object_differs')
        self.assertIn('s32 p = (s32)r;', (root / 'src/a.c').read_text())


if __name__ == '__main__':
    unittest.main()
