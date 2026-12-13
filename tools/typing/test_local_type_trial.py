#!/usr/bin/env python3
"""Regression tests for tools/typing/local_type_trial.py (python3 -m unittest tools.typing.test_local_type_trial -v).

The planner runs on real Clang units of small fixture trees; the proof stages (capture_one, cast_fold, debt,
lint) are the existing tools' and are not repeated here."""
from pathlib import Path
import shutil
import sys
import tempfile
import unittest

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent), str(HERE.parents[1])]
import cast_ast as A  # noqa: E402
import local_type_trial as T  # noqa: E402

HEADER = """#ifndef X_H
#define X_H
typedef unsigned char u8;
typedef short s16;
typedef int s32;
typedef struct ObjectNodeHeader {
    struct ObjectNodeHeader *next;
    u8 pad_04[0x1C];
} ObjectNodeHeader;
#define NODE_BODY(node) ((void *)((ObjectNodeHeader *)(node) + 1))
#define NODE_HEADER(body) ((ObjectNodeHeader *)(body) - 1)
typedef struct Actor {
    s32 flags;
    union { s32 value; struct { s16 low; s16 high; } parts; } scratch;
    u8 hp;
    u8 max_hp;
    s16 facing;
    s32 pad_0C;
    ObjectNodeHeader *next_header;
} Actor;
typedef struct Other {
    s32 word;
} Other;
extern s32 flag_of(s32);
extern void take_void(void *);
extern void take_header(ObjectNodeHeader *);
extern void take_other(Other *);
extern Actor *actor_ring;
extern void *make_actor(void);
extern void *make_other(void);
typedef struct EntityRec {
    s32 w;
} EntityRec;
typedef struct Timer {
    s16 state;
    s16 timer;
} Timer;
typedef struct NodeCb {
    u8 pad_00[0x10];
    void (*update_callback)(Timer *);
} NodeCb;
extern void timer_cb(Timer *);
extern void take_pair(void *, void *);
extern void take_actor(Actor *);
typedef struct Box {
    Other *other;
    void *any;
} Box;
typedef struct Gw {
    void *draw;
    s32 width;
} Gw;
extern Gw g_gw;
typedef struct Copy12 {
    s32 a;
    s32 b;
    s32 c;
} Copy12;
#endif
"""

