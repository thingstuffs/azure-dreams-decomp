"""slot_copies.py: one source for a routine of a monster in all its slots."""
import json
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import slot_copies as S


class SlotCopies(unittest.TestCase):
    def tree(self, rows, known=''):
        """rows: (position on the disc, source or None, name[, size])"""
        root = Path(tempfile.mkdtemp(dir=self.tmp.name))
        for folder in ('ledger', 'config/overlays', 'tools/lint', 'include/shared'):
            (root / folder).mkdir(parents=True)
        ids = [('dungeon/%s%X' % (row[2], row[0]), row[0], row[1], (row + (0x20,))[3]) for row in rows]
        (root / 'ledger/rows.jsonl').write_text(''.join(json.dumps(
            dict(id=i, container='dungeon', func=i.split('/')[1], foff=foff, size=size)) + '\n' for i, foff, _, size in ids))
        (root / 'ledger/layout.jsonl').write_text(''.join(json.dumps(dict(id=i, path=s)) + '\n' for i, _, s, _ in ids if s))
        (root / 'config/overlays/modules.json').write_text(json.dumps(dict(modules=[])))
        (root / 'include/shared/monster_ids.h').write_text('enum { MONSTER_HIKEWNE = 1 };\n')
        (root / S.KNOWN).write_text(known)
        return root

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)

    def test_place(self):
        self.assertEqual(S.place(0x9950E8), (1, 'g', 0xE8))
        self.assertEqual(S.place(0x9B90E8), (1, 'a', 0xE8))
        self.assertEqual(S.place(0x9BF000), (2, 'g', 0))
        self.assertIsNone(S.place(0x994FFC))
        self.assertIsNone(S.place(S.FIRST + 45 * 7 * 0x6000))

    def test_second_source_is_refused(self):
        problems, _ = S.check(self.tree([(0x9950E8, 'src/a.c', 'func_'), (0x99B0E8, 'src/b.c', 'func_')]))
        self.assertEqual(len(problems), 1)
        self.assertIn('hikewne, routine that ends at +0x108: one routine, 2 sources: src/a.c (slot g), src/b.c (slot f)', problems[0])

    def test_one_source_passes(self):
        for rows in ([(0x9950E8, 'src/a.c', 'func_'), (0x99B0E8, 'src/a.c', 'func_')],     # one source in two slots
                     [(0x9950E8, 'src/a.c', 'func_'), (0x99B0E8, None, 'func_')],          # the other slot is placed
                     [(0x9950E8, 'src/a.c', 'func_'), (0x99B0EC, 'src/b.c', 'func_')],     # another routine
                     [(0x9950E8, 'src/a.c', 'func_'), (0x9BF0E8, 'src/b.c', 'func_')],     # another monster
                     [(0x9950E8, 'src/a.c', 'D_'), (0x99B0E8, 'src/b.c', 'D_')]):          # data
            self.assertEqual(S.check(self.tree(rows))[0], [], rows)

    def test_list_allows_and_only_shrinks(self):
        rows = [(0x9950E8, 'src/a.c', 'func_'), (0x99B0E8, 'src/b.c', 'func_')]
        listed = '# text\nmonster\tname\toffset\tsources\n1\thikewne\t0x108\tsrc/a.c src/b.c\n'
        self.assertEqual(S.check(self.tree(rows, listed))[0], [])
        self.assertEqual(len(S.check(self.tree(rows + [(0x9A10E8, 'src/c.c', 'func_')], listed))[0]), 1)
        self.assertEqual(len(S.check(self.tree(rows[:1], listed))[0]), 1)

    def test_row_that_begins_at_the_head(self):
        rows = [(0x995000, 'src/a.c', 'func_', 0x108), (0x99B0E8, 'src/b.c', 'func_')]
        self.assertEqual(len(S.check(self.tree(rows))[0]), 1)

    def test_member_of_a_module(self):
        root = self.tree([(0x9950E8, None, 'func_'), (0x99B0E8, 'src/b.c', 'func_')])
        (root / 'config/overlays/modules.json').write_text(json.dumps(dict(modules=[
            dict(source='src/m.c', members=[dict(id='dungeon/func_9950E8')])])))
        self.assertEqual(len(S.check(root)[0]), 1)

    def test_source_with_the_name_of_its_row(self):
        root = self.tree([(0x9950E8, 'src/a.c', 'func_'), (0x99B0E8, None, 'func_')])
        path = root / 'src/dungeon/func_99B0E8.c'
        path.parent.mkdir(parents=True)
        path.write_text('')
        self.assertIn('src/dungeon/func_99B0E8.c (slot f)', S.check(root)[0][0])


if __name__ == '__main__':
    unittest.main()
