#!/usr/bin/env python3
"""Unit tests for tools/typing/int_pointer_members.py: small fixtures parsed by clang and compiled by the
tree's own compiler (default cell, no build graph)."""
from pathlib import Path
import shutil
import sys
import tempfile
import unittest

TOOLS = Path(__file__).resolve().parents[1]
REPO = TOOLS.parent
sys.path[:0] = [str(TOOLS / 'typing'), str(TOOLS), str(TOOLS / 'lint')]
import int_pointer_members as M  # noqa: E402

GCC = REPO / 'toolchain/compilers/gcc-2.7.2-cdk/gcc'
HEADER = ('typedef int s32;\ntypedef unsigned int u32;\ntypedef unsigned char u8;\n'
          'typedef struct Rec { s32 x; s32 y; } Rec;\n'
          'typedef struct Holder {\n    s32 link;\n    u32 cursor;\n    s32 count;\n    s32 pair_a, pair_b;\n} Holder;\n'
          'typedef union Word { s32 v; u8 b[4]; } Word;\n'
          'typedef Holder HolderAlias;\n')


def fixture(test, units):
    td = tempfile.TemporaryDirectory()
    test.addCleanup(td.cleanup)
    root = Path(td.name)
    (root / 'include').mkdir()
    (root / 'src').mkdir()
    (root / 'include/hold.h').write_text(HEADER)
    for name, body in units.items():
        (root / 'src' / name).write_text('#include "hold.h"\n' + body)
    return root


def run_census(test, root, units):
    out = Path(tempfile.mkdtemp())
    test.addCleanup(shutil.rmtree, out)
    members, rows = M.census(root, sorted('src/' + u for u in units), out, 1)
    return {m['member']: m for m in members}, rows, out


@unittest.skipUnless(shutil.which('clang'), 'needs clang')
class CensusTest(unittest.TestCase):
    def test_member_keyed_by_declaration_through_alias(self):
        units = {'a.c': 'void put(Holder *h, Rec *r) {\n    h->link = (s32)r;\n}\n',
                 'b.c': 'int get(HolderAlias *h) {\n    if (h->link == 0) return 0;\n    return ((Rec *)h->link)->x;\n}\n'}
        root = fixture(self, units)
        members, rows, _ = run_census(self, root, units)
        m = members['link']
        self.assertEqual(m['key'], 'include/hold.h:6:link')
        self.assertEqual(m['verdict'], 'candidate')
        self.assertEqual(m['units'], 2)
        self.assertEqual(sorted(r['kind'] for r in rows if r['key'] == m['key']),
                         ['cast_use', 'null_test', 'store_ptr'])

    def test_integer_use_and_union_and_address_taken(self):
        units = {'a.c': 'void put(Holder *h, Rec *r, Word *w) {\n    h->count = (s32)r;\n    h->count |= 3;\n'
                        '    w->v = (s32)r;\n    h->cursor = (u32)r;\n}\n'
                        'int get(Holder *h, Word *w) {\n    u32 *p = &h->cursor;\n'
                        '    return ((Rec *)h->count)->x + ((Rec *)w->v)->y + (int)p;\n}\n'}
        root = fixture(self, units)
        members, _, _ = run_census(self, root, units)
        self.assertEqual(members['count']['verdict'], 'two_objects')
        self.assertEqual(members['v']['verdict'], 'union_member')
        self.assertEqual(members['cursor']['verdict'], 'address_taken')

    def test_copy_into_local_is_a_link(self):
        units = {'a.c': 'int get(Holder *h) {\n    s32 t = h->link;\n    return ((Rec *)t)->x;\n}\n'
                        'void put(Holder *h, Rec *r) {\n    h->link = (s32)r;\n}\n'}
        root = fixture(self, units)
        members, _, _ = run_census(self, root, units)
        self.assertEqual(members['link']['verdict'], 'candidate')
        self.assertEqual(members['link']['links'], 'to_local:get:t')

    def test_render_nested_slices(self):
        text = 'f(((B *)((A *)x->m)->n)->k);'
        o0 = text.index('((B *)')
        o1 = text.index('->k')
        r0 = text.index('((A *)')
        r1 = o1 - 1
        i1 = text.index(')->n')
        inner = (r0, i1 + 1, (text.index('x->m'), text.index('x->m') + 4))
        outer = (o0, o1, (r0, r1))
        self.assertEqual(M.render(text, [outer, inner]), 'f(x->m->n->k);')
        with self.assertRaises(ValueError):
            M.render(text, [(0, 5, 'a'), (3, 8, 'b')])