SOURCE = """#include "x.h"

typedef struct S_80012345_0 {
    u8 pad[0x10];
    union { s32 i; void *p; } unk_10;
} S_80012345_0;

typedef struct S_80012345_1 {
    u8 pad[0x8];
    u8 unk_08;
    u8 unk_09;
    s16 unk_0A;
    signed char unk_0B;
} S_80012345_1;

typedef struct S_80012345_2 {
    u8 pad[0x40];
    s32 unk_40;
} S_80012345_2;

void self_stepped(Actor *a) {
    u8 *x;

    x = (u8 *)a;
    x = (u8 *)x + 4;
    ((Actor *)x)->hp = 1;
}

void view_past_the_end(Actor *a) {
    void *x;

    x = a;
    ((Actor *)x)->hp = 1;
    ((S_80012345_2 *)x)->unk_40 = 1;
}

void legacy_record(EntityRec *e) {
    void *x;

    x = e;
    ((EntityRec *)x)->w = 1;
}

void installed(ObjectNodeHeader *h) {
    void *body;

    body = NODE_BODY(h);
    ((NodeCb *)h)->update_callback = timer_cb;
    ((Actor *)body)->hp = 1;
}

void walk(Actor *in_actor) {
    void *actor;
    void *slot;

    actor = in_actor;
    slot = actor + 4;
    take_void(slot);
    take_header(actor - 0x20);
    (*(u8 *)((u8 *)actor + 8)) = (*(u8 *)((u8 *)actor + 9));
    ((S_80012345_0 *)actor)->unk_10.i = 0;
    actor = ((S_80012345_0 *)actor)->unk_10.i + 0x20;
}

void disagree(Actor *a, Other *o, s32 k) {
    void *x;

    x = a;
    if (k) {
        x = o;
    }
    (*(s32 *)((u8 *)x + 0)) = 1;
}

void untyped_only(void *p) {
    void *x;

    x = p;
    (*(s32 *)((u8 *)x + 0)) = 1;
}

void mixed(Actor *a, void *p, s32 k) {
    void *x;

    x = a;
    if (k) {
        x = p;
    }
    (*(s32 *)((u8 *)x + 0)) = 1;
}

void header_plus_one(ObjectNodeHeader *h) {
    void *x;

    x = h + 1;
    (*(s32 *)((u8 *)x + 0)) = 1;
}

void reuse(Actor *a) {
    void *x;

    x = a;
    (*(s32 *)((u8 *)x + 0)) = 1;
    x = (void *)(s32)(s16)flag_of(0);
    if (x == 0) {
        take_void(x);
    }
}

void constant(Actor *a) {
    void *x;

    x = a;
    (*(s32 *)((u8 *)x + 0)) = 1;
    x = (void *)0x800E0000;
}

void hidden(Actor *a) {
    void *x;

    x = a;
    (*(s32 *)((u8 *)x + 0)) = 1;
    take_other(x);
}

void body(ObjectNodeHeader *h) {
    void *x;

    x = NODE_BODY(h);
    (*(s32 *)((u8 *)x + 0)) = 1;
}

void cursor(Actor *a) {
    u8 *x;

    x = (u8 *)a;
    x += 4;
    *x = 1;
}

void viewed(Actor *a) {
    S_80012345_1 *v = (S_80012345_1 *)a;

    v->unk_08 = 1;
    v->unk_0A = v->unk_08;
}

void viewed_bad(Actor *a) {
    S_80012345_1 *v = (S_80012345_1 *)a;

    v->unk_0B = 1;
}

void from_call_by_cast(void) {
    void *x;

    x = make_actor();
    ((Actor *)x)->hp = 1;
    (*(u8 *)((u8 *)x + 8)) = 2;
}

void from_call_by_param(void) {
    void *x;

    x = make_actor();
    take_actor(x);
    (*(u8 *)((u8 *)x + 8)) = 2;
}

void from_call_conflict(void) {
    void *x;

    x = make_actor();
    ((Actor *)x)->hp = 1;
    take_other(x);
}

void stored_conflict(Box *b) {
    void *x;

    x = make_actor();
    ((Actor *)x)->hp = 1;
    b->other = x;
}

void stored_void_ok(Box *b) {
    void *x;

    x = make_actor();
    ((Actor *)x)->hp = 1;
    b->any = x;
}

void reused_local(Box *b) {
    void *x;

    x = make_actor();
    ((Actor *)x)->hp = 1;
    x = b->any;
    ((Actor *)x)->hp = 2;
}

/* a typed source and a member load of another record, uses naming the first one's record */
void typed_then_member(Actor *in_actor, Box *b) {
    void *x;

    x = in_actor;
    take_actor(x);
    x = b->any;
    ((Actor *)x)->hp = 1;
}

/* no typed source: a load, then a member of another record read through the local itself */
typedef struct Link {
    void *prev;
    s32 pad;
} Link;

void member_chain(Box *b) {
    void *x;

    x = b->any;
    x = ((Link *)x)[-1].prev;
    ((Actor *)x)->hp = 1;
}

void two_calls_of_one_kind(void) {
    void *x;

    x = make_actor();
    ((Actor *)x)->hp = 1;
    x = make_other();
    ((Actor *)x)->hp = 2;
}

void two_params(void *p, void *q) {
    void *x;

    x = p;
    take_actor(x);
    x = q;
    take_actor(x);
}

void second_in_branch_after_use(Box *b, s32 n) {
    void *x;

    x = make_actor();
    take_actor(x);
    while (n-- > 0) {
        if (n == 3) {
            x = make_other();
        }
        take_actor(x);
    }
}

void conditional_of_two(Box *b, s32 n) {
    void *x;

    x = n ? make_actor() : b->any;
    take_actor(x);
}

void conditional_same_value(s32 n) {
    void *x;

    x = n ? make_actor() : make_actor();
    ((Actor *)x)->hp = 1;
}

void same_call_twice(void) {
    void *x;

    x = make_actor();
    ((Actor *)x)->hp = 1;
    x = make_actor();
    ((Actor *)x)->hp = 2;
}

void votes_disagree(void) {
    void *x;

    x = make_actor();
    ((Actor *)x)->hp = 1;
    ((Other *)x)->word = 1;
}

void offsets_inside_and_out(void) {
    void *x;

    x = make_actor();
    ((Actor *)x)->hp = 1;
    (*(s32 *)((u8 *)x + 0x100)) = 2;
    (*(u8 *)((u8 *)x + 9)) = 2;
}

void stride_matches(Actor *a) {
    u8 *x;

    x = (u8 *)a;
    x += 20;
    ((Actor *)x)->hp = 1;
}

void stride_differs(Actor *a) {
    u8 *x;

    x = (u8 *)a;
    x += 4;
    ((Actor *)x)->hp = 1;
}

void stride_step_one(Actor *a) {
    u8 *x;

    x = (u8 *)a;
    x++;
    ((Actor *)x)->hp = 1;
}

void stride_variable(Actor *a, s32 n) {
    u8 *x;

    x = (u8 *)a;
    x += n;
    ((Actor *)x)->hp = 1;
}

void indexed_by_variable(Actor *a, s32 i) {
    u8 *x;

    x = (u8 *)a;
    ((Actor *)x)->hp = x[i];
}

void holder_of_object(void) {
    u8 **h;
    Actor *ctx;

    h = (u8 **)&g_gw;
    ctx = (Actor *)*h;
    ctx->hp = 1;
    ((Actor *)*h)->hp = 2;
}

extern Box box;
void zero_index(void) {
    void **h = (void **)&box;
    Other *x = h[0];

    ((Other *)h[0])->word = x->word;
}

void nonzero_index(void) {
    void **h = (void **)&box;
    Other *x = h[1];
}

void index_store(void) {
    void **h = (void **)&box;
    h[0] = make_other();
}

void index_byte_walk(void) {
    u8 **h = (u8 **)&box;
    take_void(h[0] + 4);
}

void index_mismatch(void) {
    void **h = (void **)&box;
    take_actor(h[0]);
}

void split_body(ObjectNodeHeader *h, s32 kind) {
    s32 x;

    x = kind;
    flag_of(x);
    if (h) {
        s32 count;

        x = (s32)((u8 *)h + 0x20);
        ((Actor *)x)->hp = 1;
        count = ((Actor *)x)->flags;
        take_void((u8 *)(void *)x + count);
    }
}

void split_typed(Actor *actor, s32 k) {
    s32 x = k;
    Actor *a;
    if (x) {
        x = (s32)actor;
        a = (void *)x;
        take_actor(a);
    }
}

void split_loop(Actor *actor, s32 k) {
    s32 x = k;
    while (x) {
        x = (s32)actor;
        ((Actor *)x)->hp = 2;
    }
}

void split_in_loop(Actor *actor, s32 k) {
    s32 x;
    Actor *a;

    x = k;
    flag_of(x);
    do {
        x = (s32)actor;
        a = (void *)x;
        take_actor(a);
    } while (--k);
}

void split_nested_in_loop(ObjectNodeHeader *h, s32 k) {
    s32 x = k;
    flag_of(x);
    for (; k; --k) {
        if (h) {
            x = (s32)((u8 *)h + 0x20);
            ((Actor *)x)->hp = 1;
        }
    }
}

void scalar_in_loop(s32 k) {
    s32 x = k;
    flag_of(x);
    while (k--) {
        x = k;
        flag_of(x);
    }
}

void split_before_loop(Actor *actor, s32 k) {
    s32 x = k;
    if (x) {
        x = (s32)actor;
        while (k--) {
            ((Actor *)x)->hp = 2;
        }
    }
}

void split_after(Actor *actor, s32 k) {
    s32 x = k;
    if (x) {
        x = (s32)actor;
        ((Actor *)x)->hp = 2;
    }
    flag_of(x);
}

void split_escape(Actor *actor, s32 k) {
    s32 x = k;
    take_void(&x);
    if (x) {
        x = (s32)actor;
        ((Actor *)x)->hp = 2;
    }
}

void split_wrong_step(ObjectNodeHeader *h, s32 k) {
    s32 x = k;
    if (x) {
        x = (s32)((u8 *)h + 4);
        ((Actor *)x)->hp = 2;
    }
}

void split_conflict(ObjectNodeHeader *h, s32 k) {
    s32 x = k;
    if (x) {
        x = (s32)((u8 *)h + 0x20);
        ((Actor *)x)->hp = 2;
        ((Other *)x)->word = 0;
    }
}

void holder_of_pointer(void) {
    void **h = (void **)&actor_ring;

    ((Actor *)*h)->hp = 1;
    take_actor((Actor *)*h);
}

void holder_used_otherwise(void) {
    void **h = (void **)&actor_ring;

    take_void(h);
}

void block_copy(Copy12 *src) {
    void *x;

    x = make_actor();
    *(Copy12 *)x = *src;
}

void many_added_casts(Actor *a) {
    void *x;
    void *y;

    x = a;
    y = x + 4;
    y = x + 8;
    y = x + 12;
    take_void(y);
    ((Actor *)x)->hp = 1;
}

void link(void) {
    void *x;

    x = actor_ring;
    (*(s32 *)((u8 *)x + 0)) = 1;
    x = (u8 *)(*(void **)((u8 *)x + 0x10)) + 0x20;
}
"""


