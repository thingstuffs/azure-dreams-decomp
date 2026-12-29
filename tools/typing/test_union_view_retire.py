#!/usr/bin/env python3
"""Unit tests for tools/typing/union_view_retire.py (the compile tests use the tree's cross compiler)."""
from __future__ import annotations

import json
from pathlib import Path
import sys
import tempfile
import unittest

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE.parent), str(HERE)]

import union_view_retire as UVR
import sign_pun_retire as SPR

REPO = HERE.parents[1]
GCC = REPO / 'toolchain/compilers/gcc-2.7.2-cdk/gcc'
TYPES = ('typedef short s16;\ntypedef unsigned short u16;\ntypedef signed char s8;\ntypedef unsigned char u8;\n'
         'typedef int s32;\ntypedef unsigned int u32;\n')


class LayoutTest(unittest.TestCase):
    def test_members_and_leaves(self):
        text = 'union { struct { s32 v; } at00; struct { u8 pad[0x2]; s16 v; } at02; u16 h[2]; } f;'
        members, _ = UVR.union_members(text, 0, len(text))
        self.assertEqual([m['name'] for m in members], ['at00', 'at02', 'h'])
        self.assertEqual(members[1]['size'], 4)
        self.assertEqual([(l['name'], l['offset'], l['pad']) for l in members[1]['leaves']],
                         [('pad', 0, True), ('v', 2, False)])
        self.assertEqual(members[2]['size'], 4)
        self.assertEqual(UVR.union_size(members), 4)

    def test_kind_clash(self):
        leaf = lambda ty, dims=(): dict(type=ty, dims=list(dims), fnptr=False)
        self.assertIsNone(UVR.kind_clash(leaf('s32'), leaf('u32')))
        self.assertIn('pointer', UVR.kind_clash(leaf('s32'), leaf('void *')))
        self.assertIsNotNone(UVR.kind_clash(leaf('u8 *'), leaf('void *')))    # a void * view never folds
        self.assertIsNotNone(UVR.kind_clash(leaf('void *'), leaf('u8 *')))
        self.assertIsNotNone(UVR.kind_clash(leaf('u8', [4]), leaf('u8', [2])))

    def test_hold_keeps_earlier_reviewed_evidence(self):
        held = 'Held (claimed): the file is under another open change, not trialled.'
        self.assertEqual(UVR.with_prior(held, UVR.STANDARD_EVIDENCE[0]), held)
        self.assertEqual(UVR.with_prior(held, 'No spelled member access found for x; inspect.'), held)
        review = 'UNION: pairs is copied whole by the initializer'
        self.assertEqual(UVR.with_prior(held, review), held + ' Earlier evidence: ' + review)
        tail = UVR.STANDARD_EVIDENCE[0] + ' ACCURACY 136 byte evidence: a store at +0x92.'
        self.assertTrue(UVR.with_prior(held, tail).endswith('Earlier evidence: ACCURACY 136 byte evidence: a store at +0x92.'))
        self.assertEqual(UVR.with_prior(held, held), held)

    def test_multi_declarator_wrapper_and_named_member(self):
        text = 'union { s32 word; struct { u8 r, g, b, code; } c; struct { u8 addr[3], length; } t; } f;'
        members, _ = UVR.union_members(text, 0, len(text))
        self.assertEqual([(l['name'], l['offset']) for l in members[1]['leaves']],
                         [('r', 0), ('g', 1), ('b', 2), ('code', 3)])
        self.assertEqual([(l['name'], l['offset'], l['dims']) for l in members[2]['leaves']],
                         [('addr', 0, [3]), ('length', 3, [])])

        class Named(UVR.NamedTypes):
            def __init__(self, texts):
                self.defs = {}
                for t in texts:
                    self._scan(t)
                self._cache = {}
        named = Named(['typedef struct Pair { s16 x; s16 y; } Pair;\ntypedef void (*Fn)(void);\n'])
        text = 'union { s32 word; Pair pair; Fn fn; } f;'
        members, _ = UVR.union_members(text, 0, len(text), named)
        self.assertEqual([(l['name'], l['offset']) for l in members[1]['leaves']], [('x', 0), ('y', 2)])
        self.assertTrue(members[1]['wrapper'])
        self.assertEqual(members[2]['size'], 4)

    def test_local_union_declaration_and_sites(self):
        text = ('void f(void) {\n    union { s32 value; void *pointer; } st, other;\n'
                '    st.value = 1;\n    g(other.pointer);\n    x.st.value = 2;\n}\n')
        got = UVR.find_local_union_decl(text, 'other')
        self.assertIsNotNone(got)
        start, end, names, scope = got
        self.assertEqual(names, ['st', 'other'])
        sites = UVR.variable_sites(text, names, ['value', 'pointer'], scope, after=end)
        self.assertEqual([(s['field'], s['member']) for s in sites], [('st', 'value'), ('other', 'pointer')])

    def test_replace_type_word_spacing_and_scalar_initialiser(self):
        text = 'void * keep;\nSlot slot = { fn };\nSlot *p;\nx.Slot = 1;\n'
        got = UVR.replace_type_word(text, 'Slot', None, 'void *')
        self.assertEqual(got, 'void * keep;\nvoid *slot = fn;\nvoid **p;\nx.Slot = 1;\n')

    def test_split_raw_keeps_comments(self):
        raw = ' s32 a; /* x */ struct { u8 b; } c; '
        self.assertEqual([p.strip() for p in UVR.split_raw(raw)], ['s32 a', '/* x */ struct { u8 b; } c'])


