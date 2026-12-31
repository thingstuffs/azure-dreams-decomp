"""Data baselines must compare linked storage and fail closed on gate disagreement."""
import contextlib
import io
import dataclasses
import hashlib
import json
from pathlib import Path
import sys
import tempfile
import types
import unittest
from unittest.mock import patch
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import overlay_data_baseline as D
import verify as V

@dataclasses.dataclass(frozen=True)
class Match:
    source: Path
    source_kind: str = 'c'
    config: str = '2.7.2-G0'

class FakeGate:
    def __init__(self):
        self.split = dict(foff=8, size=4, func_vram='D_80000008')
        self.match = Match(Path('old.c'))
    def cfg_path(self, p): return Path(p)
    def load_yaml(self, p):
        return dict(name='dungeon_test',standalone_build=dict(window=dict(
            file_start=0,file_end=16,vram_start=0x80000000)))
    def parse_int(self, n, label): return int(n)
    def load_split_rows(self, sb, start, end): return [self.split]
    def load_matches(self, sb, start, end, family): return {(8,4):self.match},{}
    def build_segments(self, rows, matches, start, end, delta):
        return [types.SimpleNamespace(kind='c',match=matches[(8,4)])]

class StorageComparison(unittest.TestCase):
    def test_all_bytes_equal(self):
        r=D.word_comparison(bytes(range(12)),bytes(range(12)))
        self.assertTrue(r['exact']);self.assertEqual((r['total'],r['gen_words'],r['tgt_words']),(0,3,3))
    def test_relocation_word_diff(self):
        r=D.word_comparison(b'\x00\x40\x02\x80',b'\x04\x40\x02\x80')
        self.assertFalse(r['exact']);self.assertEqual((r['total'],r['class']),(1,'data-diff'))
    def test_zero_tail_not_equality(self):
        r=D.word_comparison(b'1234'+bytes(4),b'1234')
        self.assertFalse(r['exact']);self.assertEqual((r['indels'],r['class']),(1,'length-drift'))
    def test_partial_words_compare_every_byte(self):
        self.assertFalse(D.word_comparison(b'12345',b'123456')['exact'])

    def test_short_baseline_uses_complete_aligned_blocks(self):
        retail = bytes(range(48))
        with tempfile.TemporaryDirectory() as td:
            container = Path(td) / 'container.bin'
            container.write_bytes(retail)
            same_block = [D.comparison_digests(container, 'TOWN/TOWN.BIN', offset,
                                               retail[offset:offset + 4], retail[offset:offset + 4])
                          for offset in (16, 24)]
            self.assertEqual(same_block, [dict(retail_window=dict(
                file='TOWN/TOWN.BIN', offset=16, length=16,
                sha256=hashlib.sha256(retail[16:32]).hexdigest()))] * 2)
            crossing = D.comparison_digests(container, 'TOWN/TOWN.BIN', 28, retail[28:36], retail[28:36])
            self.assertEqual(crossing['retail_window']['length'], 32)
            with self.assertRaisesRegex(ValueError, 'does not contain'):
                D.comparison_digests(container, 'TOWN/TOWN.BIN', 28, retail[28:36], bytes(8))

    def test_long_baseline_keeps_independent_digests(self):
        generated, target = bytes(16), bytes(range(16))
        self.assertEqual(D.comparison_digests(None, 'TOWN/TOWN.BIN', 0, generated, target),
                         dict(generated_sha=hashlib.sha256(generated).hexdigest(),
                              retail_sha=hashlib.sha256(target).hexdigest()))

