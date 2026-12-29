"""debt_check --macro-casts: a report of the casts file-local macro bodies add at each use site.

    python3 -m unittest tools/lint/test_debt_check.py
"""
from pathlib import Path
import contextlib
import io
import json
import os
import sys
import tempfile
import unittest
from unittest.mock import patch

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import debt_check as D  # noqa: E402

SOURCE = r'''
#define U8(p, o) (*(u8 *)((u8 *)(p) + (o)))
#define F(p, t, o) (*(t)((u8 *)(p) + (o)))
#define LIMIT 4
#define BASE ((u8 *)0x1F800000)
#define HEADER_FLAGS(p) U8(p, -2)

void use(ActorRecord *body, u8 *raw)
{
    U8(body, 0x9B) = 1;
    F(body, s16 *, 0x2A) = F((u8 *)raw, u16 *, 4);
    body->x = (s32)LIMIT;
    HEADER_FLAGS(body) |= 1;
    *(BASE + 4) = 0;
    body->U8 = 0;
}
#undef U8
#define U8 plain
void after(void)
{
    s32 U8 = 0;
}
'''


class MacroCastReport(unittest.TestCase):
    def test_cached_access_sites_summary(self):
        with tempfile.TemporaryDirectory() as td:
            path = Path(td) / 'access_sites.tsv'
            path.write_text('base_kind\tstatus\tagreement\n'
                            'named record\tmapped\t1\n'
                            'named record\tunmapped\t0\n'
                            'view\tmapped\t0\n')
            report = D.access_summary_from_sites(path)
        self.assertEqual((report['source_sites'], report['mapped'], report['agreement']),
                         (3, 2, 1))
        self.assertEqual(report['source_by_kind']['named record'], 2)
        self.assertIn('1/2\t50.00%', D.access_report_lines(report)[0])

    def test_access_summary_is_report_only(self):
        lines = D.access_report_lines({'source_sites': 8, 'mapped': 4, 'agreement': 3,
                                       'by_kind': {'view': 1, 'named record': 3},
                                       'source_by_kind': {'view': 4, 'named record': 4}})
        self.assertIn('3/4\t75.00%', lines[0])
        self.assertIn('4/8', lines[1])
        self.assertIn('1/4\t25.00%', next(line for line in lines if 'view coverage' in line))

    def scopes(self, text, flag):
        return D.analyze('src/test/example.c', text, flag)['scopes']

    def test_counts_per_use(self):
        use = self.scopes(SOURCE, True)['use#1']
        hidden = use['macro_casts']
        # U8: 2; F twice: 2 each (the type argument is a pointer cast once substituted);
        # HEADER_FLAGS: 0 of its own + nested U8 2; BASE: 1; LIMIT and member `->U8` add nothing
        self.assertEqual(hidden['macro:U8'], 2)
        self.assertEqual(hidden['macro:F'], 4)
        self.assertEqual(hidden['macro:HEADER_FLAGS'], 2)
        self.assertEqual(hidden['macro:BASE'], 1)
        self.assertEqual(hidden['macro_casts'], 9)
        self.assertEqual(hidden['macro_uses'], 5)
        # `(u8 *)raw` is written at the use site: a counted cast, not a hidden one
        self.assertEqual(use['counts']['pointer_casts'], 1)

    def test_undef_and_redefinition(self):
        after = self.scopes(SOURCE, True)['after#1']
        self.assertEqual(after['macro_casts'], {})

    def test_counted_classes_unchanged(self):
        plain = self.scopes(SOURCE, False)
        report = self.scopes(SOURCE, True)
        for key in plain:
            self.assertEqual(plain[key]['counts'], report[key]['counts'])
            self.assertNotIn('macro_casts', plain[key])

    def test_census_outputs(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'src/test').mkdir(parents=True)
            (root / 'src/test/example.c').write_text(SOURCE)
            plain = D.census(root)
            report = D.census(root, macro_casts=True)
            self.assertEqual(plain['by_class'], report['by_class'])
            self.assertNotIn('macro_casts_report', plain)
            self.assertEqual(report['macro_casts_report']['casts'], 9)
            self.assertEqual(report['macro_casts_report']['uses'], 5)
            D.write_outputs(root / 'out', report)
            rows = (root / 'out/debt_macro_casts.tsv').read_text().splitlines()
            self.assertEqual(rows[1].split('\t')[:6], ['src/test/example.c', 'use#1', '8', '1', '9', '5'])
            D.write_outputs(root / 'plain', plain)
            self.assertFalse((root / 'plain/debt_macro_casts.tsv').exists())

    def test_summary_cache_uses_content_and_invalidates_on_header_change(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'src/test').mkdir(parents=True)
            (root / 'include').mkdir()
            source = root / 'src/test/example.c'
            header = root / 'include/example.h'
            source.write_text('#include "example.h"\nvoid f(void) { }\n')
            header.write_text('#define MARK 1\n')
            cache = root / 'out/cache'
            original = D.analyze
            with patch.object(D, 'analyze', wraps=original) as analyze:
                first = D.census(root, ['src/test/example.c'], True, cache)
                second = D.census(root, ['src/test/example.c'], True, cache)
                self.assertEqual(first, second)
                self.assertEqual(analyze.call_count, 1)
                header.write_text('#define MARK 2\n')
                D.census(root, ['src/test/example.c'], True, cache)
                self.assertEqual(analyze.call_count, 2)
                source.write_text('#include "example.h"\nvoid f(void) { int x; }\n')
                D.census(root, ['src/test/example.c'], True, cache)
                self.assertEqual(analyze.call_count, 3)

    def test_an_include_is_looked_up_from_the_folder_of_the_file_that_names_it(self):
        """Two folders each have a kind.h, and one source in each includes it: each gets its own, whichever comes first."""
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            for name, body in (('one', '((char *)(x))'), ('two', '(x)')):
                (root / 'include' / name).mkdir(parents=True)
                (root / 'src' / name).mkdir(parents=True)
                (root / 'include' / name / 'kind.h').write_text('#define VIEW(x) %s\n' % body)
                (root / 'include' / name / 'all.h').write_text('#include "kind.h"\n')
                (root / 'src' / name / 'use.c').write_text(
                    '#include "%s/all.h"\nvoid use(void *p) { take(VIEW(p)); }\n' % name)
            rows = D.census(root, macro_casts=True)['by_function']
            self.assertEqual([rows['src/%s/use.c' % name]['use#1']['header_macro_casts'].get('casts', 0)
                              for name in ('one', 'two')], [1, 0])

    def test_reachable_header_macros_and_local_shadow(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'include/shared').mkdir(parents=True)
            (root / 'src/test').mkdir(parents=True)
            (root / 'include/shared/object_node.h').write_text('''
#define NODE_HEADER(body) ((ObjectNodeHeader *)(body) - 1)
#define NODE_BODY(node) ((void *)((ObjectNodeHeader *)(node) + 1))
#define H_FWD(body) NODE_HEADER(body)
#define HEADER_BASE ((u8 *)0)
''')
            (root / 'include/nested.h').write_text('#include "shared/object_node.h"\n')
            (root / 'src/test/example.c').write_text('''
#include "nested.h"
#define WRAP(body) H_FWD(body)
void use(void *body, void *node) {
    NODE_HEADER(body);
    NODE_BODY(node);
    WRAP(body);
    HEADER_BASE;
    NODE_HEADER((u8 *)body);
}
#undef NODE_HEADER
#define NODE_HEADER(body) (body)
void shadow(void *body) { NODE_HEADER(body); }
''')
            report = D.census(root, macro_casts=True)
            self.assertEqual(report['header_macro_casts_report']['casts'], 6)
            self.assertEqual(report['header_macro_casts_report']['uses'], 5)
            self.assertEqual(report['macro_casts_report']['casts'], 0)
            self.assertEqual(report['by_class']['pointer_casts'], 1)
            self.assertEqual(report['by_function']['src/test/example.c']['shadow#1']['header_macro_casts'], {})
            baseline = D.baseline_record(report)
            self.assertEqual(baseline['report_counts'],
                             {'file_local_macro_casts': 0, 'header_macro_casts': 6,
                              'signedness_unions': 0, 'unions_total': 0,
                              'generic_index_views': 0,
                              'address_named_types': 0,
                              'source_local_single_function_types': 0})
            D.validate_baseline(json.loads(D.baseline_text(baseline)))
            D.write_outputs(root / 'out', report)
            rows = (root / 'out/debt_header_macro_casts.tsv').read_text().splitlines()
            self.assertEqual(len(rows), 2)
            self.assertIn('NODE_HEADER=2', rows[1])


