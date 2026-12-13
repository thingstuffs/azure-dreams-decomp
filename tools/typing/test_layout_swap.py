"""Text-level pieces of the layout family swap: typedef removal, token renames, includes, member retype."""
from pathlib import Path
import tempfile
import unittest

from tools.typing import layout_swap as S


class TypedefSpanTests(unittest.TestCase):
    def test_removes_struct_typedef_with_trailing_comment(self):
        text = ('#include "common.h"\n\ntypedef struct S_80001234_0 {\n    u8 pad_00[0x8];\n    s32 unk_08;\n'
                '} S_80001234_0;   /* arg0 in f */\n\nvoid f(S_80001234_0 *p);\n')
        a, b = S.typedef_span(text, 'S_80001234_0')
        self.assertEqual(text[:a] + text[b:], '#include "common.h"\n\n\nvoid f(S_80001234_0 *p);\n')

    def test_nested_union_member_and_alias_typedef(self):
        text = 'typedef struct S_8000ABCD_1 {\n    union { s16 s; u16 u; } unk_00;\n} S_8000ABCD_1;\n'
        self.assertEqual(S.typedef_span(text, 'S_8000ABCD_1'), (0, len(text)))
        alias = 'x;\ntypedef ObjectFlags S_8000ABCD_2_pre;\ny;\n'
        a, b = S.typedef_span(alias, 'S_8000ABCD_2_pre')
        self.assertEqual(alias[:a] + alias[b:], 'x;\ny;\n')


class RenameTests(unittest.TestCase):
    def test_renames_tokens_not_comments_or_longer_names(self):
        text = '/* S_8000_0 view */ struct S_8000_0 *a = (S_8000_0 *)b; S_8000_01 c; "S_8000_0";\n'
        out = S.rename_tokens(text, 'S_8000_0', 'Thing')
        self.assertEqual(out, '/* S_8000_0 view */ Thing *a = (Thing *)b; S_8000_01 c; "S_8000_0";\n')

    def test_forward_declaration_goes_with_the_view(self):
        text = '#include "a.h"\nstruct S_8000_0;\nstruct S_8000_01;\nvoid f(struct S_8000_0 *p);\n'
        out = S.rename_tokens(S.drop_forward_declaration(text, 'S_8000_0'), 'S_8000_0', 'Thing')
        self.assertEqual(out, '#include "a.h"\nstruct S_8000_01;\nvoid f(Thing *p);\n')

    def test_add_include_after_last_include(self):
        text = '#include "common.h"\n#include "town/scene.h"\n\nint x;\n'
        out = S.add_include(text, 'shared/town_root.h')
        self.assertEqual(out, '#include "common.h"\n#include "town/scene.h"\n#include "shared/town_root.h"\n\nint x;\n')
        self.assertEqual(S.add_include(out, 'shared/town_root.h'), out)


class RetypeFieldTests(unittest.TestCase):
    def test_retypes_one_pointer_member(self):
        header = ('typedef struct Root {\n    /* 0x1C */ void *position; /* viewed as Position */\n'
                  '    /* 0x20 */ void *services;\n} Root;\n')
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'include/shared').mkdir(parents=True)
            (root / 'include/shared/root.h').write_text(header)
            spec = {'header': 'shared/root.h', 'struct': 'Root', 'field': 'position', 'type': 'Position *'}
            S.retype_field(root, spec)
            out = (root / 'include/shared/root.h').read_text()
        self.assertIn('/* 0x1C */ Position *position; /* viewed as Position */', out)
        self.assertIn('void *services;', out)
        self.assertEqual(spec['old_type'], 'void *')


class PlanSelectionTests(unittest.TestCase):
    def test_disjoint_plans_skip_nested_and_overlapping_edits(self):
        a = {'file': 'f.c', 'edits': [(0, 5, 'x'), (10, 12, 'y')]}
        nested = {'file': 'f.c', 'edits': [(20, 30, 'p'), (22, 25, 'q')]}
        overlap = {'file': 'f.c', 'edits': [(11, 14, 'z')]}
        other = {'file': 'g.c', 'edits': [(0, 5, 'x')]}
        self.assertEqual(S.disjoint_plans([a, nested, overlap, other]), [a, other])


