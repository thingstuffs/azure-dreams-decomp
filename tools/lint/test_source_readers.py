"""source_readers: who reads a file of src/, which second copies are found, and the accepted list.

    python3 -m unittest tools/lint/test_source_readers.py
"""
import contextlib
import io
import json
from pathlib import Path
import sys
import tempfile
import unittest

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import source_readers as S  # noqa: E402

UNIT = 'int first(void) { return 1; }\nstatic int second(int a) { return a; }\n'


class Tree(unittest.TestCase):
    """A small checkout with a generated graph: one overlay unit, one placed copy, one executable unit, one decoded unit."""

    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name).resolve()
        for name, text in {
                'src/town/unit.c': UNIT, 'src/town/table.inc': 'int table[1];\n',
                'src/town/user.c': '#include "table.inc"\nint user(void) { return 0; }\n',
                'src/town/placed.c': 'int placed(void) { return 0; }\n',
                'src/slus/w.c': 'int w(void) { return 0; }\n', 'src/dungeon/menu.c': 'int menu(void) { return 0; }\n',
                S.LIST: ''}.items():
            self.put(name, text)
        self.put('config/decoded/menu_cache.json', json.dumps(dict(units=[dict(source='src/dungeon/menu.c')])))
        self.modules([])
        self.recipe('recipes', 'a', source='src/town/unit.c')
        self.recipe('recipes', 'b', source='src/town/user.c')
        self.recipe('recipes', 'c', source='build/.state/enumerate/x.member/placed.c', projection=dict(owner='src/town/placed.c'))
        self.recipe('slus-recipes', 'd', command='tools/cc.sh src/w.c build/src/w.o')
        self.put('build/.state/configure.json', json.dumps(dict(root=str(self.root), links={'build_slus/src/w.c': str(self.root / 'src/slus/w.c')})))
        self.put('build/.state/index.json', json.dumps(dict(images=[])))

    def put(self, name, text):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)

    def recipe(self, folder, rid, **spec):
        self.put('build/.state/%s/%s.json' % (folder, rid), json.dumps(spec))

    def modules(self, members, unit='src/town/unit.c'):
        self.put('config/overlays/modules.json', json.dumps(dict(modules=[dict(source=unit, members=[dict(source=m) for m in members])])))

    def found(self):
        hits = S.findings(self.root, S.readers(self.root), S.modules(self.root))
        return {name: [kind for kind, _ in rows] for name, rows in hits.items()}

    def test_units_includes_owners_and_decoded_units_are_read(self):
        self.assertEqual(self.found(), {})

    def test_file_that_nothing_names_is_unread(self):
        self.put('src/town/left.c', 'int left(void) { return 0; }\n')
        self.put('src/town/left.inc', 'int left;\n')
        self.assertEqual(self.found(), {'src/town/left.c': ['UNREAD'], 'src/town/left.inc': ['UNREAD']})

    def test_second_copy_of_a_member(self):
        self.put('src/town/second.c', '/* the same */\nint second(a)\nint a;\n{\n    return a;\n}\n')
        self.modules(['src/town/unit.c', 'src/town/second.c'])
        self.assertEqual(self.found(), {'src/town/second.c': ['UNREAD', 'MEMBER', 'TWICE']})

    def test_a_member_in_the_dependency_list_of_its_unit_is_not_read(self):
        self.put('src/town/second.c', 'int second(int a) { return a; }\n')
        self.modules(['src/town/second.c'])
        self.recipe('recipes', 'a', source='src/town/unit.c', dependencies=['src/town/unit.c', 'src/town/second.c'])
        self.assertEqual(self.found(), {'src/town/second.c': ['UNREAD', 'MEMBER', 'TWICE']})

    def test_inputs_of_a_generated_source_are_read(self):
        self.put('src/slus/code.c', 'int code(void) { return 0; }\n')
        self.put('build/build.mk', 'build/obj/a.o: x\nbuild/obj/b.o: x\nbuild/obj/c.o: x\n'
                                   'build_slus/build/partition_sources/p.c &: src/slus/code.c\n\t@render\n')
        for rid, spec in dict(a=dict(source='src/town/unit.c'), b=dict(source='src/town/user.c'),
                              c=dict(source='src/town/placed.c')).items():
            self.recipe('recipes', rid, output='build/obj/%s.o' % rid, **spec)
        self.recipe('slus-recipes', 'p', command='tools/cc.sh build/partition_sources/p.c build/p.o')
        self.assertEqual(self.found(), {})

    def test_compiled_second_copy_is_found_too(self):
        self.put('src/town/placed.c', 'int second(int a) { return a; }\n')
        self.modules(['src/town/placed.c'])
        self.assertEqual(self.found(), {'src/town/placed.c': ['TWICE']})

    def test_member_that_the_unit_includes(self):
        self.put('src/town/unit.c', UNIT + '#include "third.c"\n')
        self.put('src/town/third.c', 'int third(void) { return 3; }\n')
        self.modules(['src/town/third.c'])
        self.assertEqual(self.found(), {})

    def test_calls_prototypes_and_comments_are_no_bodies(self):
        text = '/* int a(void) { } */\nint b(int);\nint c(void)\n{\n    if (b(1)) {\n        d("{");\n    }\n    return 0;\n}\nint t[1] = { 0 };\n'
        self.assertEqual(S.bodies(text), {'c'})

    def test_no_graph_stops(self):
        (self.root / 'build/.state/index.json').unlink()
        with contextlib.redirect_stderr(io.StringIO()):
            self.assertEqual(S.main(['--root', str(self.root)]), 2)


class List(unittest.TestCase):
    FOUND = {'src/a.c': [('UNREAD', 'x')]}

    def test_accepted(self):
        self.assertEqual(S.check(self.FOUND, {'src/a.c': 'why'}, 1), [])

    def test_new_file(self):
        self.assertIn('UNREAD src/a.c', S.check(self.FOUND, {}, 0)[0])

    def test_stale_line(self):
        self.assertIn('src/b.c is read now', S.check(self.FOUND, {'src/a.c': 'why', 'src/b.c': 'why'}, 2)[0])

    def test_list_cannot_grow_or_leave_the_number_behind(self):
        for allowed in (0, 2):
            self.assertIn('may only get shorter', S.check(self.FOUND, {'src/a.c': 'why'}, allowed)[0])

    def test_reason_and_double_line(self):
        self.assertEqual(len(S.accepted('src/a.c\nsrc/a.c\twhy\n')[1]), 2)

    def test_the_list_of_the_tree(self):
        rows, errors = S.accepted((HERE / 'unread_sources.tsv').read_text())
        self.assertEqual((errors, len(rows)), ([], S.ALLOWED))


if __name__ == '__main__':
    unittest.main()