class BytesMarkerScope(unittest.TestCase):
    def test_control_statement_marker_exempts_only_its_condition(self):
        text = ('int f(int *p, int **q) {\n'
                '    /* BYTES: retail compares the pair as one halfword */\n'
                '    if (*(unsigned short *)p == 1) {\n'
                '        *(char **)q = 0;\n'
                '        goto done;\n'
                '    }\n'
                'done:\n'
                '    return 0;\n'
                '}\n')
        result = D.analyze('src/test/example.c', text)
        counts = result['scopes']['f#1']['counts']
        self.assertEqual(counts.get('pointer_casts', 0), 1)  # the body cast still counts; the condition cast is exempt
        self.assertEqual(counts.get('goto', 0), 1)
        self.assertEqual(result['markers'], 1)


class SignViewRatchet(unittest.TestCase):
    def test_generic_index_views_are_code_only_and_ratchet(self):
        source = '''
void use(ScratchPad *p, Record *r) {
    p->sw[2] = p->h[1];
    r->bytes[0] = 1;
    // p->b[0]
    const char *s = "r->bytes[3]";
}
'''
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'src/test').mkdir(parents=True)
            path = root / 'src/test/views.c'
            path.write_text(source)
            report = D.census(root, macro_casts=True)
            self.assertEqual(report['generic_index_views_report']['count'], 3)
            baseline = D.baseline_record(report)
            self.assertEqual(D.check_baseline(report, baseline), [])
            path.write_text(source.replace('p->sw[2]', 'p->sw[2] + p->b[0]'))
            changed = D.census(root)
            self.assertTrue(any('generic_index_views 4 > baseline 3' in p
                                for p in D.check_baseline(changed, baseline)))

    def test_generic_index_covers_dot_members_and_ints(self):
        source = 'p.b[0] = p.w[1] + p.Ints[2] + Ints[3]; // p.b[4]\n'
        self.assertEqual(D.generic_index_views(source), 4)
        self.assertEqual(D.generic_index_views('a->unk_B4.signed_bytes[2] = p.signed_halves[1];\n'), 2)

    def test_named_signedness_views_count(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'src/test').mkdir(parents=True)
            (root / 'include').mkdir()
            (root / 'src/test/named.c').write_text('''
void use(Pos *p) {
    p->x.unsigned_parts.integer = 1;
    p->y.signed_halves.low = p->z.unsigned_word;
    p->parts.camera = 2;
    // p->x.unsigned_parts.fraction
}
''')
            report = D.census(root)
            self.assertEqual(report['by_class']['sign_views'], 3)
            self.assertEqual(report['sign_views_report']['named_sign_views'], 3)

    def test_local_externs_split(self):
        text = ('extern s32 named_value;\nextern s32 D_80012345;\nextern void named_call(s32 x);\n'
                'extern void func_80012345();\nvoid unqualified_proto(void);\nextern void (*callback)(void);\n'
                'extern s32 mixed_value, mixed_call(void);\nextern s32 defined_here = 1;\n'
                'extern u8 aligned_table[4] __attribute__((aligned(4)));\n'
                'void body(void)\n{\n    extern s32 D_80099999;\n    named_call(0);\n}\n')
        res = D.analyze('src/a.c', text)
        self.assertEqual(sum(r['counts']['local_externs'] for r in res['scopes'].values()), 9)
        self.assertEqual(res['extern_split'], dict(named_data=3, D_data=2, named_functions=2, func_functions=1,
                                                   mixed=1))
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'src').mkdir()
            (root / 'src/a.c').write_text(text)
            summary = D.census(root)
            self.assertEqual(summary['local_externs_split_report']['named_data'], 3)
            self.assertEqual(sum(v for k, v in summary['local_externs_split_report'].items() if k != 'note'),
                             summary['by_class']['local_externs'])
            self.assertNotIn('local_externs_split_report', D.baseline_record(summary))

    def test_report_cache_dir_is_outside_tracked_out(self):
        root = Path('/r')
        with patch.dict(os.environ, {}, clear=False):
            os.environ.pop('XDG_CACHE_HOME', None)
            self.assertEqual(D.report_cache_dir(root), root / 'build/debt_report_cache')
            self.assertEqual(D.report_cache_dir(root, Path('/c')), Path('/c'))
            os.environ['XDG_CACHE_HOME'] = '/xdg'
            self.assertEqual(D.report_cache_dir(root).parent, Path('/xdg/debt_check'))

    def test_summary_does_not_create_out(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'src/test').mkdir(parents=True)
            (root / 'include').mkdir()
            (root / 'src/test/a.c').write_text('void f(void) { }\n')
            with patch.dict(os.environ, {}, clear=False):
                os.environ.pop('XDG_CACHE_HOME', None)
                with contextlib.redirect_stdout(io.StringIO()):
                    D.main(['--root', str(root), '--out', str(root / 'build/debt'), '--summary'])
            self.assertFalse((root / 'out').exists())
            self.assertTrue((root / 'build/debt_report_cache').is_dir())

    def test_views_union_labels_and_new_site(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'src/test').mkdir(parents=True)
            (root / 'include').mkdir()
            (root / 'src/test/views.c').write_text('''
void use(View *v) {
    v->a.s = v->a.u;
    v->as_s16 = v->whole;
    v->halves = v->signed_bytes;
    // v->not_code.s
}
''')
            header = root / 'include/views.h'
            header.write_text('''
typedef struct V {
    union { u16 s; s16 u; } inverted;
    union { s16 s; s16 u; } repeated;
    union { s16 s; u16 u; } correct;
} V;
''')
            report = D.census(root, macro_casts=True)
            self.assertEqual(report['by_class']['sign_views'], 6)
            self.assertEqual(report['sign_views_report']['s_u'], 2)
            self.assertEqual(report['sign_views_report']['as_signedness'], 1)
            self.assertEqual(report['sign_views_report']['other_width_views'], 3)
            self.assertEqual(report['signedness_unions_report']['count'], 2)
            self.assertEqual(report['union_definitions_report']['count'], 3)
            self.assertEqual({r['site'] for r in report['bad_label_unions']},
                             {'include/views.h::V.inverted#1', 'include/views.h::V.repeated#1'})
            baseline = D.baseline_record(report)
            self.assertEqual(D.check_baseline(report, baseline), [])
            header.write_text(header.read_text().replace('} V;',
                              '    union { u16 s; s16 u; } newly_bad;\n} V;'))
            changed = D.census(root)
            self.assertTrue(any('newly_bad' in p for p in D.check_baseline(changed, baseline)))
            self.assertTrue(any('signedness_unions 3 > baseline 2' in p
                                for p in D.check_baseline(changed, baseline)))
            self.assertTrue(any('unions_total 4 > baseline 3' in p
                                for p in D.check_baseline(changed, baseline)))

    def test_char_spelled_unions_are_signedness_unions(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / 'src/test').mkdir(parents=True)
            (root / 'include').mkdir()
            (root / 'src/test/use.c').write_text('void f(void) {}\n')
            (root / 'include/chars.h').write_text('''
typedef struct C {
    union { char s; unsigned char u; } plain;
    union { signed char s; u8 u; } spelled;
    union { unsigned char a; u8 b; } same;
} C;
''')
            report = D.census(root)
            self.assertEqual(report['signedness_unions_report']['count'], 2)
            self.assertEqual(report['union_definitions_report']['count'], 3)

    def test_a_pointer_member_has_no_signedness(self):
        def count(members):
            signedness, bad = D.union_sites('include/test.h', 'typedef union V { %s } V;' % members)
            return len(signedness), [reason for site in bad for reason in site['reasons']]
        self.assertEqual(count('char *text; u8 bytes[4];'), (0, []))
        self.assertEqual(count('u8 byte; char (*read)(void);'), (0, []))
        self.assertEqual(count('s16 *steps[2]; u16 half;'), (0, []))
        self.assertEqual(count('char *text; u8 *bytes;'), (0, ['pointer_pun']))
        self.assertEqual(count('char *text; u8 byte; s8 step;')[0], 1)
        self.assertEqual(count('s8 steps[4]; u8 bytes[4];')[0], 1)
        self.assertEqual(count('u8 bytes[4]; s8 step;')[0], 1)
        self.assertEqual(count('s16 v[2*4]; u16 u[8];')[0], 1)        # a product, no pointer
        self.assertEqual(count('s16 *v[2*4]; u16 u[8];')[0], 0)

    def test_relabelling_retires_a_known_bad_site(self):
        text = 'typedef struct V { union { u16 s; s16 u; } field; } V;'
        _, bad = D.union_sites('include/test.h', text)
        self.assertEqual(len(bad), 1)
        _, fixed = D.union_sites('include/test.h', text.replace('u16 s; s16 u', 'u16 u; s16 s'))
        self.assertEqual(fixed, [])

    def test_bad_label_key_survives_earlier_same_named_retirement(self):
        text = '''
typedef struct First { union { u16 s; s16 u; } field; } First;
typedef struct Second { union { u16 s; s16 u; } field; } Second;
'''
        _, before = D.union_sites('include/test.h', text)
        _, after = D.union_sites('include/test.h', text.replace(
            'typedef struct First { union { u16 s; s16 u; } field; } First;',
            'typedef struct First { u16 field; } First;'))
        self.assertEqual(before[1]['site'], after[0]['site'])
        self.assertEqual(after[0]['site'], 'include/test.h::Second.field#1')

    def test_bad_label_key_includes_nested_member_path(self):
        text = '''
typedef struct Outer {
    struct { union { u16 s; s16 u; } field; } first;
    struct { union { u16 s; s16 u; } field; } second;
} Outer;
'''
        _, before = D.union_sites('include/test.h', text)
        _, after = D.union_sites('include/test.h', text.replace(
            'struct { union { u16 s; s16 u; } field; } first;',
            'struct { u16 field; } first;'))
        self.assertEqual(before[1]['site'], after[0]['site'])
        self.assertEqual(after[0]['site'], 'include/test.h::Outer.second.field#1')

    def test_different_array_types_are_not_duplicates(self):
        text = 'union { u8 small[2]; u8 large[4]; } bytes;'
        _, bad = D.union_sites('include/test.h', text)
        self.assertEqual(bad, [])

    def test_pointer_and_function_pointer_labels(self):
        text = '''
union { void *s; u8 *u; } data;
union { void (*s)(); void (*handler)(); } callback;
union { s16 *s; u16 *u; } signed_pointers;
union { u8 *p; u32 *p2; } ribbon;
'''
        _, bad = D.union_sites('include/test.h', text)
        self.assertEqual({row['site'] for row in bad},
                         {'include/test.h::test.data#1', 'include/test.h::test.callback#1',
                          'include/test.h::test.signed_pointers#1', 'include/test.h::test.ribbon#1'})
        self.assertIn('pointer_s', bad[0]['reasons'])
        self.assertIn('pointer_pun', bad[-1]['reasons'])

    def test_view_inventory_counts_aliases_and_function_users(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'src/test').mkdir(parents=True)
            (root / 'include').mkdir()
            (root / 'include/types.h').write_text('typedef struct { int x; } Rec_D_80001234;\n')
            (root / 'src/test/views.c').write_text('''
typedef struct { int x; } LocalView;
typedef union { int x; float f; } SharedView;
typedef struct { int x; } B22_8000ABCD;
void first(void) { LocalView a; SharedView b; B22_8000ABCD c; }
void second(void) { SharedView b; }
''')
            report = D.census(root)
            self.assertEqual(report['view_inventory_report']['address_named_types'], 2)
            self.assertEqual(report['view_inventory_report']['source_local_single_function_types'], 1)
            by_name = {row['name']: row for row in report['typedef_view_sites']}
            self.assertEqual(by_name['LocalView']['users'], ['first#1'])
            self.assertEqual(by_name['SharedView']['users'], ['first#1', 'second#1'])


