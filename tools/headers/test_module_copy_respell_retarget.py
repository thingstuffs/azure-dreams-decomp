"""retarget_imports: a copy_of convergence moves a module's import row and every view keyed by its symbol."""
import importlib.util
import json
import struct
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location('module_copy_respell', HERE / 'module_copy_respell.py')
tool = importlib.util.module_from_spec(spec)
spec.loader.exec_module(tool)
sys.path.insert(0, str(HERE.parent / 'gate'))
import overlay_module_gate as gate  # noqa: E402

LOAD, SIZE = 0x80010000, 0x1000


def view(symbol, vma, evidence):
    return dict(symbol=symbol, kind='data', vma=vma, foff=0x800 + vma - LOAD, view_bytes=1,
                owner='retail_asset:asset.exe', asset='asset.exe', map='exe', evidence=evidence)


class RetargetTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        root = self.root = Path(self.tmp.name)
        (root / 'config/overlays').mkdir(parents=True)
        (root / 'docs/evidence').mkdir(parents=True)
        (root / 'ledger').mkdir()
        (root / 'asset.exe').write_bytes(b'PS-X EXE' + bytes(0x10) + struct.pack('<II', LOAD, SIZE) + bytes(0x800 + SIZE - 0x20))
        ev = 'docs/evidence/mod_a.imports.json'
        exe = dict(asset='asset.exe', kind='psx_exe', file_start=0x800, file_end=0x800 + SIZE, delta=LOAD - 0x800,
                   basis='test')
        self.row = view('D_80010100', 0x80010100, ev)
        (root / ev).write_text(json.dumps(dict(module='mod_a', maps=dict(exe=exe), views={'D_80010100': self.row},
                                               runtime_views={}), indent=2) + '\n')
        (root / 'docs/evidence/mod_a.membership.json').write_text(json.dumps(
            dict(module='mod_a', cohesion=dict(external_symbols=['D_80010100', 'func_80001000'])), indent=2) + '\n')
        module = dict(key='mod_a', source='src/a.c', members=[dict(function='func_80010000')],
                      membership_evidence='docs/evidence/mod_a.membership.json',
                      imports=[dict(self.row), dict(symbol='func_80001000', kind='function', vma=0x80001000)])
        other = dict(key='mod_b', source='src/b.c', members=[dict(function='func_80020000')], imports=[])
        (root / 'config/overlays/modules.json').write_text(json.dumps(dict(schema='x', modules=[module, other]), indent=2) + '\n')
        pev = 'docs/evidence/mod_a_bank.placement.json'
        prow = dict(view('D_80010100', 0x80010200, pev), map='dest')
        (root / pev).write_text(json.dumps(dict(module='mod_a', placement='mod_a_bank', views={'D_80010100': prow},
                                                placement_descriptor=dict(imports=[dict(prow)])), indent=2) + '\n')
        (root / 'config/overlays/module_placements.json').write_text(json.dumps(dict(schema='x', placements=[
            dict(key='mod_a_bank', module='mod_a', imports=[prow, dict(symbol='func_80001000', kind='function', vma=0x80001000)])]),
            indent=1) + '\n')
        (root / 'ledger/clone_sources.jsonl').write_text(json.dumps(dict(
            copies=[dict(address='func_80020000', map={'D_80010100': 'D_80020100', 'func_80010000': 'func_80020000'}, row='r/b'),
                    dict(address='func_80030000', map={'D_80010100': 'D_80030100'}, row='r/c')],
            donor='func_80010000', row='r/a')) + '\n')

    def tearDown(self):
        self.tmp.cleanup()

    def write(self, out):
        for rel, text in out.items():
            (self.root / rel).write_text(text)

    def test_renaming_only_the_manifest_row_is_the_reported_keyerror(self):
        doc = json.loads((self.root / 'config/overlays/modules.json').read_text())
        row = dict(doc['modules'][0]['imports'][0], symbol='D_80020100')
        with self.assertRaises(KeyError):
            gate.validate_asset(self.root, row)

    def test_every_view_moves_with_the_row(self):
        out = tool.retarget_imports(self.root, {'mod_a': {'D_80010100': 'D_80020100'}})
        self.assertEqual(set(out), {'config/overlays/modules.json', 'docs/evidence/mod_a.imports.json',
                                    'docs/evidence/mod_a.membership.json', 'config/overlays/module_placements.json',
                                    'docs/evidence/mod_a_bank.placement.json', 'ledger/clone_sources.jsonl'})
        self.write(out)
        doc = json.loads((self.root / 'config/overlays/modules.json').read_text())
        row = doc['modules'][0]['imports'][0]
        self.assertEqual((row['symbol'], row['vma'], row['foff']), ('D_80020100', 0x80010100, self.row['foff']))
        gate.validate_asset(self.root, row)            # no KeyError, and the view equals the row
        pe = json.loads((self.root / 'docs/evidence/mod_a_bank.placement.json').read_text())
        self.assertEqual(list(pe['views']), ['D_80020100'])
        self.assertEqual(pe['views']['D_80020100']['vma'], 0x80010200)
        self.assertEqual(pe['placement_descriptor']['imports'][0]['symbol'], 'D_80020100')
        pl = json.loads((self.root / 'config/overlays/module_placements.json').read_text())
        self.assertEqual([d['symbol'] for d in pl['placements'][0]['imports']], [d['symbol'] for d in doc['modules'][0]['imports']])
        coh = json.loads((self.root / 'docs/evidence/mod_a.membership.json').read_text())['cohesion']
        self.assertEqual(coh['external_symbols'], ['D_80020100', 'func_80001000'])

    def test_clone_maps_follow_the_donor(self):
        self.write(tool.retarget_imports(self.root, {'mod_a': {'D_80010100': 'D_80020100'}}))
        rec = json.loads((self.root / 'ledger/clone_sources.jsonl').read_text())
        # the copy whose symbol the donor now spells loses the entry; the other keeps its own symbol
        self.assertEqual(rec['copies'][0]['map'], {'func_80010000': 'func_80020000'})
        self.assertEqual(rec['copies'][1]['map'], {'D_80020100': 'D_80030100'})

    def test_formatting_is_preserved(self):
        out = tool.retarget_imports(self.root, {'mod_a': {'D_80010100': 'D_80020100'}})
        self.assertTrue(out['config/overlays/module_placements.json'].startswith('{\n "schema"'))
        self.assertTrue(out['config/overlays/modules.json'].startswith('{\n  "schema"'))

    def test_refusals(self):
        with self.assertRaisesRegex(ValueError, 'not an import'):
            tool.retarget_imports(self.root, {'mod_a': {'D_80019999': 'D_80020100'}})
        with self.assertRaisesRegex(ValueError, 'defined in the module'):
            tool.retarget_imports(self.root, {'mod_a': {'D_80010100': 'func_80010000'}})
        with self.assertRaisesRegex(ValueError, 'already imported'):
            tool.retarget_imports(self.root, {'mod_a': {'D_80010100': 'func_80001000'}})
        with self.assertRaisesRegex(ValueError, 'unknown module'):
            tool.retarget_imports(self.root, {'mod_z': {'D_80010100': 'D_80020100'}})

    def test_nothing_is_written_by_the_call(self):
        before = (self.root / 'config/overlays/modules.json').read_text()
        tool.retarget_imports(self.root, {'mod_a': {'D_80010100': 'D_80020100'}})
        self.assertEqual((self.root / 'config/overlays/modules.json').read_text(), before)


