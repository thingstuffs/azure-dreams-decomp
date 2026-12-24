"""row_db.py: the second record of the dungeon engine names what the dungeon rows are built with."""
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tools/gate')]
import row_db


class MirrorDrift(unittest.TestCase):
    def test_another_compiler_another_size_or_no_row_is_named(self):
        def row(at, config='2.7.2-cdk-G0', size=8, result='MATCH', **more):
            return dict(func_vram='func_%X' % at, foff=at, size=size, config=config, result=result, **more)
        rows = [row(0), row(16), row(32), row(48, result='NOMATCH'), row(64), row(80)]
        mirror = [row(0), row(16, '2.8.1-G0'), row(32, size=4), row(48), row(64, '2.8.1', result='NOMATCH'),
                  row(80, '2.8.1', rerun=True)]
        found = row_db.mirror_drift(rows, mirror)
        self.assertEqual([p.split()[1] for p in found], ['func_10', 'func_20', 'func_30'])

    def test_the_records_of_this_tree_agree(self):
        read = row_db.read_jsonl
        self.assertEqual(row_db.mirror_drift(*(read(row_db.SPLITS / (n + '.jsonl')) for n in ('dungeon', 'dungeon_engine'))), [])


if __name__ == '__main__':
    unittest.main()