class UnionInventory(unittest.TestCase):
    def setUp(self):
        self.row = {'id': 'src/test.c::V.x', 'members': [{'name': 's', 'type': 's16'}],
                    'status': 'unproven', 'evidence': 'lexical'}
        self.base = {'count': 1, 'ids': [self.row['id']]}

    def test_baseline_ids_length(self):
        bad = dict(self.base, ids=[])
        self.assertTrue(any('ids length' in p for p in D.check_union_inventory([self.row], [self.row], bad)))

    def test_missing_nonretired_and_orphan(self):
        self.assertTrue(any('orphan non-retired' in p
                            for p in D.check_union_inventory([], [self.row], self.base)))
        retired = dict(self.row, status='retired')
        self.assertEqual(D.check_union_inventory([], [retired], self.base), [])

    def test_an_orphan_row_names_the_tool_that_retires_it(self):
        problems = D.check_union_inventory([], [self.row], self.base)
        self.assertIn('orphan non-retired ledger row: src/test.c::V.x (its union definition is gone: python3 '
                      'tools/typing/union_census.py --out ledger/unions.jsonl --retire-absent-field ID', problems[0])
        line = D.orphan_summary(problems)
        self.assertTrue(line.startswith('1 orphan union ledger row(s) whose union definition is gone: retire each with '
                                        '`python3 tools/typing/union_census.py --out ledger/unions.jsonl '
                                        "--retire-absent-field ID 'what replaced it'`"), line)
        self.assertTrue(line.endswith('first ID: src/test.c::V.x'))
        self.assertLess(line.index('--retire-absent-field'), 300 - len('first ID: src/test.c::V.x'))
        self.assertIsNone(D.orphan_summary(D.check_union_inventory([self.row], [self.row], self.base)))

    def test_live_candidate_and_missing_candidate(self):
        candidate = dict(self.row, status='retire_candidate')
        self.assertEqual(D.check_union_inventory([self.row], [candidate], self.base), [])
        self.assertTrue(any('orphan non-retired' in p for p in
                            D.check_union_inventory([], [candidate], self.base)))

    def test_reintroduction_uses_status_and_baseline_membership(self):
        retired = dict(self.row, status='retired', evidence='wording unrelated to retirement')
        self.assertTrue(any('retired union definition still present' in p for p in
                            D.check_union_inventory([self.row], [retired], self.base)))
        bad = {'count': 1, 'ids': ['src/test.c::Other.x']}
        self.assertTrue(any('retired union reintroduced' in p
                            for p in D.check_union_inventory([self.row], [retired], bad)))


