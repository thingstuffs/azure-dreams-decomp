#!/usr/bin/env python3
"""Tests for data_decl_retype.py (census verdicts, declaration rewrite, cast stripping)."""
import io
from pathlib import Path
import sys
import tempfile
import unittest
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import data_decl_retype as R  # noqa: E402


def tree(files):
    d = tempfile.TemporaryDirectory()
    root = Path(d.name)
    for rel, text in files.items():
        p = root / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(text)
    return d, root


HEADER = '''#ifndef T_H
#define T_H
typedef struct Handler { int a; } Handler;
extern unsigned char handler_table[];
extern void *slot_pointer;
extern short step_table[8];
extern int counter;
#endif
'''
SOURCE = '''#include "t.h"
void use_table(int i) {
    ((Handler *)handler_table)[i].a = 1;
    ((Handler *)handler_table)[0].a = 2;
}
void use_slot(void) {
    ((Handler *)slot_pointer)->a = 3;
}
void walk(int k) {
    int x = *(unsigned short *)((unsigned char *)step_table + k);
    counter = x;
}
void shadow(void) {
    int handler_table = 0;
    *(Handler *)&handler_table;
}
'''


class CensusTest(unittest.TestCase):
    def setUp(self):
        self.d, self.root = tree({'include/t.h': HEADER, 'src/t.c': SOURCE})

    def tearDown(self):
        self.d.cleanup()

    def rows(self):
        return {r['object']: r for r in R.census(self.root)}

    def test_array_cast_to_one_record_is_one_type_ready(self):
        r = self.rows()['handler_table']
        self.assertEqual(r['verdict'], 'one_type')
        self.assertEqual(r['object_type'], 'Handler[]')
        self.assertEqual(r['apply'], 'ready')
        self.assertEqual(r['casts'], 2)

    def test_pointer_object_takes_the_pointer_type(self):
        r = self.rows()['slot_pointer']
        self.assertEqual(r['object_type'], 'Handler*')
        self.assertEqual(r['apply'], 'ready')

    def test_byte_walk_is_no_evidence(self):
        self.assertEqual(self.rows()['step_table']['verdict'], 'no_evidence')

    def test_local_of_same_name_is_not_the_object(self):
        sites = self.rows()['handler_table']['sites']
        self.assertNotIn('src/t.c:15', sites)

    def test_apply_rewrites_declaration_and_strips_casts(self):
        plan = [r for r in R.census(self.root) if r['apply'] == 'ready']
        for r in plan:
            r['sites'] = r['sites']
        done = R.apply(self.root, [dict((k, str(v)) for k, v in r.items()) for r in plan], log=io.StringIO())
        self.assertEqual({d[0] for d in done}, {'handler_table', 'slot_pointer'})
        h = (self.root / 'include/t.h').read_text()
        self.assertIn('extern Handler handler_table[];', h)
        self.assertIn('extern Handler *slot_pointer;', h)
        c = (self.root / 'src/t.c').read_text()
        self.assertIn('    handler_table[i].a = 1;', c)
        self.assertIn('    slot_pointer->a = 3;', c)
        self.assertIn('(unsigned char *)step_table', c)