@unittest.skipUnless(GCC.is_file(), 'needs the cross compiler of the tree (toolchain/compilers/gcc-2.7.2-cdk)')
class TrialTest(unittest.TestCase):
    def fixture(self, header, sources):
        td = tempfile.TemporaryDirectory()
        self.addCleanup(td.cleanup)
        root = Path(td.name)
        for d in ('include', 'src', 'ledger'):
            (root / d).mkdir()
        (root / 'include/rec.h').write_text(TYPES + header)
        for name, text in sources.items():
            (root / 'src' / name).write_text('#include "rec.h"\n' + text)
        return root

    @staticmethod
    def row(owner, path, file='include/rec.h'):
        return {'id': f'{file}::{owner}.{path}', 'file': file, 'owner': owner, 'path': path, 'kind': 'packed',
                'status': 'retire_candidate', 'members': [], 'retired_to_cast': [], 'evidence': 'old'}

    def run_mode(self, root, row, mode):
        from layout_dependencies import include_parents
        parents = include_parents(root)
        trial = UVR.Trial(root, SPR.Compiler(root, jobs=2, build_root=REPO), SPR.AliasTypeIndex(root, parents), parents)
        loc = UVR.Loc(root, row, {row['id']: row})
        self.assertTrue(loc.found)
        res = (UVR.run_unused if mode == 'unused' else UVR.run_view)(trial, row, loc)
        for rel, txt in res.get('texts', {}).items():
            (root / rel).write_text(txt)
        return res

    def test_one_used_wrapper_member_becomes_the_field(self):
        root = self.fixture(
            'typedef struct Rec {\n    s32 a;\n    union { struct { s32 v; } at00; struct { u8 pad[0x2]; s16 v; } at02; } unk_04;   /* overlapping accesses */\n} Rec;\n',
            {'a.c': 'int f(Rec *p) {\n    return p->unk_04.at02.v + 1;\n}\n'})
        res = self.run_mode(root, self.row('Rec', 'unk_04'), 'unused')
        self.assertEqual(res['status'], 'retired', res)
        header = (root / 'include/rec.h').read_text()
        self.assertIn('u8 pad_04[0x2]; s16 unk_06;', header)
        self.assertNotIn('overlapping', header)
        self.assertIn('return p->unk_06 + 1;', (root / 'src/a.c').read_text())

    def test_no_member_used_is_padding(self):
        root = self.fixture(
            'typedef struct Rec {\n    s32 a;\n    union { s32 w; u16 h; } unk_04;\n    s32 b;\n} Rec;\n',
            {'a.c': 'int f(Rec *p) {\n    return p->b;\n}\n'})
        res = self.run_mode(root, self.row('Rec', 'unk_04'), 'unused')
        self.assertEqual((res['status'], res['how']), ('retired', 'padding'), res)
        self.assertIn('u8 pad_04[0x4];', (root / 'include/rec.h').read_text())

    def test_several_used_drops_only_the_unused(self):
        root = self.fixture(
            'typedef struct Rec {\n    union { s32 w; u16 h; u8 b; } unk_00;\n} Rec;\n',
            {'a.c': 'int f(Rec *p) {\n    p->unk_00.w = 0;\n    return p->unk_00.h;\n}\n'})
        res = self.run_mode(root, self.row('Rec', 'unk_00'), 'unused')
        self.assertEqual(res['status'], 'reduced', res)
        self.assertIn('union { s32 w; u16 h; } unk_00;', (root / 'include/rec.h').read_text())

    def test_view_trial_same_bytes_other_member_is_one_field(self):
        # both members are the low halfword at +0: one declaration spells both
        root = self.fixture(
            'typedef struct Rec {\n    union { struct { s16 v; } at00; struct { s16 v; } lo; } unk_00;\n} Rec;\n',
            {'a.c': 'int f(Rec *p) {\n    p->unk_00.lo.v = 3;\n    return p->unk_00.at00.v;\n}\n'})
        res = self.run_mode(root, self.row('Rec', 'unk_00'), 'view')
        self.assertEqual(res['status'], 'retired', res)
        self.assertIn('p->unk_00 = 3;', (root / 'src/a.c').read_text())
        self.assertIn('return p->unk_00;', (root / 'src/a.c').read_text())

    def test_view_trial_records_both_views_needed(self):
        # a store into the high half and a whole-word add: no single declaration spells both
        root = self.fixture(
            'typedef struct Rec {\n    union { struct { s32 v; } at00; struct { u8 pad[0x2]; s16 v; } at02; } x;\n} Rec;\n',
            {'a.c': 'void f(Rec *p, int d) {\n    p->x.at00.v += d;\n    p->x.at02.v = 0;\n}\n'})
        res = self.run_mode(root, self.row('Rec', 'x'), 'view')
        self.assertEqual(res['status'], 'held', res)
        self.assertEqual(res['reason'], 'no_single_view_spelling')
        self.assertIn('at02.v store', res['detail'])
        self.assertIn('union', (root / 'include/rec.h').read_text())


    def trial_of(self, root):
        from layout_dependencies import include_parents
        parents = include_parents(root)
        return UVR.Trial(root, SPR.Compiler(root, jobs=2, build_root=REPO), SPR.AliasTypeIndex(root, parents),
                         parents), parents

    def test_multi_declarator_member_compiled(self):
        # only the byte struct (four declarators on one line) is used: the field becomes that struct
        root = self.fixture(
            'typedef struct Rec {\n    union { s32 word; struct { u8 r, g, b, code; } c; } col;\n} Rec;\n',
            {'a.c': 'int f(Rec *p) {\n    p->col.c.g = 4;\n    return p->col.c.code;\n}\n'})
        res = self.run_mode(root, self.row('Rec', 'col'), 'unused')
        self.assertEqual(res['status'], 'retired', res)
        self.assertIn('struct { u8 r, g, b, code; } col;', (root / 'include/rec.h').read_text())
        self.assertIn('p->col.g = 4;', (root / 'src/a.c').read_text())

    def test_named_record_member_compiled(self):
        # a member of a named record type lays out through its typedef; used alone, the field is that type
        root = self.fixture(
            'typedef struct Pair { s16 x; s16 y; } Pair;\n'
            'typedef struct Rec {\n    union { s32 word; Pair pair; } at;\n} Rec;\n',
            {'a.c': 'int f(Rec *p) {\n    p->at.pair.x = 1;\n    return p->at.pair.y;\n}\n'})
        from layout_dependencies import include_parents
        parents = include_parents(root)
        trial = UVR.Trial(root, SPR.Compiler(root, jobs=2, build_root=REPO), SPR.AliasTypeIndex(root, parents), parents)
        row = self.row('Rec', 'at')
        loc = UVR.Loc(root, row, {row['id']: row}, UVR.NamedTypes(root))
        self.assertEqual([l['name'] for l in loc.members[1]['leaves']], ['x', 'y'])
        res = UVR.run_unused(trial, row, loc)
        self.assertEqual(res['status'], 'retired', res)
        for rel, txt in res['texts'].items():
            (root / rel).write_text(txt)
        self.assertIn('Pair at;', (root / 'include/rec.h').read_text())
        self.assertIn('p->at.x = 1;', (root / 'src/a.c').read_text())

    def test_typedef_one_view_over_its_instances(self):
        # a typedef union whose two members are the same word: every instance spells one scalar type
        root = self.fixture(
            'typedef union Word { s32 value; s32 raw; } Word;\ntypedef struct Rec { Word w; } Rec;\n',
            {'a.c': 'int f(Rec *p, Word *q) {\n    Word local;\n    local.raw = p->w.value;\n'
                    '    return local.value + q->raw;\n}\n'})
        row = {'id': 'include/rec.h::Word.Word', 'file': 'include/rec.h', 'owner': 'Word', 'path': 'Word',
               'kind': 'sign_pun', 'status': 'unproven', 'members': [], 'retired_to_cast': [], 'evidence': ''}
        res = self.run_mode(root, row, 'view')
        self.assertEqual(res['status'], 'retired', res)
        src, header = (root / 'src/a.c').read_text(), (root / 'include/rec.h').read_text()
        self.assertNotIn('union', header)
        self.assertIn('s32 w;', header)
        self.assertIn('local = p->w;', src)
        self.assertIn('return local + (*q);', src)

    def test_unused_typedef_is_deleted(self):
        root = self.fixture('typedef union Spare { s32 a; u16 b; } Spare;\ntypedef struct Rec { s32 x; } Rec;\n',
                            {'a.c': 'int f(Rec *p) {\n    return p->x;\n}\n'})
        row = {'id': 'include/rec.h::Spare.Spare', 'file': 'include/rec.h', 'owner': 'Spare', 'path': 'Spare',
               'kind': 'width_view', 'status': 'unproven', 'members': [], 'retired_to_cast': [], 'evidence': ''}
        res = self.run_mode(root, row, 'view')
        self.assertEqual((res['status'], res['how']), ('retired', 'unused typedef'), res)
        self.assertNotIn('Spare', (root / 'include/rec.h').read_text())

    def test_typedef_union_with_distinct_tag_and_alias(self):
        for basis in ('member_suffix_upper_bound', 'declared_object_lexical'):
            root = self.fixture(
                'typedef union StoredWord { s32 value; s32 raw; } Word;\n',
                {'a.c': 's32 f(Word *p, union StoredWord *q) { return p->value + q->raw; }\n'},
            )
            row = self.row('StoredWord', 'Word')
            row['count_basis'] = basis
            res = self.run_mode(root, row, 'view')
            self.assertEqual(res['status'], 'retired', res)
            self.assertNotIn('union', (root / 'include/rec.h').read_text())
            self.assertIn('s32 f(s32 *p, s32 *q) { return (*p) + (*q); }', (root / 'src/a.c').read_text())

    def test_local_union_one_view(self):
        root = self.fixture('', {'a.c': 'int g(int);\nint f(int k) {\n    union { s32 value; u32 bits; } st;\n'
                                        '    st.value = k;\n    st.bits += 3;\n    return g(st.value);\n}\n'})
        row = {'id': 'src/a.c::st.st', 'file': 'src/a.c', 'owner': 'st', 'path': 'st', 'kind': 'sign_pun',
               'status': 'unproven', 'members': [], 'retired_to_cast': [], 'evidence': ''}
        res = self.run_mode(root, row, 'view')
        self.assertEqual(res['status'], 'retired', res)
        src = (root / 'src/a.c').read_text()
        self.assertIn('s32 st;', src)
        self.assertIn('st += 3;', src)

    def test_fold_into_shared_type(self):
        root = self.fixture(
            'typedef struct Rec {\n    s32 a;\n    union { s32 word; struct { u8 pad[0x2]; s16 v; } at02; } pos;\n} Rec;\n'
            'typedef union Copy { struct { u16 lo; s16 hi; } half; s32 whole; } Copy;\n'
            'typedef struct Other { Copy c; } Other;\n',
            {'a.c': 'int f(Rec *p, Other *o, int d) {\n    p->pos.word += d;\n    o->c.whole = d;\n'
                    '    return p->pos.at02.v + o->c.half.hi;\n}\n'})
        (root / 'include/shared').mkdir()
        (root / 'include/shared/fix.h').write_text(
            'typedef union Fixed {\n    int v;\n    struct { unsigned short frac; short i; } w;\n'
            '    struct { unsigned short fraction; unsigned short integer; } unsigned_parts;\n} Fixed;\n')
        trial, parents = self.trial_of(root)
        shared = UVR.SharedType(root, 'include/shared/fix.h::Fixed')
        visible = SPR.closure_of(root, shared.rel, parents)
        for rid in ('include/rec.h::Rec.pos', 'include/rec.h::Copy.Copy'):
            owner, path = rid.split('::')[1].split('.')
            row = {'id': rid, 'file': 'include/rec.h', 'owner': owner, 'path': path, 'kind': 'packed',
                   'status': 'unproven', 'members': [], 'retired_to_cast': [], 'evidence': ''}
            loc = UVR.Loc(root, row, {rid: row})
            res = UVR.run_fold(trial, row, loc, shared, visible)
            self.assertEqual(res['status'], 'retired', res)
            self.assertIn('folded_into Fixed', res['evidence'])
            for rel, txt in res['texts'].items():
                (root / rel).write_text(txt)
            trial.type_index.add((root / 'include/rec.h').read_text(), (root / 'include/rec.h').as_posix())
            visible = SPR.closure_of(root, shared.rel, parents)
        header, src = (root / 'include/rec.h').read_text(), (root / 'src/a.c').read_text()
        self.assertIn('#include "shared/fix.h"', header)
        self.assertIn('Fixed pos;', header)
        self.assertIn('Fixed c;', header)
        self.assertNotIn('union', header)
        self.assertIn('p->pos.v += d;', src)
        self.assertIn('o->c.v = d;', src)
        self.assertIn('return p->pos.w.i + o->c.w.i;', src)

    def test_ptr_int_integer_only_holds_cast_pointers(self):
        root = self.fixture(
            'typedef struct Node { s32 n; } Node;\n'
            'typedef struct Rec {\n    union { Node *pointer; s32 value; } link;\n} Rec;\n',
            {'a.c': 'int f(Rec *p, Node *n) {\n    p->link.value = (s32)n;\n    if (p->link.value == 0) {\n'
                    '        return 0;\n    }\n    return ((Node *)p->link.value)->n + p->link.pointer->n;\n}\n'})
        trial, parents = self.trial_of(root)
        row = self.row('Rec', 'link')
        res = UVR.run_ptr_int(trial, row, UVR.Loc(root, row, {row['id']: row}))
        self.assertEqual(res['status'], 'retired', res)
        self.assertEqual(res['casts_removed'], 2)
        for rel, txt in res['texts'].items():
            (root / rel).write_text(txt)
        src = (root / 'src/a.c').read_text()
        self.assertIn('Node *link;', (root / 'include/rec.h').read_text())
        self.assertIn('p->link = n;', src)
        self.assertIn('if (p->link == 0)', src)
        self.assertIn('return (p->link)->n + p->link->n;', src)

    def test_ptr_int_real_integer_is_two_objects(self):
        root = self.fixture(
            'typedef struct Node { s32 n; } Node;\n'
            'typedef struct Rec {\n    union { Node *pointer; s32 value; } link;\n} Rec;\n',
            {'a.c': 'int f(Rec *p) {\n    p->link.value = 0x400;\n    return p->link.pointer->n;\n}\n'})
        trial, parents = self.trial_of(root)
        row = self.row('Rec', 'link')
        res = UVR.run_ptr_int(trial, row, UVR.Loc(root, row, {row['id']: row}))
        self.assertEqual((res['status'], res['reason']), ('held', 'two_objects'), res)
        self.assertIn('stores 0x400', res['detail'])

    def test_view_value_cast_reads_the_low_half(self):
        # an integer word whose low half is read alone: one declared integer, the half read as a (u16) value cast
        root = self.fixture(
            'typedef struct Rec {\n    union { s32 s32; u16 u16; } unk_00;   /* accessed as both */\n} Rec;\n',
            {'a.c': 'int f(Rec *p, int d) {\n    p->unk_00.s32 = d;\n    return p->unk_00.u16 + p->unk_00.s32;\n}\n'})
        UVR.VALUE_CAST = True
        self.addCleanup(setattr, UVR, 'VALUE_CAST', False)
        res = self.run_mode(root, self.row('Rec', 'unk_00'), 'view')
        self.assertEqual(res['status'], 'retired', res)
        self.assertEqual(res['casts'], ['src/a.c:4 (u16) value cast of unk_00'])
        self.assertIn('s32 unk_00;', (root / 'include/rec.h').read_text())
        self.assertIn('return (u16) p->unk_00 + p->unk_00;', (root / 'src/a.c').read_text())

    def test_view_value_cast_off_and_store_refuse(self):
        root = self.fixture(
            'typedef struct Rec {\n    union { s32 s32; u16 u16; } unk_00;\n} Rec;\n',
            {'a.c': 'int f(Rec *p, int d) {\n    p->unk_00.u16 = d;\n    return p->unk_00.s32;\n}\n'})
        UVR.VALUE_CAST = True
        self.addCleanup(setattr, UVR, 'VALUE_CAST', False)
        res = self.run_mode(root, self.row('Rec', 'unk_00'), 'view')
        self.assertEqual(res['status'], 'held', res)          # a store into the half has no value-cast spelling
        self.assertIn('union', (root / 'include/rec.h').read_text())


    def scalar(self, members, body, name='x', extra=''):
        root = self.fixture(f'typedef struct Rec {{ union {{ {members} }} {name}; }} Rec;\n',
                            {'a.c': f'int f(Rec *p, int v) {{ {body} }}\n' + extra})
        trial, _ = self.trial_of(root)
        row = self.row('Rec', 'x')
        loc = UVR.Loc(root, row, {row['id']: row})
        result = UVR.run_scalar(trial, row, loc)
        self.assertIn('union', (root / 'include/rec.h').read_text())
        self.assertIn(body, (root / 'src/a.c').read_text())
        return result

    def test_low_byte_read_of_unsigned_half(self):
        result = self.scalar('u16 all; u8 low;', 'p->x.all = v; return p->x.low + p->x.all;')
        self.assertEqual(result['status'], 'retired', result)
        self.assertEqual(result['how'], 'scalar u16')
        self.assertIn('return (u8)p->x + p->x;', result['texts']['src/a.c'])
        self.assertEqual(result['casts'], ['src/a.c:2 (u8) value cast of x'])

    def test_width_trial_refuses_partial_store_and_addresses(self):
        for statement in ['p->x.low = v;', '(p->x.low)++;', '++p->x.low;', 'p->x.all += v;',
                          'g(&p->x.low);', 'g(&(p->x.all));', 'g(sizeof(p->x.low));', 'g(&p->x);']:
            with self.subTest(statement=statement):
                result = self.scalar('s16 all; u8 low;', statement + ' return p->x.all;')
                self.assertEqual(result['status'], 'held', result)

    def test_width_trial_does_not_guess(self):
        for members in ['void *ptr; u8 low;', 's32 all; u8 low[4];', 'u16 all; struct { u8 low; } parts;']:
            result = self.scalar(members, 'return 0;')
            self.assertEqual(result['reason'], 'not_scalar_members', result)
        result = self.scalar('s16 all; u8 low;', 'return p->x.all;', extra='int h(void) { return unknown->x.low; }')
        self.assertEqual(result['reason'], 'unresolved_base', result)

    def test_scalar_uses_fewest_casts_and_refuses_sign_ties(self):
        result = self.scalar('s16 s; u16 u; u8 lo;', 'p->x.u = v; return p->x.s;')
        self.assertEqual((result['how'], result['casts']), ('scalar s16', []))
        result = self.scalar('s16 s; u16 u; u8 lo;', 'p->x.u = v; return p->x.lo;')
        self.assertEqual(result['reason'], 'tie_held', result)

    def test_fold_zero_is_not_a_general_sign_conversion(self):
        root = self.fixture(
            'typedef union Fix { int v; struct { u16 frac; s16 i; } w; } Fix;\n'
            'typedef struct Rec { union { s32 v; struct { s16 lo; s16 hi; } pair; } x; } Rec;\n',
            {'a.c': 'int f(Rec *p) { p->x.pair.lo = 0; return p->x.v; }\n'})
        row = self.row('Rec', 'x')
        loc = UVR.Loc(root, row, {row['id']: row})
        shared = UVR.SharedType(root, 'include/rec.h::Fix')
        trial, _ = self.trial_of(root)
        args = (trial, row, loc, shared, {'include/rec.h'})
        self.assertEqual(UVR.run_fold(*args)['reason'], 'not_same_shape')
        folded = UVR.run_fold(*args, zero_stores=True)
        self.assertEqual(folded['status'], 'retired', folded)
        self.assertIn('p->x.w.frac = 0;', folded['texts']['src/a.c'])
        for stmt in ('p->x.pair.lo = 1;', 'p->x.pair.lo++;', 'g(p->x.pair.lo);', 'g(&p->x.pair.lo);',
                     'p->x.pair.lo = 0; g(p->x.pair.lo);', 'g(p->x.pair);', 'p->x.pair.lo = 0; g(&p->x);'):
            with self.subTest(stmt=stmt):
                (root / 'src/a.c').write_text('#include "rec.h"\nint f(Rec *p) { ' + stmt + ' return p->x.v; }\n')
                self.assertEqual(UVR.run_fold(*args, zero_stores=True)['reason'], 'not_same_shape')

    def test_review_is_bound_to_the_definition_and_witness(self):
        import csv
        root = self.fixture('typedef struct Rec {\n    union { s32 w; u16 h; } x;\n} Rec;\n',
                            {'a.c': 'int f(Rec *p) { p->x.w = 1; return p->x.h; }\n'})
        row = self.row('Rec', 'x')
        uid = row['id']
        loc = UVR.Loc(root, row, {uid: row})
        source, header = root / 'src/a.c', root / row['file']
        ledger = root / 'ledger/unions.jsonl'
        manifest = root / 'review.tsv'
        ledger.write_text(json.dumps(row) + '\n')
        before = ledger.read_text(), header.read_text()
        site = 'src/a.c::f'
        digest = UVR.review_digest(root, loc, site)
        proof = 'UNION: f writes x.w then reads x.h on the same object.'
        with manifest.open('w', newline='') as fh:
            writer = csv.writer(fh, delimiter='\t')
            writer.writerow(['id', 'sites', 'digest', 'proof'])
            writer.writerow([uid, site, digest, proof])
        args = ['--root', str(root), '--mode', 'prove', '--reviews', str(manifest)]
        self.assertEqual(UVR.main(args + ['--dry-run']), 0)
        self.assertEqual((ledger.read_text(), header.read_text()), before)
        original = source.read_text()
        source.write_text(original.replace('= 1', '= 2'))
        self.assertEqual(UVR.main(args + ['--apply']), 1)
        self.assertEqual((ledger.read_text(), header.read_text()), before)
        source.write_text(original)
        header.write_text(before[1].replace('u16 h', 'u8 h'))
        self.assertEqual(UVR.main(args + ['--apply']), 1)
        header.write_text(before[1])
        for _ in range(2):
            self.assertEqual(UVR.main(args + ['--apply']), 0)
            self.assertEqual(header.read_text().count(proof), 1)
            self.assertEqual(json.loads(ledger.read_text())['status'], 'proven')
            self.assertEqual(json.loads(ledger.read_text())['evidence'], proof)

    def test_fold_refuses_another_shape(self):
        root = self.fixture('typedef struct Rec {\n    union { s32 word; struct { s16 lo; s16 hi; } half; } pos;\n} Rec;\n',
                            {'a.c': 'int f(Rec *p) {\n    return p->pos.half.lo + p->pos.word;\n}\n'})
        (root / 'include/shared').mkdir()
        (root / 'include/shared/fix.h').write_text(
            'typedef union Fixed {\n    int v;\n    struct { unsigned short frac; short i; } w;\n} Fixed;\n')
        trial, parents = self.trial_of(root)
        shared = UVR.SharedType(root, 'include/shared/fix.h::Fixed')
        row = {'id': 'include/rec.h::Rec.pos', 'file': 'include/rec.h', 'owner': 'Rec', 'path': 'pos', 'kind': 'packed',
               'status': 'unproven', 'members': [], 'retired_to_cast': [], 'evidence': ''}
        res = UVR.run_fold(trial, row, UVR.Loc(root, row, {row['id']: row}), shared, set())
        self.assertEqual((res['status'], res['reason']), ('nothing', 'not_same_shape'), res)
        self.assertIn('half.lo', res['detail'])