class Fixture(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not shutil.which('clang'):
            raise unittest.SkipTest('clang not available')
        cls.tmp = Path(tempfile.mkdtemp(prefix='local-type-trial-'))
        (cls.tmp / 'include').mkdir()
        (cls.tmp / 'src').mkdir()
        (cls.tmp / 'include/x.h').write_text(HEADER)
        (cls.tmp / 'src/a.c').write_text(SOURCE)
        cls.unit, err = A.clang_unit(cls.tmp, 'src/a.c')
        assert cls.unit is not None, err
        cls.text = cls.unit.text('src/a.c')
        cls.fns = {fn['name']: fn for _, fn in cls.unit.functions({'src/a.c'})}

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, ignore_errors=True)

    def plan(self, name, **kw):
        plans, rows = T.plan_function(self.unit, 'src/a.c', self.fns[name], self.text, **kw)
        return plans, {r['var']: r for r in rows}

    def plan_holders(self, name):
        plans, rows = T.plan_holders(self.unit, 'src/a.c', self.fns[name], self.text)
        return plans, {r['var']: r for r in rows}

    def test_param_source_retypes_and_rewrites_arithmetic(self):
        plans, rows = self.plan('walk', allow_scalar=True)
        self.assertEqual(rows['actor']['record'], 'Actor')
        self.assertEqual(rows['actor']['reason'], '')
        self.assertEqual(rows['actor']['sources'].get('node_link'), 1)
        (p,) = [p for p in plans if p['var'] == 'actor']
        out = T.apply_text(self.text, p['edits'])
        self.assertIn('Actor *actor;', out)
        self.assertIn('slot = (u8 *)actor + 4;', out)
        self.assertIn('take_header(NODE_HEADER(actor));', out)
        # the node link keeps its implicit conversion until the NODE_BODY pass
        self.assertIn('actor = ((S_80012345_0 *)actor)->unk_10.i + 0x20;', out)
        self.assertEqual(rows['slot']['reason'], 'no_typed_source')

    def test_sources_disagree(self):
        _, rows = self.plan('disagree')
        self.assertEqual(rows['x']['reason'], 'sources_disagree')
        self.assertEqual(rows['x']['records'], ['Actor', 'Other'])

    def test_untyped_parameter_source_needs_flag(self):
        _, rows = self.plan('mixed')
        self.assertEqual(rows['x']['reason'], 'untyped_source')
        self.assertEqual(rows['x']['untyped_kinds'], {'name': 1})
        _, rows = self.plan('mixed', allow_untyped=True)
        self.assertEqual(rows['x']['reason'], '')

    def test_untyped_only_is_no_typed_source(self):
        _, rows = self.plan('untyped_only')
        self.assertEqual(rows['x']['reason'], 'no_typed_source')

    def test_scalar_reuse_needs_flag(self):
        plans, rows = self.plan('reuse')
        self.assertEqual(rows['x']['reason'], 'scalar_reuse')
        plans, rows = self.plan('reuse', allow_scalar=True)
        self.assertEqual(rows['x']['reason'], '')
        out = T.apply_text(self.text, plans[0]['edits'])
        self.assertIn('x = (Actor *)(s32)(s16)flag_of(0);', out)

    def test_constant_address_is_refused(self):
        _, rows = self.plan('constant', allow_scalar=True)
        self.assertEqual(rows['x']['reason'], 'constant_address_source')

    def test_hidden_conversion(self):
        _, rows = self.plan('hidden')
        self.assertEqual(rows['x']['reason'], 'onward_conflict:take_other')
        plans, rows = self.plan('hidden', cast_other=True)
        self.assertEqual(rows['x']['reason'], '')
        out = T.apply_text(self.text, plans[0]['edits'])
        self.assertIn('take_other((Other *)x);', out)
        self.assertEqual(plans[0]['added_casts'], 1)

    def test_node_body_is_not_a_header_source(self):
        _, rows = self.plan('body')
        self.assertEqual(rows['x']['reason'], 'no_typed_source')
        self.assertEqual(rows['x']['sources'], {'untyped': 1})

    def test_typed_pointer_plus_one_is_not_its_record(self):
        _, rows = self.plan('header_plus_one')
        self.assertEqual(rows['x']['reason'], 'no_typed_source')
        self.assertEqual(rows['x']['untyped_kinds'], {'node_body': 1})

    def test_header_pointer_step_can_feed_a_typed_body(self):
        def source(fn):
            rhs = next(A.kids(n)[1] for n, _ in A.walk(self.fns[fn])
                       if n.get('kind') == 'BinaryOperator' and n.get('opcode') == '=')
            return T.node_body_source(self.unit, rhs, self.text)

        edit, removed = source('header_plus_one')
        self.assertEqual((edit[2], removed), ('NODE_BODY(h)', 0))
        self.assertIsNone(source('split_wrong_step'))

    def test_cursor_stride_names_the_mismatch(self):
        _, rows = self.plan('cursor')
        self.assertEqual(rows['x']['reason'], 'cursor_stride:4 vs 20')
        _, rows = self.plan('stride_differs')
        self.assertEqual(rows['x']['reason'], 'cursor_stride:4 vs 20')
        _, rows = self.plan('stride_variable')
        self.assertEqual(rows['x']['reason'], 'cursor_stride:var vs 20')
        _, rows = self.plan('stride_step_one')
        self.assertEqual(rows['x']['reason'], 'cursor_stride:1 vs 20')
        _, rows = self.plan('indexed_by_variable')
        self.assertEqual(rows['x']['reason'], 'cursor_stride:1 vs 20')

    def test_stride_equal_to_record_size_steps_by_one_record(self):
        plans, rows = self.plan('stride_matches')
        self.assertEqual(rows['x']['reason'], '')
        out = T.apply_text(self.text, plans[0]['edits'])
        self.assertIn('Actor *x;', out)
        self.assertIn('x += 1;', out)
        self.assertIn('x->hp = 1;', out)

    def test_void_call_source_agrees_by_cast(self):
        plans, rows = self.plan('from_call_by_cast')
        r = rows['x']
        self.assertEqual((r['reason'], r['record'], r['vote']), ('', 'Actor', 'use_agreement'))
        self.assertEqual(r['use_votes'], {'casts': True, 'params': False})
        self.assertEqual(r['offsets'], {'fit': 1})
        out = T.apply_text(self.text, plans[0]['edits'])
        self.assertIn('Actor *x;', out)

    def test_void_call_source_agrees_by_parameter(self):
        _, rows = self.plan('from_call_by_param')
        r = rows['x']
        self.assertEqual((r['reason'], r['record'], r['vote']), ('', 'Actor', 'use_agreement'))
        self.assertEqual(r['use_votes'], {'casts': False, 'params': True})

    def test_onward_conflicts_name_the_callee_or_slot(self):
        _, rows = self.plan('from_call_conflict')
        self.assertEqual(rows['x']['reason'], 'onward_conflict:take_other')
        _, rows = self.plan('stored_conflict')
        self.assertEqual(rows['x']['reason'], 'stored_as:Other')
        _, rows = self.plan('stored_void_ok')
        self.assertEqual(rows['x']['reason'], '')

    def test_reuse_and_disagreeing_uses(self):
        _, rows = self.plan('reused_local')
        self.assertEqual(rows['x']['reason'], 'reused')
        _, rows = self.plan('votes_disagree')
        self.assertEqual(rows['x']['reason'], 'uses_disagree')
        self.assertEqual(rows['x']['records'], ['Actor', 'Other'])

    def test_reused_typed_source_next_to_a_member_load(self):
        # a typed source and a member load of another record: uses naming one record do not make one object
        _, rows = self.plan('typed_then_member')
        self.assertEqual(rows['x']['reason'], 'reused')
        _, rows = self.plan('typed_then_member', allow_untyped=True)
        self.assertEqual(rows['x']['reason'], '')

    def test_reused_member_chain_through_the_local(self):
        # two member loads (one kind), the second read through the local itself
        _, rows = self.plan('member_chain')
        self.assertEqual(rows['x']['reason'], 'reused')
        self.assertEqual(rows['x']['untyped_kinds'], {'member': 2})

    def test_reused_two_calls_of_one_kind(self):
        _, rows = self.plan('two_calls_of_one_kind')
        self.assertEqual(rows['x']['reason'], 'reused')

    def test_reused_two_parameters(self):
        _, rows = self.plan('two_params')
        self.assertEqual(rows['x']['reason'], 'reused')

    def test_reused_assignment_in_a_loop_branch_after_a_use(self):
        _, rows = self.plan('second_in_branch_after_use')
        self.assertEqual(rows['x']['reason'], 'reused')

    def test_reused_conditional_of_two_expressions(self):
        _, rows = self.plan('conditional_of_two')
        self.assertEqual(rows['x']['reason'], 'reused')
        _, rows = self.plan('conditional_same_value')
        self.assertEqual(rows['x']['reason'], '')

    def test_same_expression_twice_is_one_object_kind(self):
        _, rows = self.plan('same_call_twice')
        self.assertEqual(rows['x']['reason'], '')

    def test_self_advance_is_a_cursor(self):
        _, rows = self.plan('self_stepped')
        self.assertEqual(rows['x']['reason'], 'cursor_stride:4 vs 20')

    def test_view_member_past_the_record_end_refuses(self):
        _, rows = self.plan('view_past_the_end')
        self.assertEqual(rows['x']['reason'], 'beyond_record')

    def test_denylisted_record_is_refused_with_its_reason(self):
        _, rows = self.plan('legacy_record')
        self.assertTrue(rows['x']['reason'].startswith('denylist:legacy overlay'), rows['x']['reason'])

    def test_installed_callback_parameter_names_the_object(self):
        _, rows = self.plan('installed')
        self.assertEqual(rows['body']['reason'], 'callback_param:timer_cb')

    def test_raw_read_outside_the_record_refuses(self):
        _, rows = self.plan('offsets_inside_and_out')
        self.assertEqual(rows['x']['reason'], 'offset_beyond_record')
        self.assertEqual(rows['x']['offsets'], {'fit': 1, 'beyond': 1})

    def test_block_copy_template_is_not_a_record(self):
        _, rows = self.plan('block_copy')
        self.assertEqual(rows['x']['reason'], 'block_copy_record')

    def test_added_casts_beyond_the_removed_refuse(self):
        _, rows = self.plan('many_added_casts')
        self.assertEqual(rows['x']['reason'], 'not_net_negative')

    def test_pointee_holder_of_an_object(self):
        plans, rows = self.plan_holders('holder_of_object')
        self.assertEqual(rows['h']['reason'], '')
        self.assertEqual((rows['h']['record'], rows['h']['mode']), ('Gw', 'object'))
        out = T.apply_text(self.text, plans[0]['edits'])
        self.assertIn('Gw *h;', out)
        self.assertIn('h = &g_gw;', out)
        self.assertIn('ctx = h->draw;', out)
        self.assertIn('((Actor *)h->draw)->hp = 2;', out)     # a void * member read in place keeps its cast

    def test_index_zero_loads_the_typed_first_member(self):
        plans, rows = self.plan_holders('zero_index')
        self.assertEqual(rows['h']['reason'], '')
        self.assertEqual(rows['h']['pointee'], 'Other')
        out = T.apply_text(self.text, plans[0]['edits'])
        self.assertIn('Box *h = &box;', out)
        self.assertIn('Other *x = h->other;', out)
        self.assertIn('h->other->word = x->word;', out)

    def test_indexed_holder_requires_zero_and_exact_load_context(self):
        for f in ('nonzero_index', 'index_store', 'index_byte_walk', 'index_mismatch'):
            with self.subTest(f=f):
                plans, rows = self.plan_holders(f)
                self.assertEqual(plans, [])
                self.assertEqual(rows['h']['reason'], 'holder_use')

    def request(self, name, target='Actor', var='x', split='child'):
        f = 'src/a.c'
        plans, rows = self.plan(name)
        return T.requested_plans(self.unit, f, self.fns[name], plans, list(rows.values()),
                                 {(f, name, var): (target, split)})

    def test_split_integer_body_requires_dominated_pointer_uses(self):
        for f, init in [('split_body', 'NODE_BODY(h)'), ('split_typed', 'actor')]:
            plans, rows = self.request(f)
            self.assertEqual(rows[0]['reason'], '')
            out = T.apply_text(self.text, plans[0]['edits'])
            self.assertIn('Actor *child = ' + init + ';', out)
            if f == 'split_body':
                self.assertIn('child->hp = 1;', out)
                self.assertIn('take_void((u8 *)child + count);', out)
                self.assertIn('x = kind;', out)
            else:
                self.assertIn('a = child;', out)

    def test_split_rejects_repeated_pointer_assignment_after_scalar_use(self):
        for name in ('split_in_loop', 'split_nested_in_loop'):
            with self.subTest(name=name):
                plans, rows = self.request(name)
                self.assertEqual(rows[0]['reason'], 'loop_pointer_split')
                self.assertFalse(plans)
        self.assertEqual(self.request('scalar_in_loop')[1][0]['reason'], 'no_pointer_source')
        # Only the reads repeat here. The pointer is initialized once.
        plans, rows = self.request('split_before_loop')
        self.assertEqual(rows[0]['reason'], '')
        self.assertIn('child->hp = 2;', T.apply_text(self.text, plans[0]['edits']))

    def test_split_rejects_escapes_and_mixed_uses(self):
        for name, reason in [('split_loop', 'loop_carried'), ('split_escape', 'address_or_mutation'),
                             ('split_after', 'not_local_to_block'), ('split_conflict', 'conflicting_cast'),
                             ('split_wrong_step', 'not_body_step')]:
            with self.subTest(name=name):
                plans, rows = self.request(name)
                self.assertEqual(rows[0]['reason'], reason)
                self.assertFalse(plans)
        self.assertEqual(self.request('split_typed', 'Other')[1][0]['reason'], 'source_type_mismatch')
        self.assertEqual(self.request('split_typed', split='actor')[1][0]['reason'], 'name_in_use')

    def test_requests_filter_existing_plans_by_type(self):
        self.assertTrue(self.request('from_call_by_cast', split='')[0])
        self.assertFalse(self.request('from_call_by_cast', 'Other', split='')[0])
        self.assertEqual(self.request('from_call_by_cast', var='gone', split='')[1][0]['reason'], 'gone')

    def test_pointee_holder_of_a_pointer(self):
        plans, rows = self.plan_holders('holder_of_pointer')
        self.assertEqual((rows['h']['reason'], rows['h']['mode']), ('', 'pointer'))
        out = T.apply_text(self.text, plans[0]['edits'])
        self.assertIn('Actor **h = &actor_ring;', out)
        self.assertIn('(*h)->hp = 1;', out)
        self.assertIn('take_actor(*h);', out)

    def test_pointee_holder_used_as_a_value_refuses(self):
        _, rows = self.plan_holders('holder_used_otherwise')
        self.assertEqual(rows['h']['reason'], 'holder_use')

    def test_view_local_takes_the_source_record(self):
        plans, rows = self.plan('viewed')
        self.assertEqual(rows['v']['reason'], '')
        out = T.apply_text(self.text, plans[0]['edits'])
        self.assertIn('Actor *v = a;', out)
        self.assertIn('v->hp = 1;', out)
        self.assertIn('v->facing = v->hp;', out)
        _, rows = self.plan('viewed_bad')
        self.assertEqual(rows['v']['reason'], 'view_member_unmapped')    # s8 at 0x0C is no Actor member

    def test_union_paths(self):
        self.assertTrue(T.path_crosses_union(self.unit, 'Actor', 'scratch.parts.high'))
        self.assertTrue(T.path_crosses_union(self.unit, 'Actor', 'scratch.value'))
        self.assertFalse(T.path_crosses_union(self.unit, 'Actor', 'max_hp'))
        self.assertFalse(T.path_crosses_union(self.unit, 'Actor', 'next_header'))

    def test_apply_text_rejects_overlap(self):
        with self.assertRaises(ValueError):
            T.apply_text('abcdef', [(0, 3, 'x'), (2, 4, 'y')])
        self.assertEqual(T.apply_text('abcdef', [(0, 1, 'X'), (4, 4, '-')]), 'Xbcd-ef')