class ScalarReadTest(unittest.TestCase):
    def fixture(self, declarations, source):
        prefix = '''typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;
typedef s32 M2C_UNK;
void use(int);
void consume(s32 *);
void read(u8 *);
void word(u32 *);
#include "t.h"
'''
        d, root = tree({'include/t.h': declarations, 'src/t.c': prefix + source})
        self.addCleanup(d.cleanup)
        return root

    def test_uniform_word_reads_with_plain_counter_writes(self):
        header = 'extern s16 ticks;\nextern u8 values[];\nextern u8 ids[ ];\n'
        body = """\
void update(int i) {
    int count = *(u16 *)&ticks + 1;
    ticks = count;
    consume((s32 *)values);
    consume((s32 *)values);
    use(*(s16 *)(ids + (i * 2)));
    use(*(s16 *)(ids + (i << 1)));
    /* (s32 *)values */
}
"""
        root = self.fixture(header, body)
        names = {'ticks', 'values', 'ids'}
        self.assertEqual(set(R.sweep_scalars(root, names, log=io.StringIO())), names)
        self.assertTrue((root / 'src/t.c').read_text().endswith(body))
        R.sweep_scalars(root, names, True, io.StringIO())
        self.assertEqual((root / 'include/t.h').read_text(),
                         'extern u16 ticks;\nextern s32 values[];\nextern s16 ids[ ];\n')
        result = (root / 'src/t.c').read_text()
        self.assertIn('int count = ticks + 1;', result)
        self.assertIn('ticks = count;', result)
        self.assertEqual(result.count('consume(values);'), 2)
        self.assertEqual(result.count('use(ids[i]);'), 2)
        self.assertIn('/* (s32 *)values */', result)
        self.assertFalse(R.sweep_scalars(root, names, True, io.StringIO()))

    def test_other_occurrence_blocks_whole_object(self):
        for extra in ('use((u32 *)data);', 'use(data);', 'use((s32 *)data[1]);',
                      'use(*(s32 *)(data + (index * 2)));', 'use((s32 *)(data + offset));',
                      'int data = 1;', 'data[0] = 1;', '#define TABLE ((s32 *)data)',
                      'use((void *)(s32 *)data);', 'use(sizeof((s32 *)data));'):
            with self.subTest(extra=extra):
                source = 'void f(void) { use((s32 *)data);\n' + extra + '\n}\n'
                root = self.fixture('extern u8 data[];\n', source)
                self.assertFalse(R.sweep_scalars(root, {'data'}, True, io.StringIO()))
                self.assertTrue((root / 'src/t.c').read_text().endswith(source))

    def test_plain_use_on_declaration_line(self):
        root = self.fixture('extern u8 data[]; int v = data[0];\n',
                            'void f(void) { use((s32 *)data); }\n')
        self.assertFalse(R.scalar_plans(root, {'data'})[0])

    def test_sized_sign_change_preserves_extent_and_plain_writers(self):
        root = self.fixture('extern u16 table[ 5 ];\nextern u8 marks[];\n',
                            'void f(int i) {\n'
                            '    table[0] = 3;\n'
                            '    use(*(s16 *)table);\n'
                            '    marks[0] = marks[1] = marks[2] = 0;\n'
                            '    if (((s8 *)marks)[i]) ((s8 *)marks)[i] = 1;\n}\n')
        names = {'table', 'marks'}
        self.assertEqual(set(R.sweep_scalars(root, names, True, io.StringIO())), names)
        self.assertEqual((root / 'include/t.h').read_text(), 'extern s16 table[ 5 ];\nextern s8 marks[];\n')
        body = (root / 'src/t.c').read_text()
        self.assertIn('marks[0] = marks[1] = marks[2] = 0;', body)
        self.assertIn('use(*table);', body)
        self.assertNotIn('(s8 *)', body)

    def test_array_address_and_byte_table(self):
        root = self.fixture('extern u8 table[];\nextern M2C_UNK bytes;\n',
                            'void f(void) { word((u32 *)table); word((u32 *)&table); '
                            'read((u8 *)(&bytes)); read((u8 *)&bytes); }\n')
        names = {'table', 'bytes'}
        self.assertEqual(set(R.sweep_scalars(root, names, True, io.StringIO())), names)
        self.assertEqual((root / 'include/t.h').read_text(), 'extern u32 table[];\nextern u8 bytes[];\n')
        self.assertIn('word(table); word(table); read(bytes); read(bytes);', (root / 'src/t.c').read_text())

    def test_cast_must_agree_with_consumer(self):
        for use in ('word((s32 *)data);', 'int n = (s32 *)data;',
                    'u32 *p = (s32 *)data;', 'void untyped(); untyped((s32 *)data);'):
            with self.subTest(use=use):
                root = self.fixture('extern u8 data[];\n', 'void f(void) { ' + use + ' }\n')
                plans, held = R.scalar_plans(root, {'data'})
                self.assertFalse(plans)
                self.assertEqual(held['data'], 'consumer_type')

    def test_address_table_is_not_scalar_storage(self):
        for load in ('*(u32 *)data', '*(u32 *)(data + (i << 2))', '(s32)*(u32 *)data'):
            with self.subTest(load=load):
                body = 'void f(int i) { void *p = ' + load + '; use(*(u32 *)data); }\n'
                root = self.fixture('extern u8 data[];\n', body)
                self.assertEqual(R.scalar_plans(root, {'data'}), ({}, {'data': 'pointer_value'}))

    def test_follow_pointer_sums_through_the_access(self):
        root = self.fixture('extern M2C_UNK data;\n',
                            'void f(int i) { use(*((u8 *)&data + i)); *((u8 *)&data + 4) = 1; }\n')
        self.assertIn('data', R.sweep_scalars(root, {'data'}, True, io.StringIO()))
        self.assertIn('use(*(data + i)); *(data + 4) = 1;', (root / 'src/t.c').read_text())

    def test_descending_cursor_does_not_establish_an_array_base(self):
        for init in ('s32 *p = (s32 *)data;', 's32 *p; p = (s32 *)data;'):
            for step in ('p--;', '--p;', 'p -= 1;'):
                with self.subTest(init=init, step=step):
                    root = self.fixture('extern u8 data[];\n',
                                        'void f(void) { ' + init + ' use(*p); ' + step + ' }\n')
                    self.assertEqual(R.scalar_plans(root, {'data'}), ({}, {'data': 'descending_cursor'}))

    def test_sibling_cursor_is_distinct(self):
        root = self.fixture('extern u8 data[];\n',
                            'void f(s32 *p) { p--; { s32 *p = (s32 *)data; use(*p++); } }\n')
        self.assertIn('data', R.scalar_plans(root, {'data'})[0])

    def test_address_computation_is_not_a_load(self):
        for decl, use in (('M2C_UNK data', 'int sink = (u8 *)&data + 4;'),
                          ('M2C_UNK data', '*((u8 *)&data + 4) = 1;'),
                          ('M2C_UNK data', 'word((u8 *)&data + 4);'),
                          ('u8 data[]', 'use(sizeof *(s32 *)data);'),
                          ('u8 data[]', 'use(sizeof (*(s32 *)data + 1));'),
                          ('u8 data[]', 'int sink = &*(s32 *)data;'),
                          ('u8 data[]', '*(s32 *)data;')):
            with self.subTest(use=use):
                root = self.fixture('extern ' + decl + ';\n', 'void f(void) { ' + use + ' }\n')
                self.assertFalse(R.scalar_plans(root, {'data'})[0])

    def test_failed_including_unit_vetoes_verified_direct_use(self):
        import cast_fold

        root = self.fixture('extern u8 data[];\n', 'int f(void) { return *(s32 *)data; }\n')
        (root / 'src/module.c').write_text('#include "t.c"\n')
        config = root / 'config/overlays'
        config.mkdir(parents=True)
        (config / 'modules.json').write_text('{}')
        physical = {'src/t.c': None, 'src/module.c': None}
        parse = cast_fold.A.clang_unit

        def partial_scan(root, tu, recipe):
            if tu == 'src/module.c':
                return None, 'missing AST'
            return parse(root, tu, recipe)

        with mock.patch.object(cast_fold, 'physical_for', return_value=(physical, {})), \
                mock.patch.object(cast_fold.A, 'clang_unit', side_effect=partial_scan):
            self.assertEqual(R.scalar_plans(root, {'data'}), ({}, {'data': 'unparsed_unit'}))

    def test_symbol_alignment_and_size(self):
        root = self.fixture('extern u8 D_80000002[];\nextern u8 data[];\n',
                            'void f(void) { use((s32 *)D_80000002); use((s32 *)data); }\n')
        (root / 'config').mkdir()
        (root / 'config/slus_006.14.symbols.txt').write_text('data = 0x80000000; // size:6\n')
        plans, held = R.scalar_plans(root, {'D_80000002', 'data'})
        self.assertFalse(plans)
        self.assertEqual(held, {'D_80000002': 'unaligned_symbol', 'data': 'symbol_size'})

    def test_adjacent_keyword_survives(self):
        root = self.fixture('extern s16 ticks;\n', 'int f(void) { return*(u16 *)&ticks == 1; }\n')
        R.sweep_scalars(root, {'ticks'}, True, io.StringIO())
        self.assertIn('return ticks == 1;', (root / 'src/t.c').read_text())

    def test_refuse_storage_changes_and_unknown_reads(self):
        for decl, statement in (
                ('u8 data[8]', 'use((u32 *)data);'),
                ('const u8 data[]', 'use((u32 *)data);'),
                ('u8 *data', 'use((u32 *)data);'),
                ('u8 data[]', 'use((u8 *)data);'),
                ('u8 data[]', 'data[1] = 1; use((s32 *)data);'),
                ('u8 data[]', '(*(s32 *)data) = 12;'),
                ('s16 data[]', 'data[1]++; use((u16 *)data);'),
                ('u16 data[5]', 'use(*(s16 *)data); use(data[1]);'),
                ('M2C_UNK data', 'use((u8 *)&data); data = 0;'),
                ('M2C_UNK data', 'use((u8 *)&data); use((s8 *)&data);'),
                ('u8 data[];\nextern u8 data[]', 'use((u32 *)data);'),
                ('u16 data', 'use(*(s32 *)&data);'),
                ('s16 data', 'use(*(u16 *)&data); data++;'),
                ('s16 data', 'use(*(u16 *)&data); consume(&data);'),
                ('s16 data', 'use(*(u16 *)&data); n = data = -1;'),
                ('s16 data', 'data = 1;')):
            with self.subTest(decl=decl, statement=statement):
                root = self.fixture('extern ' + decl + ';\n', 'void f(void) { ' + statement + ' }\n')
                self.assertFalse(R.scalar_plans(root, {'data'})[0])


