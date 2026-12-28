"""Focused checks for the public bridge ledger's literal-site contract."""
import json
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
from bridge_check import check_bridges, retire_bridges


class BridgeCheckTests(unittest.TestCase):
    def test_open_cast_must_remain_in_its_function(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source = root / 'src/test.c'
            source.parent.mkdir()
            source.write_text('void first(void *p) { use((u8 *)p); use((u8 *)p); }\n'
                              'void second(void *p) { use((u8 *)p); }\n')
            ledger = root / 'bridges.jsonl'
            row = dict(site_id='site-1', file='src/test.c', function='first',
                       cast_text='(u8 *)p', ordinal=2, reason='legacy byte access',
                       evidence='source read', status='open', retired_by='')
            ledger.write_text(json.dumps(row) + '\n')
            self.assertEqual(check_bridges(root, ledger)[1], [])
            source.write_text('void first(void *p) { use(p); }\n'
                              'void second(void *p) { use((u8 *)p); }\n')
            self.assertIn('cast absent in function', check_bridges(root, ledger)[1][0])
            row.update(status='retired', reason='Literal cast removed in source edit')
            ledger.write_text(json.dumps(row) + '\n')
            self.assertEqual(check_bridges(root, ledger)[1], [])

    def test_duplicate_site_ids_are_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            row = dict(site_id='site-1', file='src/test.c', function='first',
                       cast_text='(u8 *)p', ordinal=1, reason='historical only',
                       evidence='', status='retired', retired_by='')
            ledger = root / 'bridges.jsonl'
            ledger.write_text((json.dumps(row) + '\n') * 2)
            self.assertIn('duplicate', check_bridges(root, ledger)[1][0])


class BridgeRetireTests(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.root = Path(self.directory.name)
        (self.root / 'src').mkdir()
        (self.root / 'src/test.c').write_text('void first(void *p) { use((u8 *)p); }\n')
        self.ledger = self.root / 'bridges.jsonl'
        rows = [dict(site_id=f'site-{n}', file='src/test.c', function='first', cast_text='(u8 *)p',
                     ordinal=n, reason='legacy byte access', evidence='source read', status='open',
                     retired_by='', retirement_kind='', semantic_status='open') for n in (1, 2)]
        self.ledger.write_text(''.join(json.dumps(row, sort_keys=True) + '\n' for row in rows))

    def tearDown(self):
        self.directory.cleanup()

    def test_retires_only_an_absent_literal(self):
        self.assertIn('cast absent', check_bridges(self.root, self.ledger)[1][0])
        self.assertEqual(retire_bridges(self.root, self.ledger, ['site-2'], 'one cast left'), ['site-2'])
        rows = [json.loads(line) for line in self.ledger.read_text().splitlines()]
        self.assertEqual(rows[0]['status'], 'open')
        self.assertEqual((rows[1]['status'], rows[1]['retired_by'], rows[1]['retirement_kind'],
                          rows[1]['semantic_status']),
                         ('retired', 'one cast left', 'literal_absence', 'unresolved'))
        self.assertEqual(check_bridges(self.root, self.ledger)[1], [])

    def test_refuses_a_present_literal_and_writes_nothing(self):
        before = self.ledger.read_text()
        with self.assertRaisesRegex(ValueError, 'still present'):
            retire_bridges(self.root, self.ledger, ['site-2', 'site-1'], 'gone')
        with self.assertRaisesRegex(ValueError, 'no such'):
            retire_bridges(self.root, self.ledger, ['site-9'], 'gone')
        with self.assertRaisesRegex(ValueError, 'retired_by'):
            retire_bridges(self.root, self.ledger, ['site-2'], ' ')
        self.assertEqual(self.ledger.read_text(), before)


if __name__ == '__main__':
    unittest.main()