class NodeBodyPass(unittest.TestCase):
    """The post-fold pass on a retyped local: header + 0x20 stores become NODE_BODY(header member)."""

    def test_rewrites(self):
        if not shutil.which('clang'):
            self.skipTest('clang not available')
        tmp = Path(tempfile.mkdtemp(prefix='local-type-trial-'))
        try:
            (tmp / 'include').mkdir()
            (tmp / 'src').mkdir()
            (tmp / 'include/x.h').write_text(HEADER)
            (tmp / 'src/a.c').write_text(SOURCE.replace('void *actor;\n    void *slot;',
                                                        'Actor *actor;\n    void *slot;')
                                         .replace('    void *x;\n\n    x = actor_ring;',
                                                  '    Actor *x;\n\n    x = actor_ring;'))
            unit, err = A.clang_unit(tmp, 'src/a.c')
            self.assertIsNotNone(unit, err)
            text = unit.text('src/a.c')
            fns = {fn['name']: fn for _, fn in unit.functions({'src/a.c'})}
            got = []
            for name in ('walk', 'link'):
                for n, _ in A.walk(fns[name]):
                    if n.get('kind') == 'BinaryOperator' and n.get('opcode') == '=' and \
                            A.strip_parens(A.kids(n)[0]).get('kind') == 'DeclRefExpr':
                        r = T.node_body_source(unit, A.kids(n)[1], text)
                        if r:
                            got.append(r)
            spelled = sorted(r[0][2] for r in got)
            self.assertEqual(spelled, ['NODE_BODY(actor->next_header)', 'NODE_BODY(x->next_header)'])
        finally:
            shutil.rmtree(tmp, ignore_errors=True)


