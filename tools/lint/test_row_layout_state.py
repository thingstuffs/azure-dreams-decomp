"""row_layout_state: what the row layout read when two rows met on one path."""
import json
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import row_layout_state as S  # noqa: E402


def write(root, name, rows):
    (root / 'ledger' / name).write_text(''.join(json.dumps(r) + '\n' for r in rows))


class RowLayoutStateTests(unittest.TestCase):
    def test_a_collision_names_its_rows_the_ledgers_and_a_fresh_read(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / 'ledger').mkdir()
            write(root, 'rows.jsonl', [dict(id='town/a', container='town', c_path='a.c'),
                                       dict(id='town/b', container='town', c_path='b.c')])
            write(root, 'layout.jsonl', [dict(id='town/a', path='src/town/one.c'), dict(id='town/b', path='src/town/one.c')])
            lines = S.report(root)
            self.assertRegex(lines[0], r'^ledgers: ledger/rows.jsonl \d+ bytes, mtime_ns \d+, sha256 [0-9a-f]{12}, 2 records$')
            self.assertEqual(lines[2], 'ledgers: ledger/layout_inline.jsonl absent')
            self.assertEqual(lines[3], 'shared: 1 paths named by several layout rows; 1 lack an inline member record')
            self.assertEqual(lines[4], 'shared: src/town/one.c: town/a inline no, town/b inline no')
            self.assertTrue(lines[5].startswith('re-read: fails: two rows share a source path: src/town/one.c'), lines[5])
            # put right (another process finished writing): the fresh read passes
            write(root, 'layout.jsonl', [dict(id='town/a', path='src/town/one.c'), dict(id='town/b', path='src/town/two.c')])
            lines = S.report(root)
            self.assertIn('shared: 0 paths named by several layout rows; 0 lack an inline member record', lines)
            self.assertEqual(lines[-1], 're-read: passes')


if __name__ == '__main__':
    unittest.main()