INTEGER_POINTER_SOURCE = r"""
extern u8 table[];
extern s16 *heads[4];
extern s32 plain_count;
void *make(s32 n);
s32 target(void);
void use(u8 *base, s32 index, void *object, ActorRecord *actor)
{
    s32 count = 0;
    u8 *cursor = base, *other;
    u32 a = (u32)base;
    u32 b = (unsigned long)&count;
    s32 c = (s32)table + index;
    s32 d = (s32)(base + index);
    s32 e = (s32)((u8 *)object + 4);
    s32 f = (s32)heads[1];
    s32 g = (s32)heads[1][0];
    s32 h = (s32)count;
    s32 i = (s32)plain_count;
    s32 j = (s32)actor->x;
    s32 k = (s32)((ActorRecord *)object)->x;
    s32 l = (u32)(index * 6) + (unsigned long)cursor;
    s32 m = (s32)make(1);
    s32 n = (s32)target;
    s32 o = (s32)"text";
    s32 p = (u8)base;
    other = (u8 *)(unsigned long)base;
    /* BYTES: scheduling needs the integer form */
    s32 q = (s32)base;
}
"""


class IntegerPointerCasts(unittest.TestCase):
    def operands(self, text):
        return [row['operand'].replace(' ', '') for row in D.analyze('src/test.c', text)['integer_pointer_casts']]

    def test_pointer_operands_are_counted(self):
        found = self.operands(INTEGER_POINTER_SOURCE)
        self.assertEqual(found, ['base', '&count', 'table', '(base+index)', '((u8*)object+4)', 'heads[1]',
                                 'cursor', 'target', '"text"', 'base'])

    def test_value_operands_are_not_counted(self):
        found = self.operands(INTEGER_POINTER_SOURCE)
        for value in ('heads[1][0]', 'count', 'plain_count', 'actor->x', 'make(1)'):
            self.assertNotIn(value, found)
        self.assertFalse(any(v.startswith('((ActorRecord*)object)') for v in found))

    def test_only_integer_casts_count(self):
        self.assertEqual(self.operands('void f(u8 *p) { u8 *q = (u8 *)p; s16 *r = (s16 *)(p + 2); }'), [])

    def test_bytes_marker_exempts_the_adjacent_site(self):
        line = 1 + [i for i, text in enumerate(INTEGER_POINTER_SOURCE.splitlines()) if 's32 q =' in text][0]
        rows = D.analyze('src/test.c', INTEGER_POINTER_SOURCE)['integer_pointer_casts']
        self.assertNotIn(line, [row['line'] for row in rows])
        bare = INTEGER_POINTER_SOURCE.replace('/* BYTES: scheduling needs the integer form */\n', '')
        rows = D.analyze('src/test.c', bare)['integer_pointer_casts']
        self.assertIn(line - 1, [row['line'] for row in rows])

    def test_names_resolve_per_function(self):
        text = 'void a(u8 *p) { s32 x = (s32)p; }\nvoid b(s32 p) { s32 y = (s32)p; }\n'
        rows = D.analyze('src/test.c', text)['integer_pointer_casts']
        self.assertEqual([(r['function'], r['line']) for r in rows], [('a#1', 1)])

    def test_report_is_not_a_ratcheted_class(self):
        self.assertNotIn('integer_pointer_casts', D.CLASSES)

    def test_census_reports_count_and_files(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'src').mkdir()
            (root / 'include').mkdir()
            (root / 'src/a.c').write_text('void a(u8 *p) { s32 x = (s32)p; }\n')
            (root / 'src/b.c').write_text('void b(s32 p) { s32 x = (s32)p; }\n')
            summary = D.census(root)
            report = summary['integer_pointer_casts_report']
            self.assertEqual((report['count'], report['files']), (1, 1))
            self.assertEqual(summary['by_class']['pointer_casts'], 0)
            out = root / 'out'
            D.write_outputs(out, summary)
            rows = (out / 'debt_integer_pointer_casts.tsv').read_text().splitlines()
            self.assertEqual(rows[1].split('\t')[:3], ['src/a.c', '1', 'a#1'])