class RequestTests(unittest.TestCase):
    def test_a_function_gain_cannot_hide_a_second_local_without_a_gain(self):
        from unittest.mock import patch
        with tempfile.TemporaryDirectory() as td, patch.object(T, 'Prover') as prover:
            src = Path(td) / 'u.c'
            before = 'void f(void *a) { int *p; int b; p = (int *)a; }\n'
            src.write_text(before)
            prover.return_value.identical.return_value = (True, '')
            prover.return_value.warning_rises.return_value = {}

            def plan(var, old, new):
                start = before.index(old)
                return dict(func='f', var=var, type='Rec', scalar_reuse=0, split=var,
                            edits=[(start, start + len(old), new)])

            plans = [plan('a', '(int *)a', 'a'), plan('b', 'int b', 'int other')]
            result = T.prove_file(td, 'u.c', plans, None, lambda msg: None, min_gain=1, individual=True)
            self.assertEqual(result['dropped'], {'f:b': 'no_gain'})
            self.assertEqual([p['var'] for p in result['kept']], ['a'])
            self.assertEqual(src.read_text(), before.replace('(int *)a', 'a'))

    def test_overlapping_plans_leave_independent_edits_eligible(self):
        from unittest.mock import patch
        with tempfile.TemporaryDirectory() as td, patch.object(T, 'Prover') as prover:
            src = Path(td) / 'u.c'
            before = 'void f(void) { int abc, def; }\n'
            src.write_text(before)
            prover.return_value.identical.return_value = (True, '')
            prover.return_value.warning_rises.return_value = {}

            def plan(var, old):
                start = before.index(old)
                return dict(func='f', var=var, type='Rec', scalar_reuse=0, split=var,
                            edits=[(start, start + len(old), var)])

            plans = [plan('a', 'abc'), plan('b', 'bc'), plan('c', 'def')]
            result = T.prove_file(td, 'u.c', plans, None, lambda msg: None)
            self.assertEqual(result['dropped'], {'f:b': 'overlapping_edits'})
            self.assertEqual([p['var'] for p in result['kept']], ['a', 'c'])
            self.assertEqual(src.read_text(), 'void f(void) { int a, c; }\n')

    def test_only_unambiguous_reviewed_targets(self):
        header = 'file\tfunction\tlocal\ttype\tsplit\n'
        row = 'src/a.c\tf\tk\tTimer\tbody\n'
        with tempfile.TemporaryDirectory() as td:
            path = Path(td) / 'input.tsv'
            for data in (row, header + row * 2, header + row.replace('src/', 'src/../'),
                         header + row.replace('body', 'a+b'), header + row.replace('Timer', '')):
                path.write_text(data)
                with self.assertRaises(ValueError):
                    T.read_targets(path)

    def test_verified_subset_preserves_pointee_and_split(self):
        targets = {('src/a.c', 'f', 'h'): ('Actor', ''),
                   ('src/a.c', 'f', 'k'): ('Timer', 'body'),
                   ('src/b.c', 'g', 'h'): ('Other', '')}
        receipt = [dict(file='src/a.c', kept=[dict(func='f', var='h', type='Box'),
                                             dict(func='f', var='k', type='Timer')]),
                   dict(file='src/b.c', kept=[])]
        with tempfile.TemporaryDirectory() as td:
            path = Path(td) / 'verified.tsv'
            T.write_verified(path, targets, receipt)
            self.assertEqual(T.read_targets(path), {k: v for k, v in targets.items() if k[0] == 'src/a.c'})

    def test_physical_source_reuses_recipe_but_fragment_needs_discovery(self):
        from unittest.mock import patch
        import layout_compile_identity as identity
        rec = {'kind': 'row'}
        with patch.object(identity, 'capture_one', return_value={}), patch.object(T.F, 'physical_for') as discover:
            p = T.Prover(Path('.'), 'a.c', direct_recipe=rec)
            self.assertEqual(p.tus, {'a.c': rec})
            discover.assert_not_called()
            discover.return_value = ({'owner.c': rec}, {})
            p = T.Prover(Path('.'), 'fragment.c')
            self.assertEqual(p.tus, {'owner.c': rec})
            discover.return_value = ({}, {})
            with self.assertRaises(ValueError):
                T.Prover(Path('.'), 'missing.c')

    def test_prover_checks_variant_objects(self):
        from unittest.mock import patch
        import layout_compile_identity as identity
        base = dict(source='a.c', raw_sha256='r', canonical_assembly_sha256='a', canonical_object_sha256='o',
                    variant_raw_sha256={'copy': 'r1'})
        with patch.object(identity, 'capture_one', side_effect=[base, dict(base, variant_raw_sha256={'copy': 'r2'})]):
            p = T.Prover(Path('.'), 'a.c', direct_recipe={'kind': 'row'})
            self.assertEqual(p.identical(), (False, 'a.c'))


