"""The window hash reacts to exactly the rowbase records its rows use; v4 dependencies: test_proof_receipts."""
import importlib.util
import json
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

REPO = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location('gate_all_scoped_test', REPO/'tools/build/gate_all.py')
G = importlib.util.module_from_spec(spec)
spec.loader.exec_module(G)
import common


class ScopedInputsFixture(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        for n in ['config/overlays', 'ledger/splits',
                  'src/dungeon', 'src/dungeon_engine', 'src/town', 'src/main',
                  'src/slus', 'src/ovmovie']:
            (self.root/n).mkdir(parents=True)
        for obj, attr, value in [(G,'ROOT',self.root), (G,'_WROWS',None),
                (G,'_WMODULES',None), (G,'_SPLITS',{}),
                (common,'ROOT',self.root), (common,'_WM',None)]:
            ctx=patch.object(obj,attr,value);ctx.start();self.addCleanup(ctx.stop)
        self.regions = [{'region':'a','foff_start':'0x100','foff_end':'0x200'},
                        {'region':'b','foff_start':'0x300','foff_end':'0x400'}]
        self.reg=[]
        for fam in ['town','dungeon']:
            self.write(f'config/overlays/{fam}.rowbase.jsonl',self.regions)
            splits=[]
            for off, matched in [(0x100,True),(0x110,False),(0x300,True),
                                 (0x310,False),(0x500,True),(0x510,False)]:
                name=f'func_{off:08X}.c'
                splits.append({'foff':off,'size':16,'func_vram':name[:-2],
                    'c_path':name,'result':'MATCH' if matched else 'CFAIL'})
                if matched:self.row(fam,off,name)
            self.write(f'ledger/splits/{fam}.jsonl',splits)
        engine={'foff':0x150,'size':16,'func_vram':'engine','c_path':'engine.c','result':'MATCH'}
        self.write('ledger/splits/dungeon_engine.jsonl',[engine])
        self.row('dungeon_engine',0x150,'engine.c')
        for fam in ['main','slus','ovmovie']:self.write(f'ledger/splits/{fam}.jsonl',[])
        self.write('ledger/rows.jsonl',self.reg)
        self.windows={}
        for name,fs,fe,cont in [('dungeon_a',0x100,0x110,'dungeon'),
                ('dungeon_b',0x300,0x310,'dungeon'),
                ('dungeon_cross',0x100,0x400,'dungeon'),
                ('dungeon_isolated',0x500,0x510,'dungeon'),
                ('dungeon_empty',0x310,0x320,'dungeon'),
                ('dungeon_engine',0x150,0x160,'dungeon'),
                ('town_a',0x100,0x110,'town'),
                ('town_b',0x300,0x310,'town'),
                ('main_boot',0x100,0x110,'main'),
                ('slus_test',0x100,0x110,'slus'),
                ('ovmovie_test',0x100,0x110,'ovmovie')]:
            p=self.root/f'config/overlays/{name}.overlay.yaml'
            p.write_text(f'name: {name}\noptions:\n  target_path: work/{cont.upper()}_{cont.upper()}.BIN\n'
                         f'standalone_build:\n  window:\n    file_start: {fs:#x}\n    file_end: {fe:#x}\n')
            self.windows[name]=p

    def row(self,fam,off,name):
        (self.root/f'src/{fam}/{name}').write_text('void caller(void) {}\n')
        self.reg.append({'id':f'{fam}/{name[:-2]}','kind':'overlay','container':fam,
                         'foff':off,'size':16,'c_path':name})

    def write(self,name,records):
        (self.root/name).write_text(''.join(json.dumps(r)+'\n' for r in records))

    def edit_region(self, n=0, delta='0x80001000'):
        self.regions[n]['delta']=delta
        self.write('config/overlays/dungeon.rowbase.jsonl',self.regions)

    def shas(self):return {n:G.legacy_inputs_sha(p) for n,p in self.windows.items()}

    def changed(self,before):
        after=self.shas()
        return {n for n in before if not G.gate_current(
            {'result':'MATCH','inputs_sha':before[n]},after[n])}


class InputsShaBankScopes(ScopedInputsFixture):
    def test_rowbase_extent_edit_regates_affected_regions(self):
        before=self.shas()
        self.regions[0]['foff_start']='0x110'
        self.write('config/overlays/dungeon.rowbase.jsonl',self.regions)
        self.assertEqual(self.changed(before),{'dungeon_a','dungeon_engine','dungeon_cross'})

    def test_region_name_edit_is_local(self):
        before=self.shas()
        self.regions[1]['region']='b_renamed'
        self.write('config/overlays/dungeon.rowbase.jsonl',self.regions)
        self.assertEqual(self.changed(before),{'dungeon_b','dungeon_cross'})

    def test_rowbase_link_delta_and_confidence_edits_regate(self):
        for field, value in [('delta', '0x80001000'), ('base_confidence', 'proven')]:
            before=self.shas()
            self.regions[0][field]=value
            self.write('config/overlays/dungeon.rowbase.jsonl',self.regions)
            self.assertEqual(self.changed(before),{'dungeon_a','dungeon_engine','dungeon_cross'})

if __name__=='__main__':unittest.main()

class InputsShaSnapshots(ScopedInputsFixture):
    def test_snapshot_matches_fresh_hashes_and_refreshes_on_next_sweep(self):
        before=self.shas()
        with G.inputs_snapshot():self.assertEqual(before,self.shas())
        self.edit_region()
        with G.inputs_snapshot():after=self.shas()
        self.assertNotEqual(before['dungeon_a'],after['dungeon_a'])
        self.assertEqual(after,self.shas())

    def test_snapshot_is_discarded_on_exception(self):
        before=self.shas()
        with self.assertRaisesRegex(RuntimeError,'abort'):
            with G.inputs_snapshot():
                self.shas()
                raise RuntimeError('abort')
        self.edit_region()
        self.assertNotEqual(before,self.shas())

    def test_snapshot_does_not_leak_to_worker_thread(self):
        from concurrent.futures import ThreadPoolExecutor
        with G.inputs_snapshot():
            before=G.legacy_inputs_sha(self.windows['dungeon_a'])
            self.edit_region()
            with ThreadPoolExecutor(max_workers=1) as pool:
                after=pool.submit(G.legacy_inputs_sha,self.windows['dungeon_a']).result()
        self.assertNotEqual(before,after)
        self.assertEqual(after,G.legacy_inputs_sha(self.windows['dungeon_a']))

    def test_split_index_preserves_ledger_order_and_inclusive_zero_size_boundary(self):
        records=[{'foff':0x110,'size':0,'marker':'end'},
                 {'foff':0x100,'size':16,'marker':'first'},
                 {'foff':0x105,'size':32,'marker':'overrun'},
                 {'foff':0x100,'size':8,'marker':'duplicate'}]
        G._SPLITS['dungeon']=records
        self.assertEqual(G.split_records('dungeon','dungeon_a.overlay.yaml'),
                         [records[i] for i in [0,1,3]])

class InputsShaRegionMoves(ScopedInputsFixture):
    def test_rowbase_transfer_regates_both_affected_regions(self):
        before=self.shas()
        self.regions[0]['foff_end']='0x110'
        self.regions[1]['foff_start']='0x110'
        self.write('config/overlays/dungeon.rowbase.jsonl',self.regions)
        self.assertEqual(self.changed(before),{'dungeon_a','dungeon_b','dungeon_engine','dungeon_cross'})