class StripTest(unittest.TestCase):
    def test_deref_of_cast_address(self):
        text, n = R.strip_casts('x = *(Rec *)&obj; y = ((Rec *)&obj)->m; p = (Rec *)&obj;', 'obj', 'Rec*')
        self.assertEqual(text, 'x = obj; y = obj.m; p = &obj;')
        self.assertEqual(n, 3)

    def test_call_and_condition_parentheses_kept(self):
        text, _ = R.strip_casts('if (obj) f(obj); g((Rec *)obj)->m;', 'obj', 'Rec*')
        self.assertEqual(text, 'if (obj) f(obj); g(obj)->m;')

    def test_other_names_untouched(self):
        text, n = R.strip_casts('p = (Rec *)objx; q = (Rec *)obj;', 'obj', 'Rec*')
        self.assertEqual(text, 'p = (Rec *)objx; q = obj;')
        self.assertEqual(n, 1)

    def test_declaration_rewrite_refuses_shared_statement(self):
        self.assertIsNone(R.retype_declaration('extern u8 a[], obj[];\n', 'obj', 'Rec[]'))
        self.assertEqual(R.retype_declaration('extern u8 obj[];\n', 'obj', 'Rec[]'), 'extern Rec obj[];\n')
        self.assertEqual(R.retype_declaration('extern int obj;\n', 'obj', 'short*'), 'extern s16 *obj;\n')


if __name__ == '__main__':
    unittest.main()