class HostCheck(unittest.TestCase):
    """The host-build warning check and the cast-gain filter (synthetic units only)."""

    def test_host_rises_names_function_and_class(self):
        before = {('a.c', 'f', '-Wint-conversion'): (1, 1, {})}
        after = {('a.c', 'f', '-Wint-conversion'): (1, 1, {}),
                 ('a.c', 'g', '-Wincompatible-pointer-types'): (1, 1, {}),
                 ('a.c', '', '-Wshadow'): (1, 1, {})}
        self.assertEqual(T.host_rises(before, after),
                         {'g': {'-Wincompatible-pointer-types'}, '': {'-Wshadow'}})
        # more sites at an old group, or a higher count at the same sites, also rises
        self.assertEqual(T.host_rises(before, {('a.c', 'f', '-Wint-conversion'): (2, 2, {})}),
                         {'f': {'-Wint-conversion'}})
        self.assertEqual(T.host_rises(before, {('a.c', 'f', '-Wint-conversion'): (1, 3, {})}),
                         {'f': {'-Wint-conversion'}})
        self.assertEqual(T.host_rises(before, {}), {})

    def test_gcc_unit_gains_an_incompatible_pointer_warning(self):
        gcc = shutil.which('gcc')
        if not gcc:
            self.skipTest('gcc not available')
        import lint_build as LB
        import lint_closure as LC
        tmp = Path(tempfile.mkdtemp(prefix='host-check-'))
        try:
            (tmp / 'src').mkdir()
            (tmp / 'port').mkdir()
            old = 'typedef struct A { int a; } A;\ntypedef struct B { int b; } B;\n' \
                  'extern void take_a(A *);\nvoid f(void *x) {\n    take_a(x);\n}\n'
            new = old.replace('void *x', 'B *x')
            (tmp / 'src/u.c').write_text(old)
            saved = LB.native_flags
            LB.native_flags = lambda port, root, version='gcc': ['-std=gnu99', '-Wall']
            try:
                before, bf = LC.lint_tree(tmp, ['src/u.c'], tmp / 'port', jobs=1)
                (tmp / 'src/u.c').write_text(new)
                after, af = LC.lint_tree(tmp, ['src/u.c'], tmp / 'port', jobs=1)
            finally:
                LB.native_flags = saved
            self.assertEqual((bf, af), ([], []))
            self.assertEqual(T.host_rises(LC.group_sites(before), LC.group_sites(after)),
                             {'f': {'-Wincompatible-pointer-types'}})
            self.assertEqual(T.host_rises(LC.group_sites(after), LC.group_sites(after)), {})
        finally:
            shutil.rmtree(tmp, ignore_errors=True)

    def test_functions_below_gain(self):
        before = ('void f(void *a) { int *p; p = (int *)a; *p = 1; *(int *)a = 2; }\n'
                  'void g(void *a) { int *p; p = (int *)a; *p = 1; }\n')
        after = ('void f(int *a) { int *p; p = a; *p = 1; *a = 2; }\n'
                 'void g(void *a) { int *p; p = (int *)a; *p = 1; }\n')
        self.assertEqual(T.functions_below_gain('src/u.c', before, after, {'f', 'g'}, 0), set())
        self.assertEqual(T.functions_below_gain('src/u.c', before, after, {'f', 'g'}, 1), {'g'})
        self.assertEqual(T.functions_below_gain('src/u.c', before, after, {'f', 'g'}, 3), {'f', 'g'})


if __name__ == '__main__':
    unittest.main()