class PointerSinkTests(unittest.TestCase):
    def test_later_anchor_does_not_justify_a_scalar_source(self):
        import shutil
        from unittest.mock import patch
        if not shutil.which('clang'):
            self.skipTest('clang unavailable')
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'include').mkdir()
            (root / 'src').mkdir()
            (root / 'include/common.h').write_text('')
            (root / 'include/r.h').write_text('typedef struct Rec { int value; } Rec;\n')
            src = root / 'src/u.c'
            text = """#include "r.h"
typedef struct V { int a; } V;
int f(Rec *x, int code) {
    V *v = code;
    v = (V *)x;
    return v->a;
}
"""
            family = dict(type='Rec', header='r.h', views=['src/u.c:V'], require_anchor=True)
            with patch.object(S.F, 'physical_for', return_value=({'src/u.c': None}, {})):
                for initial, reason in [('code', 'integer_pointer_source'), ('0', None)]:
                    src.write_text(text.replace('= code;', '= ' + initial + ';'))
                    _, decisions, _, errors, _ = S.plan(root, family, 1)
                    self.assertFalse(errors)
                    self.assertEqual(decisions[0]['evidence'], 'anchored')
                    self.assertEqual(decisions[0]['reason'], reason)

    def test_only_immediate_data_pointer_consumers(self):
        import shutil
        if not shutil.which('clang'):
            self.skipTest('clang unavailable')
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'include').mkdir()
            (root / 'src').mkdir()
            (root / 'include/common.h').write_text('')
            (root / 'include/r.h').write_text('typedef struct Rec { void *p; int *q; } Rec;\n')
            (root / 'src/u.c').write_text("""#include "r.h"
typedef struct V { int a; int b; } V;
void f(Rec *x) {
    char *p = ((V *)x)->a;
    int *q = (int *)((V *)x)->b;
    char *off = (char *)(((V *)x)->a + 2);
    int word = ((V *)x)->a;
    char *other = (char *)((V *)x)->b;
    void (*cb)(void) = (void (*)(void))((V *)x)->a;
    ((V *)x)->a = 0;
}
""")
            rec = S.shared_type(root, 'Rec', 'r.h')
            for enabled in (True, False):
                rec['pointer_sinks'] = enabled
                res = S.scan_tu((str(root), 'src/u.c', None, {'src/u.c:V': 'Rec'}, ['src/u.c'], {'Rec': rec}))
                self.assertFalse(res['error'])
                hits = [(u['line'], u['new']) for u in res['uses'] if u.get('ok')]
                self.assertEqual(hits, [(4, 'p'), (5, 'q')] if enabled else [])


    def test_local_only_transports_matched_pointer_fields(self):
        import shutil
        if not shutil.which('clang'):
            self.skipTest('clang unavailable')
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'include').mkdir()
            (root / 'src').mkdir()
            (root / 'include/common.h').write_text('')
            (root / 'include/r.h').write_text('typedef struct Rec { void *p; } Rec;\n')
            src = root / 'src/u.c'
            text = """#include "r.h"
typedef struct V { int a; } V;
void f(Rec *x, Rec *y) {
    int word;
    word = ((V *)x)->a;
    y->p = word;
    word = (int) ((V *)y)->a;
    x->p = word;
}
"""
            spec = 'src/u.c:V'
            rec = S.shared_type(root, 'Rec', 'r.h')

            def scan(code, enabled=True):
                src.write_text(code)
                rec['pointer_locals'] = enabled
                res = S.scan_tu((str(root), 'src/u.c', None, {spec: 'Rec'}, ['src/u.c'], {'Rec': rec}))
                self.assertFalse(res['error'])
                return [u for u in res['uses'] if u['kind'] == 'member']

            for change in ('word++;', 'word = 0;', 'int a = word;', 'int *alias = &word;', 'x->p = word + 1;'):
                self.assertFalse(any(u['ok'] for u in scan(text.replace('x->p = word;', change))))
            self.assertFalse(any(u['ok'] for u in scan(text, False)))
            self.assertFalse(any(u['ok'] for u in scan(text.replace('int word;', 'int word = 1;'))))
            uses = scan(text)
            self.assertEqual([u.get('pointer_local') for u in uses], ['word', 'word'])
            d = dict(file='src/u.c', name='V', type='Rec', files=['src/u.c'], accepted=True, uses=uses)
            S.apply(root, {'Rec': rec}, [d], {'src/u.c': ['Rec']}, root)
            got = src.read_text()
            self.assertIn('void *word;', got)
            self.assertIn('word = ((Rec *)x)->p;', got)
            self.assertIn('word = ((Rec *)y)->p;', got)
            self.assertNotIn('(int)', got)


class WordCopyTests(unittest.TestCase):
    def test_only_direct_same_offset_anchored_word_copy(self):
        import shutil
        if not shutil.which('clang'):
            self.skipTest('clang unavailable')
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'include').mkdir()
            (root / 'src').mkdir()
            (root / 'include/common.h').write_text('')
            (root / 'include/r.h').write_text('typedef struct Rec { int lo, hi; } Rec;\n')
            text = """#include "r.h"
typedef struct V { void *a; void *b; } V;
typedef struct W { void *c; void *d; } W;
void f(Rec *x, Rec *y, void *other) {
    ((V *)x)->a = ((W *)y)->c;
    ((V *)x)->a = ((W *)y)->d;
    ((V *)x)->a = ((W *)other)->c;
    ((V *)x)->a = other;
    other = ((V *)x)->a = ((W *)y)->c;
}
"""
            (root / 'src/u.c').write_text(text)
            assign = {'src/u.c:V': 'Rec', 'src/u.c:W': 'Rec'}
            rec = S.shared_type(root, 'Rec', 'r.h')
            for enabled in (True, False):
                rec['word_copies'] = enabled
                res = S.scan_tu((str(root), 'src/u.c', None, assign, ['src/u.c'], {'Rec': rec}))
                self.assertFalse(res['error'])
                hits = [u for u in res['uses'] if u.get('ok')]
                self.assertEqual([(u['line'], u['new']) for u in hits], [(5, 'lo')] * (2 if enabled else 0))
                self.assertEqual({u['copy_peer'] for u in hits}, set(assign) if enabled else set())

    def test_refusal_propagates_through_peers(self):
        decisions = [dict(view=v, accepted=True, evidence='anchored', uses=[dict(copy_peer=peer)])
                     for v, peer in [('A', 'B'), ('B', 'C'), ('C', 'D')]]
        S.guard_word_copies(decisions)
        self.assertFalse(any(d['accepted'] for d in decisions))


class DebtRiseTests(unittest.TestCase):
    def test_lists_rising_classes_with_the_falls_beside(self):
        before = {'f': {'pointer_casts': 2, 'generated_layouts': 1}, 'g': {'pointer_casts': 1}}
        after = {'f': {'pointer_casts': 3, 'generated_layouts': 0}, 'g': {'pointer_casts': 1}, 'h': {'goto': 1}}
        self.assertEqual(S.debt_rises(before, after), {
            'f': {'rises': {'pointer_casts': [2, 3]}, 'falls': {'generated_layouts': [1, 0]}},
            'h': {'rises': {'goto': [0, 1]}, 'falls': {}}})


if __name__ == '__main__':
    unittest.main()