class FixedWidthCopies(unittest.TestCase):
    TEXT = ('void f(u8 *d, u32 *s)\n{\n    memcpy(d, s, 4);\n    /* memcpy(d, s, 8); */\n'
            '    __builtin_memcpy(&d[4], s, 4); // memcpy(\n    copy_memcpy(d);\n}\n')

    def test_code_lines_only(self):
        self.assertEqual(D.fixed_width_copy_lines(self.TEXT), [3, 5])
        self.assertEqual(D.fixed_width_copy_lines('#define C(d, s) memcpy(d, s, 4)\n/*\nmemcpy(a, b, 2);\n*/\n'), [])

    def test_report_is_not_a_ratcheted_class(self):
        self.assertNotIn('fixed_width_copies', D.CLASSES)

    def test_census_counts_sources_and_headers_per_file(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'src').mkdir()
            (root / 'include').mkdir()
            (root / 'src/a.c').write_text(self.TEXT)
            (root / 'src/b.c').write_text('void b(void) {}\n')
            (root / 'include/c.h').write_text('void *memcpy(void *, const void *, unsigned int);\n')
            summary = D.census(root)
            report = summary['fixed_width_copies_report']
            self.assertEqual((report['count'], report['files']), (3, 2))
            self.assertEqual(summary['by_class']['pointer_casts'], 0)
            self.assertNotIn('fixed_width_copies', D.baseline_record(summary)['by_class'])
            out = root / 'out'
            D.write_outputs(out, summary)
            rows = (out / 'debt_fixed_width_copies.tsv').read_text().splitlines()
            self.assertEqual(rows, ['file\tfixed_width_copies\tlines', 'include/c.h\t1\t1', 'src/a.c\t2\t3,5'])



