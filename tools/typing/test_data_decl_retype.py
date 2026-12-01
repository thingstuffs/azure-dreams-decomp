#!/usr/bin/env python3
"""Tests for data_decl_retype.py (census verdicts, declaration rewrite, cast stripping)."""
from pathlib import Path
import sys
import tempfile
import unittest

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
        done = R.apply(self.root, [dict((k, str(v)) for k, v in r.items()) for r in plan], log=open('/dev/null', 'w'))
        self.assertEqual({d[0] for d in done}, {'handler_table', 'slot_pointer'})
        h = (self.root / 'include/t.h').read_text()
        self.assertIn('extern Handler handler_table[];', h)
        self.assertIn('extern Handler *slot_pointer;', h)
        c = (self.root / 'src/t.c').read_text()
        self.assertIn('    handler_table[i].a = 1;', c)
        self.assertIn('    slot_pointer->a = 3;', c)
        self.assertIn('(unsigned char *)step_table', c)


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