class RegisteredWindow(unittest.TestCase):
    def setUp(self):
        self.row=dict(kind='overlay',gate_config='config/overlays/dungeon_test.overlay.yaml',
                      foff=8,size=4,func='D_80000008',cfg='2.7.2-G0')
        self.gate=FakeGate()
    def test_uses_production_match_with_candidate_source(self):
        cfg,sb,family,seg=D._segment(self.row,Path('candidate.c'),self.gate)
        self.assertEqual((family,seg.match.source),('dungeon',Path('candidate.c')))
    def test_canonical_readable_source_keeps_registered_placement_identity(self):
        self.row['func']='func_80000008';self.gate.split['func_vram']=self.row['func']
        with tempfile.TemporaryDirectory() as td:
            source=Path(td)/'readable_name.c';source.write_text('void readable_name(void) {}\n')
            production=Path(td)/'func_80000008.c';production.symlink_to(source)
            self.gate.match=dataclasses.replace(self.gate.match,source=production)
            _,_,_,seg=D._segment(self.row,source.resolve(),self.gate)
            self.assertEqual(seg.match.source,production)
            self.assertEqual(seg.match.source.stem,self.row['func'])
    def test_identical_candidate_copy_still_substitutes_its_own_file(self):
        with tempfile.TemporaryDirectory() as td:
            production=Path(td)/'func_80000008.c';production.write_text('int value;\n')
            candidate=Path(td)/'candidate.c';candidate.write_bytes(production.read_bytes())
            self.gate.match=dataclasses.replace(self.gate.match,source=production)
            _,_,_,seg=D._segment(self.row,candidate.resolve(),self.gate)
            self.assertEqual(seg.match.source,candidate.resolve())
    def test_missing_window(self):
        self.row['gate_config']=None
        with self.assertRaisesRegex(ValueError,'production window'):D._segment(self.row,Path('x'),self.gate)
    def test_crosses_window_end(self):
        self.row['size']=12
        with self.assertRaisesRegex(ValueError,'wholly inside'):D._segment(self.row,Path('x'),self.gate)
    def test_wrong_identity(self):
        self.gate.split['func_vram']='D_8000000C'
        with self.assertRaisesRegex(ValueError,'geometry/identity'):D._segment(self.row,Path('x'),self.gate)
    def test_wrong_recipe(self):
        self.gate.match=dataclasses.replace(self.gate.match,config='2.6.3')
        with self.assertRaisesRegex(ValueError,'recipe'):D._segment(self.row,Path('x'),self.gate)
    def test_asm_row_cannot_claim_c_baseline(self):
        self.gate.match=dataclasses.replace(self.gate.match,source_kind='game_asm')
        with self.assertRaisesRegex(ValueError,'production C'):D._segment(self.row,Path('x'),self.gate)

class WorkerIsolation(unittest.TestCase):
    def test_worker_uses_explicit_view_in_fresh_interpreter(self):
        result=types.SimpleNamespace(returncode=0,stdout='{"exact":true,"total":0}',stderr='')
        with patch.object(D.subprocess,'run',return_value=result) as run:
            self.assertTrue(D.measure_object_row({},Path('x.c'),Path('view'))['exact'])
            self.assertIn('--view',run.call_args.args[0])
            self.assertEqual(run.call_args.kwargs['timeout'],900)
    def test_worker_drops_ambient_compiler_model_overrides(self):
        result=types.SimpleNamespace(returncode=0,stdout='{"exact":true}',stderr='')
        with patch.dict(D.os.environ,AZURE_MASPSX='other-model',AZURE_MASPSX_COMPANION='other-companion'),patch.object(D.subprocess,'run',return_value=result) as run:
            D.measure_object_row({},Path('x.c'),Path('view'))
            self.assertNotIn('AZURE_MASPSX',run.call_args.kwargs['env'])
            self.assertNotIn('AZURE_MASPSX_COMPANION',run.call_args.kwargs['env'])
    def test_malformed_worker_output_is_refused(self):
        result=types.SimpleNamespace(returncode=0,stdout='{}',stderr='')
        with patch.object(D.subprocess,'run',return_value=result):
            self.assertFalse(D.measure_object_row({},Path('x.c'),Path('view'))['exact'])
    def test_worker_compile_failure_is_refused(self):
        result=types.SimpleNamespace(returncode=1,stdout='',stderr='compile failed')
        with patch.object(D.subprocess,'run',return_value=result):
            self.assertFalse(D.measure_object_row({},Path('x.c'),Path('view'))['exact'])

class PlacementLinkBase(unittest.TestCase):
    def setUp(self):
        self.row=dict(id='dungeon/func_81000008',foff=8,size=4,true_name='func_80100008')
        self.seg=types.SimpleNamespace(vram=0x80100008,match=types.SimpleNamespace(link_vram=None))
        self.gate=types.SimpleNamespace(ROOT=Path('view'))
        self.entry=dict(row=self.row['id'],home='dungeon/func_81000004',size=4,vma=self.seg.vram)
    def link_base(self,entry):
        with patch.dict(sys.modules,linklist=types.SimpleNamespace(placement=lambda *a,**kw:entry)):
            return D.text_link_base(self.row,self.seg,self.gate,'dungeon')
    def test_legacy_placement_uses_its_exact_production_window_address(self):
        self.assertEqual(self.link_base(self.entry),self.seg.vram)
        self.assertIsNone(self.seg.match.link_vram)
    def test_wrong_extent_address_and_true_name_refused(self):
        for field,value in [('size',8),('vma',0x8010000C),('home',self.row['id'])]:
            with self.assertRaises(ValueError):self.link_base(dict(self.entry,**{field:value}))
        self.row['true_name']='func_8010000C'
        with self.assertRaises(ValueError):self.link_base(self.entry)
    def test_ordinary_unproven_row_still_refused(self):
        with self.assertRaises(ValueError):self.link_base(None)
    def test_proven_rowbase_remains_authority(self):
        self.seg.match.link_vram=0x80100004
        self.assertEqual(self.link_base(None),0x80100004)