if __name__ == '__main__':
    unittest.main()


class AddImportTests(RetargetTests):
    def test_add_import_clones_the_nearest_row_and_validates(self):
        # the placement fixture would refuse: a module without placements
        (self.root / 'config/overlays/module_placements.json').write_text(json.dumps(dict(schema='x', placements=[])) + '\n')
        out = tool.add_imports(self.root, {'mod_a': [('D_80010150', 0x80010150)]})
        self.assertEqual(set(out), {'config/overlays/modules.json', 'docs/evidence/mod_a.imports.json',
                                    'docs/evidence/mod_a.membership.json'})
        self.write(out)
        doc = json.loads((self.root / 'config/overlays/modules.json').read_text())
        rows = doc['modules'][0]['imports']
        self.assertEqual([r['symbol'] for r in rows], ['D_80010100', 'D_80010150', 'func_80001000'])
        self.assertEqual(rows[1]['foff'], 0x800 + 0x150)
        gate.validate_asset(self.root, rows[1])
        mem = json.loads((self.root / 'docs/evidence/mod_a.membership.json').read_text())
        self.assertIn('D_80010150', mem['cohesion']['external_symbols'])

    def test_add_import_refusals(self):
        with self.assertRaises(ValueError):          # placements exist
            tool.add_imports(self.root, {'mod_a': [('D_80010150', 0x80010150)]})
        (self.root / 'config/overlays/module_placements.json').write_text(json.dumps(dict(schema='x', placements=[])) + '\n')
        with self.assertRaises(ValueError):          # already imported
            tool.add_imports(self.root, {'mod_a': [('D_80010100', 0x80010100)]})
        with self.assertRaises(ValueError):          # outside every map
            tool.add_imports(self.root, {'mod_a': [('D_80090000', 0x80090000)]})