class FunctionPointerTypedefCasts(unittest.TestCase):
    """A cast spelled through a pointer typedef name counts like the spelled-out cast (owner 15 Dec 2026; object
    pointers too, amendment 12-15h)."""
    TEXT = ('typedef void (*LocalFn)(int);\n'
            'void f(Obj *o) { o->a = (LocalFn)o->raw; o->b = (void (*)(int))o->raw; o->c = (const LocalFn)g;\n'
            '  n = sizeof(LocalFn); call(LocalFn); }\n'
            'void k(Obj *o) {\n    /* BYTES: kept for the schedule */\n    o->a = (LocalFn)o->raw;\n}\n')

    def test_typedef_casts_count(self):
        scopes = D.analyze('src/test/example.c', self.TEXT)['scopes']
        self.assertEqual(scopes['f#1']['counts']['pointer_casts'], 3)
        self.assertEqual(scopes['k#1']['counts'].get('pointer_casts', 0), 0)    # inside a BYTES: span

    def test_names(self):
        self.assertEqual(D.fn_pointer_typedef_names(self.TEXT), {'LocalFn'})
        self.assertEqual(D.fn_pointer_typedef_names('/* typedef void (*Gone)(void); */ int x;'), set())
        self.assertEqual(D.fn_pointer_typedef_names('// typedef void (*Ghost)(int);\nint x;'), set())

    def test_typedef_forms(self):
        # amendment 12-15h: (* const N), every declarator, typedef-of-typedef chains (also of a header name)
        text = ('typedef void (* const CHandler)(int);\ntypedef void (*FnA)(int), (*FnB)(void);\n'
                'typedef FnA FnA2;\ntypedef const FnA2 FnA3, FnA4;\ntypedef HeadFn HeadAlias;\ntypedef int Plain;\n'
                'typedef Plain Plain2;\n')
        self.assertEqual(D.fn_pointer_typedef_names(text, frozenset({'HeadFn'})),
                         {'CHandler', 'FnA', 'FnB', 'FnA2', 'FnA3', 'FnA4', 'HeadAlias'})

    def test_typedef_cast_after_another_cast(self):
        text = ('typedef void (*Handler)(int);\n'
                'void f(Obj *o) { o->raw = (void *)(Handler)o->cb; o->n = (u32)(Handler)g; x = (y)(Handler); }\n')
        self.assertEqual(D.analyze('src/a.c', text)['scopes']['f#1']['counts']['pointer_casts'], 3)
        spelled = 'void f(Obj *o) { o->raw = (void *)(void (*)(int))o->cb; }\n'
        respelled = 'typedef void (*Handler)(int);\nvoid f(Obj *o) { o->raw = (void *)(Handler)o->cb; }\n'
        self.assertEqual(D.analyze('src/a.c', spelled)['scopes']['f#1']['counts']['pointer_casts'],
                         D.analyze('src/a.c', respelled)['scopes']['f#1']['counts']['pointer_casts'])

    def test_cast_only_typedef_in_c_file(self):
        text = 'typedef void (*OnlyCast)(void);\nvoid f(void *p) { call_it((OnlyCast)p); }\n'
        self.assertEqual(D.analyze('src/a.c', text)['scopes']['f#1']['counts']['pointer_casts'], 1)

    def test_object_pointer_typedefs(self):
        # ruling 12-15h: any pointer typedef counts as the pointer cast it spells (`(BytePtr)x` with typedef u8 *BytePtr)
        text = ('typedef u8 *BytePtr;\ntypedef struct Node { int a; } Node, *NodePtr;\ntypedef struct { int b; } *OnlyPtr;\n'
                'typedef BytePtr BytePtr2;\ntypedef int (*RowPtr)[4];\ntypedef u8 Byte, *Bytes, **BytesPtr;\n'
                'typedef u8 *ByteArray[4];\ntypedef Node Node2;\n'
                'void f(Obj *o) { p = (BytePtr)o->raw; q = (NodePtr)o->raw; r = (OnlyPtr)o->raw; s = (BytePtr2)o->raw;\n'
                '  t = (RowPtr)o->raw; u = (Bytes)o->raw; v = (BytesPtr)o->raw; w = (Byte)o->n; x = (Node2 *)o->raw; }\n')
        self.assertEqual(D.fn_pointer_typedef_names(text),
                         {'BytePtr', 'NodePtr', 'OnlyPtr', 'BytePtr2', 'RowPtr', 'Bytes', 'BytesPtr'})
        # seven typedef-spelled casts and the `*`-spelled (Node2 *) one; (Byte) is no pointer cast
        self.assertEqual(D.analyze('src/a.c', text)['scopes']['f#1']['counts']['pointer_casts'], 8)
        spelled = 'void f(Obj *o) { p = (u8 *)o->raw; }\n'
        respelled = 'typedef u8 *BytePtr;\nvoid f(Obj *o) { p = (BytePtr)o->raw; }\n'
        self.assertEqual(D.analyze('src/a.c', spelled)['scopes']['f#1']['counts']['pointer_casts'],
                         D.analyze('src/a.c', respelled)['scopes']['f#1']['counts']['pointer_casts'])

    def test_header_typedefs_follow_root(self):
        # the census reads header typedefs from its own root, not from the tree that holds the tool
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'include').mkdir()
            (root / 'src').mkdir()
            (root / 'include/new.h').write_text('typedef void (*BrandNewHandler)(int);\ntypedef BrandNewHandler Alias;\n')
            (root / 'src/a.c').write_text('void f(Obj *o) { o->cb = (BrandNewHandler)o->raw; o->d = (Alias)o->raw; }\n')
            summary = D.census(root, None, False, None)
            self.assertEqual(summary['by_class'].get('pointer_casts', 0), 2)


if __name__ == '__main__':
    unittest.main()