class LedgerTextTest(unittest.TestCase):
    def setUp(self):
        td = tempfile.TemporaryDirectory()
        self.addCleanup(td.cleanup)
        self.root = Path(td.name)
        (self.root / 'include').mkdir()
        (self.root / 'ledger').mkdir()

    def run_text(self, rows, ids, **kw):
        import argparse
        led = self.root / 'ledger/unions.jsonl'
        led.write_text(''.join(json.dumps(r) + '\n' for r in rows))
        args = argparse.Namespace(apply=True, notes=kw.get('notes'), proof=kw.get('proof'), mode=kw['mode'],
                                  note=kw.get('note'))
        UVR.ledger_text(self.root, led, rows, ids, args)
        return {r['id']: r for r in map(json.loads, led.read_text().splitlines())}

    def test_cover_rewrites_the_shape_claim(self):
        ev = ('folded_into Fixed (include/fix.h): R.f has the shape of Fixed (every member at the same offset and '
              'type); its definition is replaced by the shared type and the accesses of at00 are spelled with '
              "Fixed's member names; no cast added; all 1 units that include the declaration compile identical; "
              'union retired. The same-object proof of the shape is owed once, on the Fixed row.')
        rows = [{'id': 'a.h::R.f', 'file': 'a.h', 'status': 'retired', 'evidence': ev}]
        notes = self.root / 'notes.tsv'
        notes.write_text('a.h::R.f\tv, w.i\tadded whole at src/a.c:3, its integer half read at src/a.c:5\n')
        out = self.run_text(rows, ['a.h::R.f'], mode='cover', notes=notes)['a.h::R.f']['evidence']
        self.assertIn('R.f is covered by Fixed (its leaves are a subset of Fixed\'s; members used: v, w.i)', out)
        self.assertNotIn('every member at the same offset', out)
        self.assertNotIn('owed once', out)
        self.assertTrue(out.endswith('16.16 value: added whole at src/a.c:3, its integer half read at src/a.c:5'))

    def test_cover_accepts_evidence_from_a_new_fold(self):
        ev = (
            "folded_into Fixed (include/fix.h): R.f is covered by Fixed (its leaves are a subset of "
            "Fixed's; members used: v, w.i); all 1 units compile identical; union retired. "
            "The same-object proof of the shape is owed once, on the Fixed row."
        )
        row = {'id': 'a.h::R.f', 'file': 'a.h', 'status': 'retired', 'evidence': ev}
        notes = self.root / 'notes.tsv'
        notes.write_text('a.h::R.f\tv, w.i\twhole-word add at src/a.c:3 and integer-half read at src/a.c:5\n')

        first = self.run_text([row], [row['id']], mode='cover', notes=notes)[row['id']]
        second = self.run_text([first.copy()], [row['id']], mode='cover', notes=notes)[row['id']]

        self.assertIn('union retired. 16.16 value: whole-word add at src/a.c:3', first['evidence'])
        self.assertNotIn('owed once', first['evidence'])
        self.assertEqual(first, second)

    def test_cover_adds_evidence_to_a_fold_that_says_covered(self):
        ev = ("folded_into Fixed (include/fix.h): R.f is covered by Fixed (its leaves are a subset of Fixed's; "
              'members used: v, w.i); its definition is replaced by the shared type and the accesses of at00 are '
              "spelled with Fixed's member names; no cast added; all 1 units that include the declaration compile "
              'identical; union retired. The same-object proof of the shape is owed once, on the Fixed row. '
              'Earlier evidence: Held (x): y.')
        rows = [{'id': 'a.h::R.f', 'file': 'a.h', 'status': 'retired', 'evidence': ev}]
        notes = self.root / 'notes.tsv'
        notes.write_text('a.h::R.f\t\tadded whole at src/a.c:3, its integer half stored at src/a.c:5\n')
        out = self.run_text(rows, ['a.h::R.f'], mode='cover', notes=notes)['a.h::R.f']['evidence']
        self.assertIn("R.f is covered by Fixed (its leaves are a subset of Fixed's; members used: v, w.i)", out)
        self.assertNotIn('owed once', out)
        self.assertIn('Earlier evidence: Held (x): y.', out)
        self.assertTrue(out.endswith('16.16 value: added whole at src/a.c:3, its integer half stored at src/a.c:5'))
        again = self.run_text([dict(rows[0], evidence=out)], ['a.h::R.f'], mode='cover', notes=notes)
        self.assertEqual(again['a.h::R.f']['evidence'], out)

    def test_fold_inside_check_needs_the_leaf_name(self):
        text = 'union { s32 as_s32; struct { u8 pad_0C[2]; s16 unk_0E; } half; } unk_0C;'
        members = UVR.union_members(text, 0, len(text))[0]
        rows = [{'id': 'a.c::half.unk_02', 'owner': 'half', 'path': 'unk_02'},
                {'id': 'a.c::half.unk_0E', 'owner': 'half', 'path': 'unk_0E'}]
        self.assertEqual([r['id'] for r in UVR.fields_inside(rows, members)], ['a.c::half.unk_0E'])

    def test_reopened_retirement_is_held_without_its_verdict(self):
        retired = ('Retired (pointer alone, compile trial): casts added: 3. Earlier evidence: Held (two_objects): '
                   'one slot holds two objects; sites a.c:4.')
        self.assertEqual(UVR.reopened_prior(retired), 'Held (two_objects): one slot holds two objects; sites a.c:4.')
        self.assertEqual(UVR.reopened_prior('Retired (padding): nothing reads it.'), '')
        self.assertEqual(UVR.reopened_prior('UNION: a.c:3'), 'UNION: a.c:3')
        led = self.root / 'ledger/unions.jsonl'
        row = {'id': 'a.c::S.f', 'status': 'retired', 'retired_to_cast': ['a.c:4 (T *)'], 'evidence': retired}
        led.write_text(json.dumps(row) + '\n')
        census = UVR.UC.census
        UVR.UC.census = lambda root: []
        try:
            res = dict(status='held', reason='casts_rise', detail='three view casts')
            res['evidence'] = UVR.hold_evidence(res)
            UVR.refresh_rows(self.root, led, {'a.c::S.f': res})
        finally:
            UVR.UC.census = census
        out = json.loads(led.read_text())
        self.assertEqual((out['status'], out['hold_reason'], out['retired_to_cast']), ('unproven', 'casts_rise', []))
        self.assertTrue(out['evidence'].startswith('Held (casts_rise): casts rise (three view casts)'))
        self.assertNotIn('Retired', out['evidence'])
        self.assertNotIn('two_objects', out['evidence'])     # a hold replaces an earlier hold (with_prior)

    def test_amend_a_retired_row(self):
        rows = [{'id': 'a.h::S.f', 'file': 'a.h', 'status': 'retired', 'retired_to_cast': ['a.c:64 (u8 *)'],
                 'evidence': 'Retired (pointer alone): casts added: 1.'},
                {'id': 'a.h::S.g', 'file': 'a.h', 'status': 'unproven', 'evidence': 'Held (x): y.'}]
        import argparse
        led = self.root / 'ledger/unions.jsonl'
        led.write_text(''.join(json.dumps(r) + '\n' for r in rows))
        args = argparse.Namespace(apply=True, notes=None, proof=None, mode='amend', note='the store needs no cast.',
                                  casts=[])
        UVR.ledger_text(self.root, led, rows, ['a.h::S.f', 'a.h::S.g'], args)
        out = {r['id']: r for r in map(json.loads, led.read_text().splitlines())}
        self.assertEqual(out['a.h::S.f']['evidence'], 'Retired (pointer alone): casts added: 1. Amended: the store needs no cast.')
        self.assertEqual(out['a.h::S.f']['retired_to_cast'], [])
        self.assertEqual(out['a.h::S.g']['evidence'], 'Held (x): y.')

    def test_restate_preserves_cast_citations(self):
        key = 'a.h::S.f'
        row = {'id': key, 'file': 'a.h', 'status': 'retired', 'evidence': 'Old evidence.',
               'retired_to_cast': ['src/a.c:12 (s16)']}
        amended = self.run_text([row], [key], mode='restate', note='Corrected evidence.')[key]
        self.assertEqual(amended, dict(row, evidence='Corrected evidence.'))

    def test_prove_needs_the_comment_in_the_file(self):
        (self.root / 'include/fix.h').write_text('/* UNION: src/a.c:3 (v) and :5 (w.i) -\n * one word. */\ntypedef union Fixed { int v; } Fixed;\n')
        rows = [{'id': 'include/fix.h::Fixed.Fixed', 'file': 'include/fix.h', 'status': 'unproven',
                 'hold_reason': 'claimed', 'evidence': 'Held'}]
        out = self.run_text(rows, ['include/fix.h::Fixed.Fixed'], mode='prove',
                            proof='UNION: src/a.c:3 (v) and :5 (w.i) - one word.')['include/fix.h::Fixed.Fixed']
        self.assertEqual((out['status'], out.get('hold_reason')), ('proven', None))
        out = self.run_text(rows := [dict(rows[0], status='unproven')], ['include/fix.h::Fixed.Fixed'], mode='prove',
                            proof='UNION: something not written')['include/fix.h::Fixed.Fixed']
        self.assertEqual(out['status'], 'unproven')