class DispatchAndAppend(unittest.TestCase):
    def test_data_only_preserves_existing_non_exact_text_baseline(self):
        row=dict(id='dungeon/func_80000008',kind='overlay',row_kind='text',
                 exists=True,stock=True,container='dungeon',src_sha='source',
                 gate_config='config/overlays/dungeon_test.overlay.yaml')
        with tempfile.TemporaryDirectory() as td:
            ledger=Path(td)
            before=json.dumps(dict(id=row['id'],exact=False,total=1))+'\n'
            (ledger/'baseline.jsonl').write_text(before)
            with patch.object(V,'rows',return_value=[row]),patch.object(V,'LEDGER',ledger),patch.object(V,'CACHE',ledger/'cache'),patch.object(V,'read_baseline_slus',return_value={}),patch.object(V,'verify_overlay') as score,patch.object(V,'gate_fallback') as gate,patch.object(sys,'argv',['verify.py','--baseline','--data-only','--workers','1']),contextlib.redirect_stdout(io.StringIO()):
                with self.assertRaises(SystemExit):V.main()
            score.assert_not_called();gate.assert_not_called()
            self.assertEqual((ledger/'baseline.jsonl').read_text(),before)

    def test_baseline_cli_does_not_rescore_archived_source(self):
        row=dict(id='dungeon/D_80000008',kind='overlay',row_kind='data',
                 exists=True,stock=True,container='dungeon',src_sha='stale-registry')
        with tempfile.TemporaryDirectory() as td:
            ledger=Path(td)
            with patch.object(V,'rows',return_value=[row]),patch.object(V,'verify_data') as score,patch.object(V,'LEDGER',ledger),patch.object(sys,'argv',['verify.py','--baseline','--data-only','--workers','1']),contextlib.redirect_stdout(io.StringIO()):
                with self.assertRaises(SystemExit):V.main()
            score.assert_not_called()
            self.assertFalse((ledger/'baseline.jsonl').exists())

    def test_data_never_instruction_scored(self):
        row=dict(kind='overlay',row_kind='data')
        with patch.object(V,'verify_data',return_value=dict(exact=True)) as data,patch.object(V,'verify_overlay') as text:
            self.assertTrue(V.verify(row,Path('x.c'))['exact'])
            data.assert_called_once();text.assert_not_called()
    def test_failed_link_is_non_exact(self):
        with patch.object(D,'_measure',side_effect=SystemExit('unresolved relocation')):
            rec=D.verify_object_row({},Path('x.c'),Path('view'))
        self.assertFalse(rec['exact']);self.assertEqual(rec['status'],'failed')

