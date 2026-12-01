#!/usr/bin/env python3
"""Tests for weak_source_census.py (synthetic flow units; no code map, no build)."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import weak_source_census as W


def fn(key, file, params=(), name=None):
    return {'key': key, 'name': name or key, 'file': file, 'line': 1,
            'params': [{'name': p, 'type': 'void *'} for p in params], 'ret': 'void'}


def edge(k, dst, src, st, line, file='a.c', off=0, **kw):
    e = {'k': k, 'dst': dst, 'dt': 'void *', 'src': src, 'st': st, 'off': off, 'casts': [], 'file': file,
         'line': line, 'fn': ''}
    e.update(kw)
    return e


def unit(functions, edges, decls):
    return {'tu': 'a.c', 'functions': functions, 'edges': edges, 'uses': [], 'int_uses': [], 'calls': [],
            'protos': {}, 'decl_types': {n: {t: 1} for n, t in decls.items()}, 'records': {}, 'typedefs': {}}


def site(function, line, cls='weak_local', target='Foo *', file='a.c', base_decl='local'):
    return {'file': file, 'function': function, 'line': str(line), 'class': cls, 'target': target,
            'operand_type': 'void *', 'base_decl': base_decl}


def run(units, sites, rows):
    g = W.Graph(units)
    return W.census(g, sites, rows, None)


class WeakTypeTest(unittest.TestCase):
    def test_weak(self):
        for t in ('void *', 'u8 *', 'unsigned char *', 's32', 'S_80012345_0 *', 'Rec_D_80016000 *', 'TileView *'):
            self.assertTrue(W.weak_type(t), t)
        for t in ('ActorRecord *', 'struct ObjectPosition *', 'void (*)(int)', 'GameView *'):
            self.assertFalse(W.weak_type(t), t)


class SourceTest(unittest.TestCase):
    def test_local_from_weak_return(self):
        u = unit([fn('f', 'a.c')], [edge('init', 'L:f:p@3', 'R:get_thing', 'void *', 3)], {'L:f:p@3': 'void *'})
        out = run([u], [site('f', 5)], {('a.c', 5): [{'target': 'Foo *', 'operand_type': 'void *', 'base_expr': 'p'}]})
        self.assertEqual((out[0]['source_kind'], out[0]['source_name']), ('weak_return', 'get_thing'))
        self.assertEqual(out[0]['cast_type'], 'Foo*')

    def test_allocator_and_typed_return(self):
        u = unit([fn('f', 'a.c')], [edge('init', 'L:f:p@3', 'R:allocate_node', 'void *', 3),
                                    edge('assign', 'L:f:q@3', 'R:get_actor', 'ActorRecord *', 4)],
                 {'L:f:p@3': 'void *', 'L:f:q@3': 'void *'})
        rows = {('a.c', 5): [{'target': 'Foo *', 'operand_type': 'void *', 'base_expr': 'p'},
                             {'target': 'Foo *', 'operand_type': 'void *', 'base_expr': 'q'}]}
        out = run([u], [site('f', 5), site('f', 5)], rows)
        self.assertEqual(out[0]['source_kind'], 'allocator_result')
        self.assertEqual(out[1]['source_kind'], 'typed_source')

    def test_latest_assignment_wins_and_walk_skipped(self):
        u = unit([fn('f', 'a.c')], [edge('init', 'L:f:p@2', 'F:Rec.data', 'u8 *', 2),
                                    edge('assign', 'L:f:p@2', 'G:table', 'u8 *', 6),
                                    edge('assign', 'L:f:p@2', 'L:f:p@2', 'u8 *', 7, off=4)],
                 {'L:f:p@2': 'u8 *'})
        rows = {('a.c', 4): [{'target': 'Foo *', 'operand_type': 'u8 *', 'base_expr': 'p'}],
                ('a.c', 9): [{'target': 'Foo *', 'operand_type': 'u8 *', 'base_expr': 'p'}]}
        out = run([u], [site('f', 4), site('f', 9)], rows)
        self.assertEqual((out[0]['source_kind'], out[0]['source_name']), ('untyped_member', 'Rec.data'))
        self.assertEqual((out[1]['source_kind'], out[1]['source_name']), ('table_or_global', 'table'))

    def test_member_array_address(self):
        u = unit([fn('f', 'a.c')], [edge('init', 'L:f:p@2', '&F:Menu.panel[]', 'unsigned char *', 2)],
                 {'L:f:p@2': 'u8 *'})
        out = run([u], [site('f', 4)], {('a.c', 4): [{'target': 'Foo *', 'operand_type': 'u8 *', 'base_expr': 'p'}]})
        self.assertEqual((out[0]['source_kind'], out[0]['source_name']), ('untyped_member', 'Menu.panel'))

    def test_address_arithmetic(self):
        u = unit([fn('f', 'a.c')], [edge('init', 'L:f:p@2', 'P:f#0', 'void *', 2, off=0x20)], {'L:f:p@2': 'void *'})
        out = run([u], [site('f', 4)], {('a.c', 4): [{'target': 'Foo *', 'operand_type': 'void *', 'base_expr': 'p'}]})
        self.assertEqual(out[0]['source_kind'], 'address_arithmetic')

    def test_param_callers_holder_recursion(self):
        callee = unit([fn('g', 'b.c', ['obj'])], [], {'P:g#0': 'void *'})
        caller = unit([fn('h', 'c.c'), fn('k', 'c.c')],
                      [edge('init', 'L:h:x@2', 'R:find_obj', 'void *', 2, file='c.c'),
                       edge('arg', 'P:g#0', 'L:h:x@2', 'void *', 3, file='c.c'),
                       edge('init', 'L:k:y@2', 'F:Rec.y', 'void *', 12, file='c.c'),
                       edge('arg', 'P:g#0', 'L:k:y@2', 'void *', 13, file='c.c'),
                       edge('init', 'L:k:z@2', 'R:find_obj', 'void *', 14, file='c.c'),
                       edge('arg', 'P:g#0', 'L:k:z@2', 'void *', 15, file='c.c')],
                      {'L:h:x@2': 'void *', 'L:k:y@2': 'void *', 'L:k:z@2': 'void *'})
        out = run([callee, caller], [site('g', 5, cls='weak_parameter', file='b.c', base_decl='param')],
                  {('b.c', 5): [{'target': 'Foo *', 'operand_type': 'void *', 'base_expr': 'obj'}]})
        r = out[0]
        self.assertEqual((r['source_kind'], r['source_name']), ('weak_return', 'find_obj'))
        self.assertIn('untyped_member:Rec.y=1', r['split'])

    def test_param_typed_callers_and_no_caller(self):
        callee = unit([fn('g', 'b.c', ['obj']), fn('cb', 'b.c', ['obj']), fn('lone', 'b.c', ['obj'])],
                      [edge('arg', 'P:g#0', 'L:h:a@2', 'ActorRecord *', 3, file='c.c'),
                       edge('assign', 'F:Slot.fn', 'FN:cb', 'void (*)(void *)', 9, file='b.c')],
                      {'P:g#0': 'void *', 'L:h:a@2': 'ActorRecord *', 'P:cb#0': 'void *', 'P:lone#0': 'void *'})
        rows = {('b.c', 5): [{'target': 'Foo *', 'operand_type': 'void *', 'base_expr': 'obj'}] * 3}
        sites = [site(f, 5, cls='weak_parameter', file='b.c', base_decl='param') for f in ('g', 'cb', 'lone')]
        out = run([callee], sites, rows)
        self.assertEqual([r['source_kind'] for r in out], ['typed_source', 'callback_slot', 'no_source'])
        self.assertEqual(out[1]['source_name'], 'Slot.fn')

    def test_later_assignment_does_not_reach(self):
        u = unit([fn('f', 'a.c')], [edge('assign', 'L:f:t@2', 'F:Def.kind', 's32', 9)], {'L:f:t@2': 's32'})
        out = run([u], [site('f', 5)], {('a.c', 5): [{'target': 'u8 *', 'operand_type': 's32', 'base_expr': 't'}]})
        self.assertEqual(out[0]['source_kind'], 'no_source')

    def test_small_integer_member_is_not_weak(self):
        self.assertFalse(W.weak_type('unsigned char'))
        self.assertFalse(W.weak_type('short'))
        self.assertTrue(W.weak_type('unsigned char *'))
        self.assertTrue(W.weak_type('u32'))

    def test_rank_groups_and_agreement(self):
        rows = [{'source_kind': 'weak_return', 'source_name': 'f', 'cast_type': 'Foo*', 'file': 'a.c',
                 'function': 'x', 'variable': 'v', 'source_type': 'void *'}] * 4 + \
               [{'source_kind': 'weak_return', 'source_name': 'f', 'cast_type': 'u8*', 'file': 'a.c',
                 'function': 'y', 'variable': 'w', 'source_type': 'void *'},
                {'source_kind': 'typed_source', 'source_name': 'R:g', 'cast_type': 'Bar*', 'file': 'b.c',
                 'function': 'z', 'variable': 'u', 'source_type': 'Bar *'}] * 1
        r = W.rank(rows)
        self.assertEqual(r[0]['source_name'], 'f')
        self.assertEqual(r[0]['casts'], 5)
        self.assertEqual(r[0]['cast_types_agree'], 'Foo* (4 of 4)')
        self.assertEqual(r[0]['variables'], 2)
        self.assertEqual(r[-1]['upstream'], 'no')


if __name__ == '__main__':
    unittest.main()