class DefinitionGoneTest(unittest.TestCase):
    """A row whose record was deleted with its union: retired by the tool in any mode, unless a line still
    names the record."""
    ID = 'src/monster/steal.c::S_801000_2.unk_48'
    HELD = ('Held (member_not_parsed): a member the trial cannot lay out; same-object and creator/callback '
            'proof still required.')

    def fixture(self, extra=None):
        td = tempfile.TemporaryDirectory()
        self.addCleanup(td.cleanup)
        root = Path(td.name)
        for d in ('include', 'src/monster', 'ledger'):
            (root / d).mkdir(parents=True)
        (root / 'include/rec.h').write_text(TYPES + 'typedef struct Actor { s32 flags; u8 carried[4]; } Actor;\n')
        # the routine now takes the shared record; the private view and its union at +0x48 are gone
        (root / 'src/monster/steal.c').write_text('#include "rec.h"\nvoid steal(Actor *actor) { actor->flags = 0; }\n')
        for rel, text in (extra or {}).items():
            (root / rel).write_text(text)
        row = {'id': self.ID, 'file': 'src/monster/steal.c', 'owner': 'S_801000_2', 'path': 'unk_48',
               'kind': 'packed', 'status': 'unproven', 'hold_reason': 'member_not_parsed', 'evidence': self.HELD,
               'members': [{'name': 'at48', 'type': 'Packed4'}], 'retired_to_cast': [],
               'example_sites': {'at48': ['src/monster/steal.c:82']}}
        (root / 'ledger/unions.jsonl').write_text(json.dumps(row) + '\n')
        return root

    def run_tool(self, root, mode):
        import contextlib
        import io
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            UVR.main(['--root', str(root), '--id', self.ID, '--mode', mode, '--apply'])
        return json.loads((root / 'ledger/unions.jsonl').read_text()), out.getvalue()

    def test_deleted_record_is_retired_in_every_mode(self):
        for mode in ('hold', 'unused', 'view'):
            with self.subTest(mode=mode):
                root = self.fixture()
                row, out = self.run_tool(root, mode)
                self.assertIn('retired\t' + self.ID + '\tdefinition_gone', out)
                self.assertEqual(row['status'], 'retired')
                self.assertNotIn('hold_reason', row)
                self.assertEqual(row['evidence'], UVR.GONE_EVIDENCE)
                self.assertEqual(row['retired_to_cast'], [])

    def test_reviewed_evidence_is_kept_after_the_verdict(self):
        root = self.fixture()
        led = root / 'ledger/unions.jsonl'
        row = json.loads(led.read_text())
        row['evidence'] = self.HELD + ' Earlier evidence: UNION: a reviewed note.'
        led.write_text(json.dumps(row) + '\n')
        row, _ = self.run_tool(root, 'hold')
        self.assertEqual(row['evidence'], UVR.GONE_EVIDENCE + ' Earlier evidence: UNION: a reviewed note.')

    def test_a_definition_the_rows_file_still_reaches_refuses(self):
        # the record survives in a header the row's file includes (its union member was renamed away): not gone
        root = self.fixture({'include/rec.h': TYPES + 'typedef struct Actor { s32 flags; u8 carried[4]; } Actor;\n'
                             'typedef struct S_801000_2 { u8 pad[0x48]; u32 packed; } S_801000_2;\n'})
        row, out = self.run_tool(root, 'unused')
        self.assertIn('held\t' + self.ID + '\tdecl_not_found', out)
        self.assertIn('include/rec.h:8 defines S_801000_2, which src/monster/steal.c reaches', out)
        self.assertEqual((row['status'], row['hold_reason']), ('unproven', 'decl_not_found'))

    def test_a_same_named_type_the_rows_file_does_not_reach_is_another_type(self):
        # the StackData shape: the row's private typedef union is gone; another file defines and uses a different
        # StackData of its own, and a third names it in a comment: the row retires
        root = self.fixture({'src/monster/other.c': '#include "rec.h"\ntypedef struct S_801000_2 { s32 x; } S_801000_2;\n'
                             'void other(S_801000_2 *d) { d->x = 0; }\n',
                             'src/monster/third.c': '/* S_801000_2 is a name used elsewhere */\nint third;\n'})
        row, out = self.run_tool(root, 'unused')
        self.assertIn('retired\t' + self.ID + '\tdefinition_gone', out)
        self.assertEqual(row['status'], 'retired')

    def test_include_closure_and_definitions(self):
        root = self.fixture({'include/a.h': '#include "b.h"\n', 'include/b.h': 'typedef union U { int i; } U;\n',
                             'src/monster/u.c': '#include "a.h"\n#include <missing.h>\n'})
        self.assertEqual(UVR.include_closure(root, 'src/monster/u.c'), ['src/monster/u.c', 'include/a.h', 'include/b.h'])
        text = ('/* struct U { */\ntypedef union U { int i; } U;\nstruct V { U u; };\ntypedef int W;\n'
                'extern U *p;\n')
        found = lambda n: [text.count('\n', 0, o) + 1 for o in UVR.name_definitions(text, n)]
        self.assertEqual(found('U'), [2, 2])
        self.assertEqual(found('V'), [3])
        self.assertEqual(found('W'), [4])
        self.assertEqual(found('p'), [])

    def test_a_deleted_file_is_not_a_crash(self):
        root = self.fixture()
        (root / 'src/monster/steal.c').unlink()
        row, _ = self.run_tool(root, 'hold')
        self.assertEqual(row['status'], 'retired')