class Rebaseline(unittest.TestCase):
    """The measurement is replaced by a comparison of the bytes of the chosen source with TARGET."""
    TARGET=b'\x04\x40\x02\x80'
    def setUp(self):
        td=tempfile.TemporaryDirectory();self.addCleanup(td.cleanup);self.dir=Path(td.name)
        self.raw=self.dir/'raw/dungeon/D_80000008.c';self.current=self.dir/'src/entry.c'
        for p in (self.raw,self.current):p.parent.mkdir(parents=True)
        self.old=json.dumps(dict(id='dungeon/older',exact=False))+'\n'
        self.baseline=self.dir/'baseline.jsonl';self.baseline.write_text(self.old)
        self.measured=[]
    def measure(self,row,source,view):
        self.measured.append(Path(source))
        try:return D.word_comparison(Path(source).read_bytes(),self.TARGET)
        except OSError as error:return dict(exact=False,status='failed',err=str(error))
    def rebaseline(self,kind='data',dry_run=False):
        row=dict(id='dungeon/D_80000008',kind='overlay',stock=True,row_kind=kind)
        import common
        with patch.object(V,'rows',return_value=[row]),patch.object(V,'raw_path',return_value=self.raw),patch.object(common,'clean_path',return_value=self.current),patch.object(V,'gate_root',return_value=Path('view')),patch.object(V,'LEDGER',self.dir),patch.object(D,'measure_object_row',side_effect=self.measure):
            return V.rebaseline_overlay_objects([row['id']],dry_run)[0]
    def written(self):
        text=self.baseline.read_text();self.assertTrue(text.startswith(self.old))
        return [json.loads(l) for l in text[len(self.old):].splitlines()]
    def test_exact_data_row_without_raw_is_written_from_its_current_source(self):
        self.current.write_bytes(self.TARGET)
        self.assertEqual(self.rebaseline()['outcome'],'rebaselined')
        self.assertEqual(self.measured,[self.current])
        self.assertEqual([(r['id'],r['exact'],r['baseline_source']) for r in self.written()],[('dungeon/D_80000008',True,'current-src-current-carve')])
    def test_one_changed_byte_is_refused(self):
        self.current.write_bytes(self.TARGET[:3]+b'\x81')
        self.assertEqual(self.rebaseline()['outcome'],'refused')
        self.assertEqual(self.measured,[self.current]);self.assertEqual(self.written(),[])
    def test_raw_file_is_used_where_it_is_there(self):
        self.raw.write_bytes(self.TARGET);self.current.write_bytes(b'other')
        self.assertEqual(self.rebaseline()['outcome'],'rebaselined')
        self.assertEqual(self.measured,[self.raw]);self.assertEqual([(r['id'],r['exact'],r['baseline_source']) for r in self.written()],[('dungeon/D_80000008',True,'pinned-raw')])
    def test_differing_raw_file_does_not_fall_back(self):
        self.raw.write_bytes(b'other');self.current.write_bytes(self.TARGET)
        self.assertEqual(self.rebaseline()['outcome'],'refused')
        self.assertEqual(self.measured,[self.raw]);self.assertEqual(self.written(),[])
    def test_unreadable_raw_file_is_refused(self):
        self.current.write_bytes(self.TARGET);self.raw.symlink_to(self.dir/'missing.c')
        self.assertEqual(self.rebaseline()['outcome'],'refused')
        self.assertEqual(self.measured,[self.raw]);self.assertEqual(self.written(),[])
    def test_raw_path_that_cannot_be_examined_is_refused(self):
        self.current.write_bytes(self.TARGET)
        with patch.object(V.os,'lstat',side_effect=PermissionError('no access')):
            self.assertEqual(self.rebaseline()['outcome'],'refused')
        self.assertEqual(self.measured,[]);self.assertEqual(self.written(),[])
    def test_broken_link_on_the_way_to_the_raw_file_is_refused(self):
        self.current.write_bytes(self.TARGET)
        for link in (self.raw.parent,self.raw.parent.parent):
            link.rmdir();link.symlink_to(self.dir/'missing')
            with self.subTest(link=link.name):
                result=self.rebaseline();self.assertEqual(result['outcome'],'refused');self.assertIn('broken link',result['err'])
                self.assertEqual(self.measured,[]);self.assertEqual(self.written(),[])
            link.unlink()
    def test_missing_raw_folder_is_absent(self):
        self.current.write_bytes(self.TARGET);self.raw.parent.rmdir();self.raw.parent.parent.rmdir()
        self.assertEqual(self.rebaseline()['outcome'],'rebaselined')
        self.assertEqual(self.measured,[self.current]);self.assertEqual(self.written()[0]['baseline_source'],'current-src-current-carve')
    def test_dry_run_with_a_raw_file_writes_nothing(self):
        self.raw.write_bytes(self.TARGET);self.current.write_bytes(b'other')
        self.assertEqual(self.rebaseline(dry_run=True)['outcome'],'dry-run')
        self.assertEqual(self.measured,[self.raw]);self.assertEqual(self.written(),[])
    def test_routine_uses_its_current_source_beside_a_raw_file(self):
        self.raw.write_bytes(b'other');self.current.write_bytes(self.TARGET)
        self.assertEqual(self.rebaseline(kind='text')['outcome'],'rebaselined')
        self.assertEqual(self.measured,[self.current]);self.assertEqual(self.written()[0]['baseline_source'],'current-src-current-carve')
    def test_dry_run_writes_nothing(self):
        self.current.write_bytes(self.TARGET)
        for kind in ('data','text'):self.assertEqual(self.rebaseline(kind,dry_run=True)['outcome'],'dry-run')
        self.assertEqual(self.written(),[])

if __name__=='__main__':unittest.main()