@unittest.skipUnless(GCC.is_file() and shutil.which('clang'), 'needs clang and the tree compiler')
class ApplyTest(unittest.TestCase):
    def run_apply(self, units, keys=None):
        root = fixture(self, units)
        members, rows, cdir = run_census(self, root, units)
        out = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, out)
        import sign_pun_retire as SP
        orig = SP.Compiler

        class Fixture(SP.Compiler):
            def __init__(self, root, jobs=4, build_root=None):
                super().__init__(root, jobs=jobs, build_root=REPO)
        SP.Compiler = Fixture
        try:
            M.apply_members(root, cdir, keys or [], out, 1, None, log=lambda m: None)
        finally:
            SP.Compiler = orig
        import csv
        with (out / 'trial.tsv').open() as f:
            trial = {r['member']: r for r in csv.DictReader(f, delimiter='\t')}
        return root, trial

    def test_kept_header_and_sites(self):
        units = {'a.c': 'void put(Holder *h, Rec *r) {\n    h->link = (s32)r;\n}\n'
                        'int get(Holder *h) {\n    if (h->link == 0) return 0;\n    return ((Rec *)h->link)->x;\n}\n'}
        root, trial = self.run_apply(units)
        self.assertEqual(trial['link']['verdict'], 'kept')
        self.assertIn('Rec *link;', (root / 'include/hold.h').read_text())
        text = (root / 'src/a.c').read_text()
        self.assertIn('h->link = r;', text)
        self.assertIn('return h->link->x;', text)

    def test_local_copy_retyped_with_member(self):
        units = {'a.c': 'void put(Holder *h, Rec *r) {\n    h->link = (s32)r;\n}\n'
                        'int get(Holder *h) {\n    s32 t = h->link;\n    return ((Rec *)t)->y;\n}\n'}
        root, trial = self.run_apply(units)
        self.assertEqual(trial['link']['verdict'], 'kept')
        text = (root / 'src/a.c').read_text()
        self.assertIn('Rec *t = h->link;', text)
        self.assertIn('return t->y;', text)

    def test_member_seen_only_through_a_local(self):
        units = {'a.c': 'int get(Holder *h) {\n    s32 t = h->link;\n    return ((Rec *)t)->y;\n}\n'}
        root, trial = self.run_apply(units)
        self.assertEqual(trial['link']['verdict'], 'kept')
        self.assertEqual(trial['link']['chosen'], 'Rec *')
        self.assertIn('Rec *link;', (root / 'include/hold.h').read_text())
        self.assertIn('Rec *t = h->link;', (root / 'src/a.c').read_text())

    def test_void_store_held_unless_allowed(self):
        units = {'a.c': 'extern void take(void *p);\nvoid put(Holder *h, void *p) {\n    h->link = (s32)p;\n}\n'
                        'void use(Holder *h) {\n    take((void *)h->link);\n}\n'}
        root, trial = self.run_apply(units)
        self.assertEqual(trial['link']['verdict'], 'void_only')
        self.assertIn('s32 link;', (root / 'include/hold.h').read_text())

    def test_multi_declarator_refused(self):
        units = {'a.c': 'void put(Holder *h, Rec *r) {\n    h->pair_a = (s32)r;\n}\n'
                        'int get(Holder *h) {\n    return ((Rec *)h->pair_a)->x;\n}\n'}
        root, trial = self.run_apply(units)
        self.assertEqual(trial['pair_a']['verdict'], 'multi_declarator')
        self.assertIn('s32 pair_a, pair_b;', (root / 'include/hold.h').read_text())


if __name__ == '__main__':
    unittest.main()