@unittest.skipUnless(__import__('shutil').which('clang'), 'needs clang for record layouts')
class ReciteTest(unittest.TestCase):
    """--mode recite: a retired row whose kept casts now stand on a respelled operand (its record replaced by a
    declared record) is re-cited at the same reads; a cast that is gone, or that stands on another object or
    member, refuses the row.  The create_randomized_source_effect shape, small."""
    ID = 'include/pos.h::parts_0A.unk_0A'
    OLD_H = TYPES + ('typedef struct Old { s32 x; s32 y; union { s32 s32; struct { u8 pad_08[0x2]; u16 unk_0A; } '
                     'parts_0A; } z; } Old;\n')
    NEW_H = TYPES + ('typedef union Fixed { int v; struct { unsigned short frac; short i; } w; } Fixed;\n'
                     'typedef struct Pos { Fixed x; Fixed y; Fixed z; } Pos;\n')
    OLD_C = ('#include "pos.h"\nvoid seq(Old *position, Old *work_base, s32 *out)\n{\n'
             '    out[0] = (s16)work_base->z.parts_0A.unk_0A;\n'
             '    out[1] = (s16)position->z.parts_0A.unk_0A;\n'
             '    out[2] = position->z.parts_0A.unk_0A;\n}\n')
    NEW_C = ('#include "pos.h"\nvoid seq(Pos *position, Pos *work_base, s32 *out)\n{\n'
             '    out[0] = (s16)work_base->z.w.i;\n'
             '    out[1] = (s16)position->z.w.i;\n'
             '    out[2] = position->z.w.i;\n}\n')
    EVIDENCE = 'One u16 scalar, with signed value casts at the listed minority reads.'

    def git(self, *args):
        import os
        import subprocess
        env = dict(os.environ, GIT_AUTHOR_NAME='t', GIT_AUTHOR_EMAIL='t@invalid',
                   GIT_COMMITTER_NAME='t', GIT_COMMITTER_EMAIL='t@invalid')
        return subprocess.run(['git', *args], cwd=self.root, env=env, check=True, capture_output=True,
                              text=True).stdout.strip()

    def row(self, entries):
        return dict(id=self.ID, file='include/pos.h', owner='parts_0A', path='unk_0A', kind='sign_pun',
                    status='retired', evidence=self.EVIDENCE, retired_to_cast=entries,
                    members=[dict(name='s16', type='s16'), dict(name='u16', type='u16')])

    def write(self, header, source, entries):
        (self.root / 'include/pos.h').write_text(header)
        (self.root / 'src/e.c').write_text(source)
        (self.root / 'ledger/unions.jsonl').write_text(json.dumps(self.row(entries), sort_keys=True) + '\n')

    def fixture(self, source=NEW_C, entries=('src/e.c:4 (s16)',)):
        td = tempfile.TemporaryDirectory()
        self.addCleanup(td.cleanup)
        self.root = Path(td.name)
        for d in ('include', 'src', 'ledger'):
            (self.root / d).mkdir()
        self.git('init', '-q')
        self.write(self.OLD_H, self.OLD_C, ['src/e.c:5 (s16)'])
        self.git('add', '-A')
        self.git('commit', '-qm', 'batch start')
        # the record is replaced by the declared one; the refresh moved the citation onto the neighbour's cast
        self.write(self.NEW_H, source, list(entries))
        self.git('add', '-A')
        self.git('commit', '-qm', 'record replaced')

    def recite(self):
        import contextlib
        import io
        out = io.StringIO()
        before = (self.root / 'ledger/unions.jsonl').read_text()
        with contextlib.redirect_stdout(out):
            UVR.main(['--root', str(self.root), '--id', self.ID, '--mode', 'recite', '--since', 'HEAD~1', '--apply'])
        after = (self.root / 'ledger/unions.jsonl').read_text()
        return json.loads(after), out.getvalue(), before == after

    def test_recited_at_the_same_reads_with_the_retirement_kept(self):
        self.fixture()
        row, out, unchanged = self.recite()
        self.assertIn('recited\t' + self.ID, out)
        self.assertFalse(unchanged)
        self.assertEqual(row['status'], 'retired')
        self.assertEqual(row['retired_to_cast'], ['src/e.c:5 (s16) value cast of z.w.i'])
        self.assertEqual(row['evidence'],
                         'Re-cited: the retained cast stands at the same read of the same object, now on z.w.i '
                         'of Pos (offset 0xA, 2 bytes, declared short), each a cast to the member\'s declared type. '
                         'Earlier evidence: ' + self.EVIDENCE)
        texts = UVR.LI.Texts(self.root)
        self.assertEqual(UVR.LI.check_entry(row['retired_to_cast'][0], texts), 'ok')
        self.assertEqual(UVR.LI.field_class(row, row['retired_to_cast'][0], texts), 'named')
        # the entry the refresh had moved (the neighbour's cast) is what the integrity check reports
        self.assertEqual(UVR.LI.field_class(row, 'src/e.c:4 (s16)', texts), 'renamed?')
        _, out, unchanged = self.recite()                  # a second run is a fixpoint
        self.assertTrue(unchanged)
        self.assertIn('skipped\t' + self.ID + '\tholds', out)

    def test_a_cast_that_is_gone_refuses(self):
        self.fixture(self.NEW_C.replace('out[1] = (s16)position', 'out[1] = position'))
        _, out, unchanged = self.recite()
        self.assertIn('refused\t' + self.ID + '\tcast_gone', out)
        self.assertTrue(unchanged)

    def test_a_cast_moved_to_another_object_refuses(self):
        self.fixture(self.NEW_C.replace('out[1] = (s16)position', 'out[1] = (s16)work_base')
                     .replace('out[0] = (s16)work_base', 'out[0] = work_base'))
        _, out, unchanged = self.recite()
        self.assertIn('refused\t' + self.ID + '\tother_object\tsrc/e.c:5 casts work_base, not position', out)
        self.assertTrue(unchanged)

    def test_a_cast_on_another_member_of_the_object_refuses(self):
        self.fixture(self.NEW_C.replace('(s16)position->z.w.i', '(s16)position->y.w.i'))
        _, out, unchanged = self.recite()
        self.assertIn('refused\t' + self.ID + '\tother_member', out)
        self.assertIn('w.i of Pos is short at 0x6', out)
        self.assertTrue(unchanged)

    def test_entries_edited_since_refuse(self):
        self.fixture(entries=('src/e.c:4 (s16) reviewed by hand',))
        _, out, unchanged = self.recite()
        self.assertIn('refused\t' + self.ID + '\tedited_since', out)
        self.assertTrue(unchanged)

    def test_a_gone_mark_of_the_refresh_is_recited(self):
        self.fixture(entries=('src/e.c (s16) (cast gone)',))
        row, out, _ = self.recite()
        self.assertEqual(row['retired_to_cast'], ['src/e.c:5 (s16) value cast of z.w.i'])

    def test_record_chains_follow_nesting(self):
        dump = ('*** Dumping AST Record Layout\n         0 | struct Pos\n         0 |   union Fixed x\n'
                '         0 |     int v\n         0 |     struct Fixed::(unnamed at x.h:1:2) w\n'
                '         0 |       unsigned short frac\n         2 |       short i\n'
                '         4 |   union Fixed y\n           | [sizeof=8, align=4]\n')
        chains = UVR.RecordChains.parse(dump)['Pos']
        self.assertEqual(chains[('x', 'w', 'i')], (2, 'short'))
        self.assertEqual(chains[('y',)], (4, 'union Fixed'))


if __name__ == '__main__':
    unittest.main()
