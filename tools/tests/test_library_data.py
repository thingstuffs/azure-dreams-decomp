"""Library data of an overlay: `sdk_data` records of ledger/coverage_regions.jsonl.  They count as library in the census of the disc, as data in
the coverage of the code, and bytes that nothing explains stay unexplained."""
import hashlib
import importlib.util
import json
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
import coverage as C
import physical_census as P

RETAIL = bytes(range(1, 101))


def record(foff, size, **more):
    row = dict(container='main', foff=foff, size=size, category='sdk_data', active=True, evidence='docs/evidence/x.md',
               basis='equal tables in three versions of the library',
               retail_sha256=hashlib.sha256(RETAIL[foff:foff + size]).hexdigest())
    return dict(row, **more)


class Census(unittest.TestCase):
    def spans(self, *records, owned=()):
        return P.library_data_spans('main', list(records), RETAIL, list(owned))

    def test_taken(self):
        self.assertEqual(self.spans(record(40, 8), record(48, 12), owned=[[0, 40], [60, 70]]), [[40, 48], [48, 60]])

    def refused(self, words, *records, owned=()):
        with self.assertRaisesRegex(ValueError, words):
            self.spans(*records, owned=owned)

    def test_refused(self):
        self.refused('another digest', record(40, 8, retail_sha256='0' * 64))
        self.refused('another digest', {k: v for k, v in record(40, 8).items() if k != 'retail_sha256'})
        self.refused('another digest', record(96, 8))
        self.refused('has no evidence', record(40, 8, evidence=''))
        self.refused('has no evidence', record(40, 8, basis=' '))
        self.refused('has no evidence', {k: v for k, v in record(40, 8).items() if k != 'basis'})
        self.refused('overlaps another owner', record(40, 8), owned=[[44, 60]])
        self.refused('overlaps another owner', record(40, 8), record(44, 8))

    def test_a_byte_beside_the_record_stays_unexplained(self):
        spans = self.spans(record(40, 8), record(51, 9))
        owned, unknown = P.partition(len(RETAIL), {'c_text': [[0, 40]], 'sdk_asm': spans, 'verified_asset': [[60, 100]]})
        self.assertEqual(unknown, [[48, 51]])
        self.assertEqual(C.size(owned['sdk_asm']), 17)


class Coverage(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        self.write('containers', [dict(container='main', bytes=100)])
        self.write('rows', [dict(container='main', func='func_A', foff=0, size=40)])
        self.write('instances', [])

    def write(self, name, rows):
        path = self.root / 'ledger' / (name + '.jsonl')
        path.parent.mkdir(exist_ok=True)
        path.write_text(''.join(json.dumps(row) + '\n' for row in rows))

    def whole(self, *records):
        self.write('coverage_regions', records)
        return C.coverage(self.root)['containers']['main']['whole_image']

    def test_data_not_code(self):
        code = dict(record(60, 10), category='sdk_asm')
        without, with_ = self.whole(code), self.whole(code, record(40, 20))
        self.assertEqual((with_['data_excluded'] - without['data_excluded'], without['unknown'] - with_['unknown']), (20, 20))
        for key in ('c_rows', 'sdk_asm', 'code_bytes_classified_or_estimated', 'c_coverage_after_pct', 'partition_bytes'):
            self.assertEqual(with_[key], without[key], key)
        self.assertEqual(with_['unknown'], 30)

    def test_taken_back(self):
        self.assertEqual(self.whole(record(40, 20), record(40, 20, active=False))['unknown'], 60)


class Layers(unittest.TestCase):
    def test_the_byte_census_calls_it_data(self):
        spec = importlib.util.spec_from_file_location('byte_census', ROOT / 'tools/census/census.py')
        byte_census = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(byte_census)
        self.assertIn('reg_sdk_data', byte_census.LEDGER_TYPED)


if __name__ == '__main__':
    unittest.main()
