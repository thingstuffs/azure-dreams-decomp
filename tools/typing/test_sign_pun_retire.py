#!/usr/bin/env python3
"""Unit tests for tools/typing/sign_pun_retire.py."""
from __future__ import annotations

import json
from pathlib import Path
import sys
import tempfile
import unittest

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE.parent), str(HERE)]

import sign_pun_retire as SPR
import sign_trial as ST


class SignPunRetireTest(unittest.TestCase):
    def test_member_scalar_pair(self):
        self.assertEqual(
            SPR.member_scalar_pair([{'name': 's', 'type': 's16'}, {'name': 'u', 'type': 'u16'}]),
            ('s16', 'u16', {'s': 's16', 'u': 'u16'}),
        )
        # Bad-label union (swapped s/u types)
        self.assertEqual(
            SPR.member_scalar_pair([{'name': 's', 'type': 'u16'}, {'name': 'u', 'type': 's16'}]),
            ('s16', 'u16', {'s': 'u16', 'u': 's16'}),
        )
        # 3-member same-width scalar union
        self.assertEqual(
            SPR.member_scalar_pair([{'name': 's', 'type': 's16'}, {'name': 'u', 'type': 'u16'}, {'name': 'p', 'type': 'u16'}]),
            ('s16', 'u16', {'s': 's16', 'u': 'u16', 'p': 'u16'}),
        )
        # Width mismatch is rejected
        self.assertIsNone(
            SPR.member_scalar_pair([{'name': 'b', 'type': 'u8'}, {'name': 'h', 'type': 'u16'}])
        )

    def test_replace_inline_union_decl(self):
        header = (
            'typedef struct Foo {\n'
            '    s32 id;\n'
            '    union { s16 s; u16 u; } state; /* comment */\n'
            '} Foo;\n'
        )
        out = SPR.replace_union_decl(header, 'Foo', 'state', 'u16')
        self.assertIn('    u16 state; /* comment */\n', out)
        self.assertNotIn('union', out)

    def test_multi_declarator_found_and_replaced(self):
        header = 'typedef struct Tile { union { s8 s; u8 u; } x, y; } Tile;\n'
        loc = SPR.find_inline_union_decl(header, 'Tile', 'x')
        self.assertIsNotNone(loc)
        self.assertEqual(loc[2], ['x', 'y'])
        out = SPR.replace_union_decl(header, 'Tile', 'x', {'x': 's8', 'y': 'u8'})
        self.assertIn('s8 x; u8 y;', out)

    def test_duplicate_nested_owner_spans(self):
        header = (
            'typedef struct Golem {\n'
            '    union { s32 w; struct { u8 pad[2]; s16 unk_2A; } half; } unk_28;\n'
            '    union { s32 w; struct { u8 pad[2]; union { s16 s; u16 u; } unk_32; } half; } unk_30;\n'
            '} Golem;\n'
        )
        loc = SPR.find_inline_union_decl(header, 'half', 'unk_32')
        self.assertIsNotNone(loc)
        out = SPR.replace_union_decl(header, 'half', 'unk_32', 's16')
        self.assertIn('s16 unk_32;', out)
        self.assertNotIn('union { s16 s; u16 u; }', out)

    def test_multiline_cast_collapsed_to_single_line(self):
        src = 'int f(void *p) {\n    return ((Foo *)\n        p)->state.u < 5;\n}\n'
        sites, unresolved = SPR.find_union_member_accesses(src, 'state', ('s', 'u'), resolver=None)
        self.assertEqual(unresolved, [])
        self.assertEqual(len(sites), 1)
        rewritten, cast_lines = SPR.rewrite_accesses(src, sites, {0}, 'u16')
        self.assertIn('(u16)((Foo *) p)->state < 5;', rewritten)
        self.assertEqual(cast_lines, [(2, 'u16')])

    def test_array_subscript_access(self):
        src = 'int f(Cam *c, int i) {\n    c->delta[i].s = 1;\n    return c->delta[i].u;\n}\n'
        sites, unresolved = SPR.find_union_member_accesses(src, 'delta', ('s', 'u'), resolver=None)
        self.assertEqual(unresolved, [])
        self.assertEqual(len(sites), 2)
        rewritten, cast_lines = SPR.rewrite_accesses(src, sites, {1}, 'u16')
        self.assertIn('c->delta[i] = 1;', rewritten)
        self.assertIn('return (u16)c->delta[i];', rewritten)
        self.assertEqual(cast_lines, [(3, 'u16')])

    def test_typedef_trial_keeps_prior_edits_in_disjoint_consumers(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'include').mkdir()
            (root / 'src').mkdir()
            header = 'include/rec.h'
            (root / header).write_text(
                'typedef union Half { s16 s; u16 u; } Half;\n'
                'typedef struct Rec { Half x; Half y; } Rec;\n')
            users = {'src/x.c': 'x', 'src/y.c': 'y'}
            for rel, field in users.items():
                (root / rel).write_text(
                    f'#include "rec.h"\nint f(Rec *r) {{ return r->{field}.s < 0; }}\n')
            uid = header + '::Half.Half'
            row = dict(id=uid, file=header, owner='Half', path='Half', kind='sign_pun', status='unproven',
                       members=[dict(name='s', type='s16'), dict(name='u', type='u16')])
            original = {rel: (root / rel).read_text() for rel in [header, *users]}

            def compile_users(tus):
                out = {}
                decl = (root / header).read_text()
                for tu in tus:
                    name = users[tu]
                    body = (root / tu).read_text()
                    if (f'Half {name};' in decl) != (f'r->{name}.s' in body):
                        raise ValueError('access and declaration disagree')
                    signed = f'u16 {name};' not in decl or f'(s16)r->{name}' in body
                    out[tu] = {'f': ['lh' if signed else 'lhu']}
                return out

            parents = {header: set(users)}
            result = SPR.settle_union(root, uid, row, {uid: row}, ST.TypeIndex(root), parents,
                                      compile_users, apply_changes=False)
            self.assertEqual(result['status'], 'retired', result)
            self.assertEqual(result['casts_kept'], 0)
            self.assertEqual(result['units'], 2)
            for rel, text in original.items():
                self.assertEqual((root / rel).read_text(), text)

    def test_settle_typedef_union_and_unused_typedef(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'include').mkdir()
            (root / 'src').mkdir()
            (root / 'ledger').mkdir()
            (root / 'include/cam.h').write_text(
                'typedef union CamHalf { s16 s; u16 u; } CamHalf;\n'
                'typedef union DeadHalf { s16 s; u16 u; } DeadHalf;\n'
                'typedef struct Cam {\n'
                '    CamHalf delta[3];\n'
                '    CamHalf timer;\n'
                '} Cam;\n'
            )
            (root / 'src/cam.c').write_text(
                '#include "cam.h"\n'
                'int f(Cam *c, int i) {\n'
                '    c->delta[i].s = -1;\n'
                '    return (c->delta[i].s < 0) + (c->timer.u < 5);\n'
                '}\n'
            )
            uid = 'include/cam.h::CamHalf.CamHalf'
            row = {
                'id': uid, 'file': 'include/cam.h', 'owner': 'CamHalf', 'path': 'CamHalf',
                'kind': 'sign_pun', 'status': 'unproven',
                'members': [{'name': 's', 'type': 's16'}, {'name': 'u', 'type': 'u16'}],
                'loads': {'s': {}, 'u': {}}, 'retired_to_cast': [], 'evidence': 'old',
            }
            dead_uid = 'include/cam.h::DeadHalf.DeadHalf'
            dead_row = dict(row, id=dead_uid, owner='DeadHalf', path='DeadHalf')

            def fake_compiler(tus):
                out = {}
                for tu in tus:
                    h = (root / 'include/cam.h').read_text()
                    c = (root / tu).read_text()
                    d_ok = ('c->delta[i].s < 0' in c) or ('s16 delta[3];' in h) or ('(s16)c->delta[i]' in c)
                    t_ok = ('c->timer.u < 5' in c) or ('u16 timer;' in h) or ('(u16)c->timer' in c)
                    out[tu] = {'f': [f'{d_ok}:{t_ok}']}
                return out

            ti = ST.TypeIndex(root)
            parents = {'include/cam.h': {'src/cam.c'}}
            res = SPR.settle_union(root, uid, row, {uid: row}, ti, parents, fake_compiler, apply_changes=True)
            self.assertEqual(res['status'], 'retired')
            self.assertEqual(res['casts_kept'], 0)
            h_after = (root / 'include/cam.h').read_text()
            self.assertNotIn('CamHalf', h_after)
            self.assertIn('s16 delta[3];', h_after)
            self.assertIn('u16 timer;', h_after)

            res2 = SPR.settle_union(root, dead_uid, dead_row, {dead_uid: dead_row}, ti, parents, fake_compiler, apply_changes=True)
            self.assertEqual(res2['status'], 'retired')
            self.assertNotIn('DeadHalf', (root / 'include/cam.h').read_text())

    def test_access_rewrite_lvalue_and_rvalue(self):
        src = (
            'void f(Foo *p) {\n'
            '    p->state.s = 1;\n'
            '    p->state.u += 2;\n'
            '    if (p->state.u < 5) {\n'
            '        g = p->state.s;\n'
            '    }\n'
            '}\n'
        )
        sites, unresolved = SPR.find_union_member_accesses(src, 'state', ('s', 'u'), resolver=None)
        self.assertEqual(unresolved, [])
        self.assertEqual(len(sites), 4)
        self.assertTrue(sites[0]['is_lvalue'])
        self.assertTrue(sites[1]['is_lvalue'])
        self.assertFalse(sites[2]['is_lvalue'])
        self.assertFalse(sites[3]['is_lvalue'])

        # Place (u16) only on index 2
        rewritten, cast_lines = SPR.rewrite_accesses(src, sites, {2}, 'u16')
        self.assertIn('p->state = 1;', rewritten)
        self.assertIn('p->state += 2;', rewritten)
        self.assertIn('if ((u16)p->state < 5)', rewritten)
        self.assertIn('g = p->state;', rewritten)
        self.assertEqual(cast_lines, [(4, 'u16')])

    def test_settle_union_picks_fewest_casts_and_updates_ledger(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'include').mkdir()
            (root / 'src').mkdir()
            (root / 'ledger').mkdir()
            (root / 'include/foo.h').write_text(
                'typedef struct Foo {\n'
                '    union { s16 s; u16 u; } count;\n'
                '} Foo;\n'
            )
            (root / 'src/foo.c').write_text(
                '#include "foo.h"\n'
                'int f(Foo *p) {\n'
                '    p->count.s = 3;\n'
                '    return p->count.u < 10;\n'
                '}\n'
            )
            uid = 'include/foo.h::Foo.count'
            row = {
                'id': uid,
                'file': 'include/foo.h',
                'owner': 'Foo',
                'path': 'count',
                'kind': 'sign_pun',
                'status': 'unproven',
                'members': [{'name': 's', 'type': 's16'}, {'name': 'u', 'type': 'u16'}],
                'loads': {'s': {}, 'u': {}},
                'retired_to_cast': [],
                'evidence': 'old',
            }
            (root / 'ledger/unions.jsonl').write_text(json.dumps(row, sort_keys=True) + '\n')

            # Fake compiler: unsigned read (`u16 count;` or `(u16)p->count`) compiles identically to baseline
            def fake_compiler(tus):
                out = {}
                for tu in tus:
                    h = (root / 'include/foo.h').read_text()
                    c = (root / tu).read_text()
                    is_unsigned_read = (
                        'p->count.u' in c
                        or ('u16 count;' in h)
                        or ('(u16)p->count' in c)
                    )
                    out[tu] = {'f': ['unsigned_load' if is_unsigned_read else 'signed_load']}
                return out

            ti = ST.TypeIndex(root)
            parents = {'include/foo.h': {'src/foo.c'}}
            res = SPR.settle_union(root, uid, row, {uid: row}, ti, parents, fake_compiler, apply_changes=True)
            self.assertEqual(res['status'], 'retired')
            self.assertEqual(res['chosen'], 'u16')
            self.assertEqual(res['casts_u'], 0)
            self.assertEqual(res['casts_s'], 1)
            self.assertIn('u16 count;', (root / 'include/foo.h').read_text())
            self.assertIn('return p->count < 10;', (root / 'src/foo.c').read_text())

            n = SPR.update_unions_ledger(root / 'ledger/unions.jsonl', {uid: res})
            self.assertEqual(n, 1)
            updated = json.loads((root / 'ledger/unions.jsonl').read_text().strip())
            self.assertEqual(updated['status'], 'retired')
            self.assertEqual(updated['retired_to_cast'], [])

    def test_addr_required_canon(self):
        mem = {'s': 's16', 'u': 'u16'}
        self.assertIsNone(SPR._addr_required_canon([], mem))
        self.assertEqual(SPR._addr_required_canon([('a.c', 10, 's'), ('b.c', 20, 's')], mem), 's16')
        self.assertEqual(SPR._addr_required_canon([('a.c', 10, 'u')], mem), 'u16')
        self.assertEqual(SPR._addr_required_canon([('a.c', 10, 's'), ('b.c', 20, 'u')], mem), 'CONFLICT')

    def test_duplicate_nested_owner_resolves_by_path(self):
        header = (
            'typedef struct Pkt {\n'
            '    union { s32 word; struct { union { u16 u; s16 s; } x; } parts; } xy0;\n'
            '    union { s32 word; struct { union { u16 u; s16 s; } x; } parts; } xy3;\n'
            '} Pkt;\n'
        )
        self.assertEqual(SPR.nested_owner_path(header, 'parts', 'x', 1), 'Pkt.xy0.parts')
        self.assertEqual(SPR.nested_owner_path(header, 'parts', 'x', 2), 'Pkt.xy3.parts')
        one_left = header.replace('struct { union { u16 u; s16 s; } x; } parts; } xy0', 'struct { s16 x; } parts; } xy0')
        rows = {'h::parts.x': {'status': 'retired'}, 'h::parts.x#2': {'status': 'unproven'}}
        self.assertEqual(SPR.live_ordinal('h::parts.x#2', rows), 1)
        self.assertEqual(SPR.nested_owner_path(one_left, 'parts', 'x', 1), 'Pkt.xy3.parts')
        out = SPR.replace_union_decl(header, 'Pkt.xy3.parts', 'x', 's16')
        self.assertIn('xy0;', out)
        self.assertIn('struct { union { u16 u; s16 s; } x; } parts; } xy0;', out)
        self.assertIn('struct { s16 x; } parts; } xy3;', out)
        resolve = SPR._make_resolver(ST.TypeIndex.__new__(ST.TypeIndex), None)
        self.assertIsNone(resolve)

    def test_retired_row_with_union_back_is_settled_again(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'include').mkdir()
            (root / 'include/a.h').write_text('typedef struct A { union { s16 s; u16 u; } f; s16 g; } A;\n')
            row = {'file': 'include/a.h', 'owner': 'A', 'path': 'f', 'status': 'retired'}
            self.assertTrue(SPR.union_in_source(root, 'include/a.h::A.f', row))
            self.assertFalse(SPR.union_in_source(root, 'include/a.h::A.g', dict(row, path='g')))

    def test_padding_drops_the_census_note_but_not_a_behaviour_note(self):
        h = 'typedef struct R {\n    u8 pad_00[0x90];\n    s16 unk_90;   /* read as s16 by 2, u16 by 1 */\n    u8 pad_92[0x2];\n} R;\n'
        self.assertEqual(SPR.pad_field(h, 'R', 'unk_90', 0x90, 2), 'typedef struct R {\n    u8 pad_00[0x94];\n} R;\n')
        with self.assertRaises(ValueError):
            SPR.pad_field(h.replace('read as s16 by 2, u16 by 1', 'countdown; -1 waits'), 'R', 'unk_90', 0x90, 2)
        self.assertIn('pad_00[0x94]', SPR.pad_field(h.replace('read as s16 by 2, u16 by 1', '+0x90'), 'R', 'unk_90', 0x90, 2))

    def test_store_group_unwrapped_only_on_one_line(self):
        src = 'void f(R *e) {\n    e->s = (e->s + 1);\n    e->s = (\n        a | b);\n}\n'
        out = SPR.tidy_store_groups(src, 's', None)
        self.assertIn('e->s = e->s + 1;', out)
        self.assertIn('e->s = (\n        a | b);', out)

    def test_tie_is_held_not_decided(self):
        ok = lambda c: dict(ok=True, casts=c, texts={})
        self.assertEqual(SPR._pick_winner('timer', {}, 's16', 'u16', ok(0), ok(0)), (None, None))
        win, lose = SPR._pick_winner('timer', {}, 's16', 'u16', ok(0), ok(2))
        self.assertEqual(win['casts'], 0)



