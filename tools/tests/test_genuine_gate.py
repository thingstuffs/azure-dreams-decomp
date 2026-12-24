"""genuine_gate.py: what is judged again, what is refused, what is kept.  No compiler and no ASPSX is run."""
import ast
import contextlib
import io
import json
import struct
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'fidelity'))
import genuine_gate as G


class Tree(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        for n in (G.TOOLS[-1], 'tools/maspsx/maspsx.py', G.ACCEPTED, 'build/.state/x', 'a.o', 'b.o'):
            (self.root / n).parent.mkdir(parents=True, exist_ok=True)
            (self.root / n).write_text('')
        self.found = {n: dict(id=n, source=n + '.c', output=n + '.o', cell='2.7.2', cc='', asm='') for n in 'ab'}
        self.result = {'a': G.VERSION, 'b': G.VERSION}
        self.old = None

    def run_gate(self, *extra):
        """(exit status, the units that were judged, what was printed)."""
        seen, out = [], io.StringIO()

        def judge(job):
            seen.append(job[1]['id'])
            return job[1]['id'], self.result[job[1]['id']]
        with contextlib.redirect_stdout(out):
            rc = G.main(['--root', str(self.root), '--workers', '1', *extra], lambda root: self.found, judge, lambda root: self.old)
        return rc, ''.join(sorted(seen)), out.getvalue()

    def test_only_a_changed_unit_is_judged_again(self):
        self.assertEqual(self.run_gate()[:2], (0, 'ab'))
        self.assertEqual(self.run_gate()[:2], (0, ''))
        (self.root / 'a.o').write_text('other')
        self.assertEqual(self.run_gate()[:2], (0, 'a'))
        self.found['b']['asm'] = '-G0'
        self.assertEqual(self.run_gate()[:2], (0, 'b'))
        (self.root / 'tools/maspsx/maspsx.py').write_text('other')
        self.assertEqual(self.run_gate()[:2], (0, 'ab'))

    def test_a_difference_is_refused_until_it_is_listed(self):
        self.result['a'] = 'none: 1 word(s), first in f'
        for _ in range(2):                                  # the refused verdict was not kept
            rc, seen, out = self.run_gate()
            self.assertEqual(rc, 1)
            self.assertIn('a', seen)
            self.assertIn('REFUSED a.c: none: 1 word(s)', out)
        (self.root / G.ACCEPTED).write_text('a.c\treason\n')
        self.assertEqual(self.run_gate()[0], 1)             # the list is for recipes that name the older assembler
        self.found['a']['asm'] = '--aspsx-version=2.34'
        rc, _, out = self.run_gate()
        self.assertEqual(rc, 0)
        self.assertIn('1 as ASPSX 2.79, 0 as 2.34, 1 listed, 0 refused', out)

    def test_an_error_is_refused_for_a_listed_source_too(self):
        (self.root / G.ACCEPTED).write_text('a.c\treason\n')
        self.result['a'] = 'error: ASPSX: no object'
        self.assertEqual(self.run_gate()[0], 1)

    def test_a_listed_source_that_is_confirmed_is_named(self):
        (self.root / G.ACCEPTED).write_text('a.c\treason\nz.c\treason\n')
        out = self.run_gate()[2]
        self.assertIn('STALE a.c', out)
        self.assertIn('STALE z.c', out)
        self.assertNotIn('STALE', self.run_gate('--source', 'b.c')[2])

    def test_the_older_assembler_decides_alone_where_it_runs(self):
        (self.root / G.ACCEPTED).write_text('a.c\treason\n')
        self.found['a']['asm'] = '--aspsx-version=2.34'
        self.result['a'] = 'none: 1 word(s), first in f'
        self.assertEqual(self.run_gate()[:2], (0, 'ab'))
        self.old = self.root / 'OLD.EXE'
        self.old.write_text('program')
        self.result['a'] = G.OLD
        rc, seen, out = self.run_gate()                     # its arrival asks again
        self.assertEqual((rc, seen), (0, 'ab'))
        self.assertIn('1 as ASPSX 2.79, 1 as 2.34, 0 listed, 0 refused', out)
        self.assertNotIn('STALE', out)                      # the list is for places without it
        (self.root / 'a.o').write_text('other')
        self.result['a'] = 'ASPSX 2.34: 1 word(s), first in f'
        rc, _, out = self.run_gate()
        self.assertEqual(rc, 1)
        self.assertIn('REFUSED a.c', out)

    def test_another_unit_of_a_listed_source_is_not_excused(self):
        (self.root / G.ACCEPTED).write_text('a.c\treason\n')
        self.found['a']['asm'], self.found['b']['source'] = '--aspsx-version=2.34', 'a.c'
        self.result['a'] = self.result['b'] = 'none: 1 word(s), first in f'
        rc, _, out = self.run_gate()
        self.assertEqual((rc, out.count('REFUSED')), (1, 1))

    def test_only_a_recipe_that_names_the_older_assembler_goes_to_it(self):
        named, other = dict(asm='--aspsx-version=2.34'), dict(asm='--expand-div')
        self.assertEqual([G.version(u, 'x') for u in (named, other)], ['2.34', '2.79'])
        self.assertEqual(G.version(named, None), '2.79')

    def test_nothing_to_judge_is_no_pass(self):
        (self.root / 'a.o').unlink()
        self.assertEqual(self.run_gate()[0], 2)
        self.found.clear()
        self.assertEqual(self.run_gate()[0], 2)
        (self.root / G.TOOLS[-1]).unlink()
        rc, _, out = self.run_gate()
        self.assertEqual(rc, 2)
        self.assertIn('NOT RUN', out)


def recipe_of_mkbuild(argv):
    """The recipe mkbuild.py writes for this call of a compiler: its own statement, evaluated."""
    tree = ast.parse((Path(__file__).resolve().parents[1] / 'build/mkbuild.py').read_text())
    record, = [n for n in ast.walk(tree) if isinstance(n, ast.FunctionDef) and n.name == 'record']
    spec, = [n.value for n in ast.walk(record) if isinstance(n, ast.Assign) and ast.unparse(n.targets[0]) == 'spec']
    return eval(compile(ast.Expression(spec), 'mkbuild.py', 'eval'), dict(rel=str, source=argv[1], argv=argv))


class Units(unittest.TestCase):
    def test_the_units_of_a_built_tree(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        root = Path(folder.name)

        def put(name, value):
            path = root / 'build/.state' / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(json.dumps(value))
        images = [dict(file='slus', output='build/slus_slus_bin.bin'), dict(file='town', output='build/town_x.bin')]
        recipes = ['build/.state/slus-recipes/%s.json' % n for n in 'pqr']
        put('index.json', dict(images=images, slus_recipes=recipes))
        with self.assertRaisesRegex(ValueError, 'town_x'):
            G.units(root)                                   # an image that was not built is no pass
        put('images/town_x.json', dict(units=[dict(recipe='a'), dict(recipe='s')]))
        put('recipes/a.json', dict(recipe_of_mkbuild(['tools/cc.sh', 'src/a.c', 'unused', '2.7.2', '-G0']), output='a.o'))
        put('recipes/s.json', dict(wrapper='tools/as.sh', source='s.s', output='s.o', args=[]))
        put('slus-recipes/p.json', dict(command='tools/cc.sh src/p.c build/src/p.o 2.7.2-cdk "-G0" ""&& python3 step.py', output='p.o'))
        put('slus-recipes/q.json', dict(command='tools/as.sh q.s q.o', output='q.o'))
        put('slus-recipes/r.json', dict(command='tools/cc.sh src/r.c build/src/r.o 2.7.2 "" "-G0"', output='r.o'))
        found = G.units(root)
        self.assertEqual({i: (u['source'], u['cell'], u['cc'], u['asm']) for i, u in found.items()}, {
            'a': ('src/a.c', '2.7.2', '-G0', ''), 'p': ('src/p.c', '2.7.2-cdk', '-G0', ''), 'r': ('src/r.c', '2.7.2', '', '-G0')})


def elf(words, places):
    """A small object: one code section and its relocations (offset, type)."""
    body = struct.pack('<%dI' % len(words), *words)
    rel = b''.join(struct.pack('<II', at, 1 << 8 | kind) for at, kind in places)
    heads = [(0,) * 10, (0, 1, 6, 0, 52, len(body), 0, 0, 4, 0), (0, 9, 0, 0, 52 + len(body), len(rel), 0, 1, 4, 8)]
    data = bytearray(52) + body + rel
    struct.pack_into('<I', data, 32, len(data))
    struct.pack_into('<H', data, 48, len(heads))
    return bytes(data) + b''.join(struct.pack('<10I', *h) for h in heads)


class Shape(unittest.TestCase):
    def test_shape_sees_code_and_relocations_and_no_address(self):
        base = G.shape(elf([0x0C000010, 0x24420001], [(0, 4), (4, 6)]))
        self.assertEqual(base, G.shape(elf([0x0C000099, 0x24420777], [(0, 4), (4, 6)])))
        self.assertNotEqual(base, G.shape(elf([0x0C000010, 0x24430001], [(0, 4), (4, 6)])))
        self.assertNotEqual(base, G.shape(elf([0x0C000010, 0x24420001], [(0, 4)])))
        self.assertNotEqual(base, G.shape(elf([0x0C000010, 0x24420001], [(0, 4), (4, 5)])))


if __name__ == '__main__':
    unittest.main()
