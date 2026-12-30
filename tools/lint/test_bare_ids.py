#!/usr/bin/env python3
"""Tests of tools/lint/bare_ids.py."""
import contextlib
import io
from pathlib import Path
import subprocess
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

    def test_faults_of_a_list(self):
        row = ('src/a.c', 'f', 'lot == 4', 1, 'a bound')
        self.assertEqual(B.list_faults([row], 3), [])
        self.assertEqual(len(B.list_faults([row, row], 3)), 1)
        self.assertEqual(len(B.list_faults([row[:4] + (' ',)], 3)), 1)

    @staticmethod
    def git(d, *a):
        subprocess.run(['git', '-C', d, '-c', 'user.name=t', '-c', 'user.email=t@t', *a], check=True, capture_output=True)

    def base(self, d, *sources):
        """The tree of the revision HEAD: src/a.c, src/b.c ... with these texts"""
        self.git(d, 'init', '-q')
        self.now(d, *sources)
        self.git(d, 'add', '-A')
        self.git(d, 'commit', '-qm', 'base')

    def now(self, d, *sources):
        self.tree(d, sources[0] or '')
        for name, text in zip('abc', sources):
            (Path(d) / ('src/%s.c' % name)).write_text(text or '')
            if text is None:
                (Path(d) / ('src/%s.c' % name)).unlink()

    def test_a_list_that_grew(self):
        row = ('src/a.c', 'f', 'lot == 4', 1, 'a bound')
        moved, named, both, other = ('src/b.c',) + row[1:], ('src/a.c', 'g') + row[2:], ('src/b.c', 'g') + row[2:], row[:2] + ('lot == 5',) + row[3:]
        f, g = 'void f(int lot) { }\n', 'void g(int lot) { }\n'

        def faults(d, *rows):
            return len(B.grown(rows, [row], 3, B.renamed(d, 0, 1, 'HEAD')))
        with tempfile.TemporaryDirectory() as d:
            self.base(d, f)
            self.now(d, g)                                            # f is g now
            self.assertEqual([faults(d, row), faults(d), faults(d, named)], [0, 0, 0])
            self.assertEqual(faults(d, moved), 1)                     # src/a.c is still there
            self.assertEqual(faults(d, both), 1)
            self.assertEqual(faults(d, other), 1)                     # another text is another place
            self.assertEqual(faults(d, row[:3] + (2, 'x')), 1)
            self.assertEqual(faults(d, row, named), 1)
            self.now(d, g + f)
            self.assertEqual(faults(d, named), 1)                     # f is still there
            self.now(d, '/* once f */\n' + g)
            self.assertEqual(faults(d, named), 0)                     # a comment is no routine
            self.now(d, None, f)
            self.assertEqual([faults(d, moved), faults(d, both)], [0, 1])
            self.now(d, None, g)
            self.assertEqual([faults(d, both), faults(d, moved)], [0, 0])

    def test_a_deleted_routine_leaves_its_row_to_nobody(self):
        row = ('src/a.c', 'f', 'lot == 4', 1, 'a bound')
        f, g = 'void f(int lot) { }\n', 'void g(int lot) { }\n'

        def faults(d, file, name):
            return len(B.grown([(file, name) + row[2:]], [row], 3, B.renamed(d, 0, 1, 'HEAD')))
        with tempfile.TemporaryDirectory() as d:
            self.base(d, f + g, '/* h */\n')
            self.now(d, g, '')
            self.assertEqual(faults(d, 'src/a.c', 'g'), 1)            # g stood beside f
            self.now(d, None, f)
            self.assertEqual(faults(d, 'src/b.c', 'f'), 1)            # src/b.c stood beside src/a.c
            self.now(d, None, None, g)
            self.assertEqual(faults(d, 'src/c.c', 'g'), 1)            # the file is new, the routine is not
            self.now(d, None, None, 'void h(int lot) { }\n')
            self.assertEqual(faults(d, 'src/c.c', 'h'), 0)            # h stood in a comment only

    def test_the_list_against_the_base(self):
        with tempfile.TemporaryDirectory() as d:
            def check(*rows):
                (Path(d) / B.KNOWN).write_text(''.join('\t'.join(r) + '\n' for r in rows))
                with contextlib.redirect_stdout(io.StringIO()) as out:
                    return B.main(['--root', d, '--base', 'HEAD']), 'not compared' in out.getvalue()
            f, g = 'void f(int lot) {\n    if (lot == 4) { }\n}\n', 'void g(int lot) {\n    if (lot == 4) { }\n}\n'
            (Path(d) / B.KNOWN).parent.mkdir(parents=True)
            self.base(d, f)
            self.assertEqual(check(('src/a.c', 'f', 'lot == 4', '1', 'a bound')), (0, True))     # HEAD has no list, and that is said
            self.git(d, 'add', '-A')
            self.git(d, 'commit', '-qm', 'a list')
            self.assertEqual(check(('src/a.c', 'f', 'lot == 4', '1', 'a bound')), (0, False))
            self.now(d, g)
            self.assertEqual(check(('src/a.c', 'g', 'lot == 4', '1', 'a bound')), (0, False))
            self.now(d, g + f.replace('4', 'LOT_BANK'))               # the row was given to g, and f still stands
            self.assertEqual(check(('src/a.c', 'g', 'lot == 4', '1', 'a bound')), (1, False))


if __name__ == '__main__':
    unittest.main()