REPO = HERE.parents[1]
GCC = REPO / 'toolchain/compilers/gcc-2.7.2-cdk/gcc'
TYPES = 'typedef short s16;\ntypedef unsigned short u16;\ntypedef signed char s8;\ntypedef unsigned char u8;\n'


@unittest.skipUnless(GCC.is_file(), 'needs the cross compiler of the tree (toolchain/compilers/gcc-2.7.2-cdk)')
class RealCompilerTest(unittest.TestCase):
    """The trial on small fixtures compiled by the tree's own compiler (no build graph: default cell)."""

    def fixture(self, header, sources, rows):
        td = tempfile.TemporaryDirectory()
        self.addCleanup(td.cleanup)
        root = Path(td.name)
        for d in ('include', 'src', 'ledger'):
            (root / d).mkdir()
        (root / 'include/rec.h').write_text(TYPES + header)
        for name, text in sources.items():
            (root / 'src' / name).write_text('#include "rec.h"\n' + text)
        (root / 'ledger/unions.jsonl').write_text(''.join(json.dumps(r, sort_keys=True) + '\n' for r in rows))
        return root

    @staticmethod
    def row(owner, path, members=(('s', 's16'), ('u', 'u16')), file='include/rec.h'):
        return {'id': f'{file}::{owner}.{path}', 'file': file, 'owner': owner, 'path': path, 'kind': 'sign_pun',
                'status': 'unproven', 'members': [{'name': n, 'type': ty} for n, ty in members],
                'retired_to_cast': [], 'evidence': 'old'}

    def settle(self, root, row, decisions=None, resettle=False):
        from layout_dependencies import include_parents
        parents = include_parents(root)
        ti = SPR.AliasTypeIndex(root, parents)
        comp = SPR.Compiler(root, jobs=2, build_root=REPO)
        if resettle:
            return SPR.resettle_retired(root, row['id'], row, ti, parents, comp, True, decisions or {})
        return SPR.settle_union(root, row['id'], row, {row['id']: row}, ti, parents, comp, True, decisions or {})

    def test_identity_cast_is_stripped_and_counted(self):
        # (s16) on the .u member is the signed reading: s16 needs no cast, u16 needs it back
        root = self.fixture(
            'typedef struct Rec {\n    int pad;\n    union { s16 s; u16 u; } angle; /* accessed as both */\n} Rec;\n',
            {'a.c': 'int f(Rec *p, int v) {\n    if ((s16)p->angle.u < 0) {\n        p->angle.u = v;\n        return 1;\n    }\n    return 0;\n}\n'},
            [])
        res = self.settle(root, self.row('Rec', 'angle'))
        self.assertEqual(res['status'], 'retired', res)
        self.assertEqual(res['chosen'], 's16')
        self.assertEqual((res['casts_s'], res['casts_u']), (0, 1))
        self.assertIn('s16 angle;\n', (root / 'include/rec.h').read_text())     # comment went with the union
        self.assertIn('if (p->angle < 0)', (root / 'src/a.c').read_text())      # identity cast gone
        self.assertIn('1 existing cast(s) stripped', res['evidence'])

    def test_tie_held_then_decided_then_refused(self):
        header = 'typedef struct Rec {\n    int pad;\n    union { s16 s; u16 u; } timer;\n} Rec;\n'
        src = {'a.c': 'void f(Rec *p, int v) {\n    p->timer.s = v;\n    p->timer.u = 0;\n}\n'}
        root = self.fixture(header, src, [])
        row = self.row('Rec', 'timer')
        self.assertEqual(self.settle(root, row)['reason'], 'tie_held')
        self.assertIn('union', (root / 'include/rec.h').read_text())
        res = self.settle(root, row, {row['id']: dict(sign='u16', source='Other.timer u16 (twin)')})
        self.assertEqual((res['status'], res['chosen']), ('retired', 'u16'))
        self.assertIn('tie decided by Other.timer u16 (twin)', res['evidence'])
        # a decision for the sign that needs more casts is refused
        root2 = self.fixture(header.replace('timer', 'angle'),
                             {'a.c': 'int f(Rec *p) {\n    return p->angle.s < 0;\n}\n'}, [])
        res2 = self.settle(root2, self.row('Rec', 'angle'), {'include/rec.h::Rec.angle': dict(sign='u16', source='x')})
        self.assertEqual((res2['status'], res2['reason']), ('held', 'decision_needs_more_casts'))

    def test_unused_field_becomes_merged_padding(self):
        root = self.fixture(
            'typedef struct Rec {\n    u8 pad_00[0x4];\n    union { s16 s; u16 u; } timer;\n    u8 pad_06[0x2];\n'
            '    int used;\n} Rec;\n',
            {'a.c': 'int f(Rec *p) {\n    return p->used;\n}\n'}, [])
        res = self.settle(root, self.row('Rec', 'timer'))
        self.assertEqual((res['status'], res['chosen']), ('retired', 'padding'), res)
        self.assertIn('    u8 pad_00[0x8];\n    int used;', (root / 'include/rec.h').read_text())

    def test_alias_spelling_and_same_sign_union(self):
        # the store goes through a typedef alias declared in the unit; both members unsigned: no signed default
        root = self.fixture(
            'typedef struct Rec {\n    int pad;\n    union { u16 a; u16 b; } saved;\n} Rec;\n',
            {'a.c': 'typedef Rec Work;\nint f(Work *w, int v) {\n    int r = w->saved.b >> 4;\n    w->saved.a = v;\n    return r;\n}\n'}, [])
        res = self.settle(root, self.row('Rec', 'saved', (('a', 'u16'), ('b', 'u16'))))
        self.assertEqual(res['status'], 'retired', res)
        self.assertEqual(res['chosen'], 'u16')
        self.assertEqual(res['casts_kept'], 0)
        text = (root / 'src/a.c').read_text()
        self.assertIn('w->saved = v;', text)
        self.assertIn('int r = w->saved >> 4;', text)

    def test_unresolved_base_is_refused(self):
        root = self.fixture(
            'typedef struct Rec {\n    int pad;\n    union { s16 s; u16 u; } timer;\n} Rec;\nextern void *lookup(void);\n',
            {'a.c': '#define REC(x) ((x))\nint f(void) {\n    return REC(lookup())->timer.s;\n}\n'}, [])
        res = self.settle(root, self.row('Rec', 'timer'))
        self.assertEqual((res['status'], res['reason']), ('held', 'unresolved_base'), res)
        self.assertIn('union', (root / 'include/rec.h').read_text())

    def test_resettle_flips_by_decision_and_drops_identity_casts(self):
        root = self.fixture(
            'typedef struct Rec {\n    int pad;\n    u16 timer;   /* accessed as both */\n    u16 angle;\n} Rec;\n',
            {'a.c': 'void f(Rec *p, int v) {\n    p->timer = (u16)v;\n}\n'
                    'int g(Rec *p) {\n    return (s16)p->angle < 0;\n}\n'}, [])
        row = dict(self.row('Rec', 'timer'), status='retired')
        res = self.settle(root, row, {row['id']: dict(sign='s16', source='Actor.timer short')}, resettle=True)
        self.assertEqual((res['status'], res['chosen']), ('flipped', 's16'), res)
        text = (root / 'src/a.c').read_text()
        self.assertIn('p->timer = v;', text)                     # the stored-value cast was a no-op
        self.assertIn('s16 timer;\n', (root / 'include/rec.h').read_text())
        row2 = dict(self.row('Rec', 'angle'), status='retired')
        res2 = self.settle(root, row2, resettle=True)
        self.assertEqual((res2['status'], res2['chosen']), ('flipped', 's16'), res2)
        self.assertIn('return p->angle < 0;', (root / 'src/a.c').read_text())


if __name__ == '__main__':
    unittest.main()
