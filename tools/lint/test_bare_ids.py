#!/usr/bin/env python3
"""Tests of tools/lint/bare_ids.py."""
import contextlib
import io
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import bare_ids as B  # noqa: E402

HEAD = 'void *give(s8 item_id, s8 item_kind, s8 amount);\nstruct S { void (*build)(int lot, int building_id); };\n'


class BareIds(unittest.TestCase):
    def found(self, source, header=HEAD):
        with tempfile.TemporaryDirectory() as d:
            self.tree(d, source, header)
            return [x[3:] for x in B.scan(d)]

    @staticmethod
    def tree(d, source, header=HEAD):
        for name, text in (('src/a.c', source), ('include/a.h', header)):
            p = Path(d) / name
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text(text)

    def test_argument_at_a_named_parameter(self):
        self.assertEqual(self.found('void f(void) {\n    give(2, ITEM_KIND_FRUIT, 9);\n}\n'), [('arg', 'give item_id=2')])

    def test_argument_of_a_table_member(self):
        self.assertEqual(self.found('void f(struct S *s) {\n    s->build(0x10,\n        TOWN_BUILDING_FOUNTAIN);\n}\n'),
                         [('arg', 'build lot=0x10')])

    def test_names_zero_and_other_parameters_pass(self):
        self.assertEqual(self.found('void f(void) {\n    give(ITEM_MEAT, ITEM_KIND_GOODS, 5);\n    give(0, 0, 0);\n}\n'), [])

    def test_compare_and_switch_over_a_person(self):
        source = ('int f(int person_id) {\n    if (person_id == 5) {\n        return 1;\n    }\n    switch (person_id) {\n'
                  '    case 0x34:\n        return 2;\n    case TOWN_PERSON_MIA:\n        return 3;\n    }\n    switch (step) {\n'
                  '    case 7:\n        return 4;\n    }\n    return 0;\n}\n')
        self.assertEqual(self.found(source), [('value', 'person_id == 5'), ('value', 'case 0x34:')])

    def test_member_subtype_and_kind_of_the_same_record(self):
        source = ('int f(struct E *item, struct T *tile) {\n    if (tile->kind == 3) {\n        return 1;\n    }\n'
                  '    return item->kind == 0xF && item->subtype != 2U;\n}\n')
        self.assertEqual(self.found(source), [('member', 'item->kind == 0xF'), ('member', 'item->subtype != 2U')])

    def test_item_put_together_by_bytes(self):
        source = ('int f(void) {\n    s8 item[2];\n    s8 other[2];\n\n    item[1] = 0x17;\n    item[0] = 5;\n    other[0] = 9;\n'
                  '    return get_item_buy_money(item);\n}\n')
        self.assertEqual(self.found(source), [('byte', 'item[1] = 0x17'), ('byte', 'item[0] = 5')])

    def test_byte_pointer_at_the_subtype(self):
        source = 'void f(struct A *a) {\n    u8 *p;\n\n    p = &a->carried_item.subtype;\n    p[1] = 0xE;\n    p[2] = 7;\n}\n'
        self.assertEqual(self.found(source), [('byte', 'p[1] = 0xE')])

    def test_comments_do_not_count(self):
        self.assertEqual(self.found('void f(int person_id) {\n    /* person_id == 5 */\n    g(person_id);\n}\n'), [])

    def run_main(self, d, *args):
        with contextlib.redirect_stdout(io.StringIO()) as out:
            rc = B.main(['--root', d, *args])
        return rc, out.getvalue()

    def test_known_places_only_shrink(self):
        source = 'int f(int lot) {\n    return lot == 4;\n}\n'
        with tempfile.TemporaryDirectory() as d:
            self.tree(d, source)
            self.assertEqual(self.run_main(d)[0], 1)
            known = Path(d) / B.KNOWN
            known.parent.mkdir(parents=True)
            known.write_text('file\troutine\ttext\tcount\treason\nsrc/a.c\tf\tlot == 4\t1\ta bound\n')
            self.assertEqual(self.run_main(d)[0], 0)
            self.tree(d, source.replace('lot == 4', 'lot == 4 || lot == 4'))
            self.assertEqual(self.run_main(d, '--write-known')[0], 1)
            self.tree(d, source.replace('4', 'TOWN_LOT_HOME'))
            self.assertEqual(self.run_main(d)[0], 1)
            self.assertEqual(self.run_main(d, '--write-known')[0], 0)
            self.assertEqual(known.read_text(), 'file\troutine\ttext\tcount\treason\n')


if __name__ == '__main__':
    unittest.main()
