"""Fail-closed ownership and native projection for compiler-owned switch data."""
import dataclasses,sys,tempfile,unittest,subprocess
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tools/gate')]
import overlay_switch_allocations as X
import overlay_native_allocations as Z
import overlay_scoped_fingerprint as F
from gate import overlay_module_gate as G

def manifest():
 return dict(key='test_switch',container='dungeon',allocation_model=X.MODEL,owned_data=[],review_inputs=['src/dungeon/owner.c'],recipe=dict(cfg='2.7.2-cdk-G0',row_asflags=''),data_members=[dict(id='dungeon/table',source='src/dungeon/table.c',symbol='D_80016000',foff=0x1000,vma=0x80016000,size=52)],members=[dict(id='dungeon/owner',source='src/dungeon/owner.c',function='func_80017000',foff=0x2000,vma=0x80017000,size=300),dict(id='dungeon/next',source='src/dungeon/next.c',function='func_8001712C',foff=0x212C,vma=0x8001712C,size=64)],allocations=[dict(section='.rodata',foff=0x1000,vma=0x80016000,size=52,link_alignment=4,slots=[dict(kind='switch_table',offset=0,size=52,owner='func_80017000',source='src/dungeon/owner.c')]),dict(section='.text.*',foff=0x2000,vma=0x80017000,size=364,link_alignment=4)],section_order=['.text.func_80017000','.rodata','.text.func_8001712C'])

class Ownership(unittest.TestCase):
 def test_complete_disjoint_table_and_text(self):
  m=manifest();X.validate(m);self.assertTrue(Z.enabled(m));self.assertEqual(Z.offset(m,0x2000,300),52)
 def test_registry_ownership_evidenced(self):
  X.validate_ownership(manifest(),{'dungeon/table':dict(row_kind='data',data_kind='jump_table',ownership_status='evidenced',owner='dungeon/owner')})
 def test_registry_foreign_or_unevidenced_owner_rejected(self):
  for field,value in [('row_kind','overlay'),('data_kind','literal'),('ownership_status','guessed'),('owner','dungeon/foreign')]:
   row=dict(row_kind='data',data_kind='jump_table',ownership_status='evidenced',owner='dungeon/owner');row[field]=value
   with self.subTest(field=field),self.assertRaises(ValueError):X.validate_ownership(manifest(),{'dungeon/table':row})
 def rejected(self,change):
  m=manifest();change(m)
  with self.assertRaises(ValueError):X.validate(m)
 def test_missing_data_owner(self):self.rejected(lambda m:m.update(data_members=[]))
 def test_foreign_switch_owner(self):self.rejected(lambda m:m['allocations'][0]['slots'][0].update(owner='foreign'))
 def test_foreign_owner_source(self):self.rejected(lambda m:m['allocations'][0]['slots'][0].update(source='src/other.c'))
 def test_unbound_owner_source(self):self.rejected(lambda m:m.update(review_inputs=[]))
 def test_literal_table_rejected(self):self.rejected(lambda m:m['allocations'][0]['slots'][0].update(kind='u32_words'))
 def test_partial_data_row(self):self.rejected(lambda m:m['data_members'][0].update(size=48))
 def test_function_gap(self):self.rejected(lambda m:m['members'][1].update(foff=0x2130,vma=0x80017130))
 def test_partial_code(self):self.rejected(lambda m:m['allocations'][1].update(size=360))
 def test_load_delta(self):self.rejected(lambda m:m['allocations'][0].update(vma=0x80016004))
 def test_extra_storage(self):self.rejected(lambda m:m['allocations'].append(dict(section='.data',foff=0x3000,vma=0x80018000,size=4,link_alignment=4)))
 def test_section_order(self):self.rejected(lambda m:m['section_order'].reverse())
 def test_mixed_prefix(self):self.rejected(lambda m:m.update(owned_data=[dict(kind='switch_table')]))
 def test_outside_proven_map(self):
  with self.assertRaises(ValueError):X.validate(manifest(),region=dict(foff_start='0x1000',foff_end='0x2100'))

@dataclasses.dataclass
class Segment:
 start:int
 end:int
 kind:str
 vram:int
 name:str='raw'
 match:object=None
 bytes_path:object=None
 index:int=0
 section:str='.ovlseg_0000'
 module_key:object=None
 @property
 def size(self):return self.end-self.start

@unittest.skipUnless((ROOT/"toolchain/compilers/gcc-2.7.2-cdk/gcc").is_file(), "toolchain/ (made by tools/setup.sh) is not here")
class PromotedParameter(unittest.TestCase):
 def test_public_word_prototype_and_c89_short_definition_are_compatible(self):
  gcc=ROOT/'toolchain/compilers/gcc-2.7.2-cdk'
  with tempfile.TemporaryDirectory(dir=ROOT/'work') as td:
   td=Path(td);source=td/'parameter.c';source.write_text('typedef short s16; typedef int s32;\ns16 filter(s32);\ns16 filter(value) s16 value; { return value; }\n')
   result=subprocess.run([str(gcc/'gcc'),'-B'+str(gcc)+'/', '-S','-O2','-G0','-Werror',str(source),'-o',str(td/'parameter.s')],capture_output=True,text=True)
   self.assertEqual(result.returncode,0,result.stdout+result.stderr)

class Projection(unittest.TestCase):
 def test_registered_data_context_is_replaced_by_native_switch(self):
  m=manifest()
  with tempfile.TemporaryDirectory(dir=ROOT/'work') as td:
   root=Path(td);out=root/'proof';out.mkdir();(out/'module.bin').write_bytes(b'T'*52+b'C'*364);(out/'receipt.json').write_text('{}')
   segs=[Segment(0x1000,0x1034,'c',0x80016000,match=SimpleNamespace(config=m['recipe']['cfg'],source=root/'src/dungeon/table.c'))]
   with patch.object(G,'load_modules',return_value=[m]),patch.object(G,'build',return_value=({'fingerprint':{'sha256':'test'}},out/'module.bin')):r=G.project_segments(segs,out,'dungeon_test',root)
   self.assertEqual(r[0]['projected_rows'],['dungeon/table']);self.assertEqual(segs[0].kind,'rowbase');self.assertEqual(segs[0].bytes_path.read_bytes(),b'T'*52)
 def test_foreign_data_source_or_recipe_rejected(self):
  m=manifest()
  for source,cfg in [('src/foreign.c',m['recipe']['cfg']),('src/dungeon/table.c','2.8.1-G0')]:
   with self.subTest(source=source,cfg=cfg),tempfile.TemporaryDirectory(dir=ROOT/'work') as td:
    root=Path(td);out=root/'proof';out.mkdir();(out/'module.bin').write_bytes(b'T'*52+b'C'*364);(out/'receipt.json').write_text('{}');segs=[Segment(0x1000,0x1034,'c',0x80016000,match=SimpleNamespace(config=cfg,source=root/source))]
    with patch.object(G,'load_modules',return_value=[m]),patch.object(G,'build',return_value=({'fingerprint':{'sha256':'test'}},out/'module.bin')),self.assertRaisesRegex(ValueError,'canonical switch-data'):G.project_segments(segs,out,'dungeon_test',root)
 def test_required_windows_follow_both_allocations_and_skip_gap(self):
  wins={name:dict(name='dungeon_'+name,standalone_build=dict(window=dict(file_start=lo,file_end=hi))) for name,lo,hi in [('table',0x1000,0x1034),('gap',0x1100,0x1200),('last',0x212C,0x216C)]}
  self.assertEqual(F.required_windows(manifest(),wins,G),['last','table'])
 def test_table_only_window_still_builds_complete_native_tu(self):
  m=manifest()
  with tempfile.TemporaryDirectory(dir=ROOT/'work') as td:
   root=Path(td);out=root/'proof';out.mkdir();(out/'module.bin').write_bytes(b'T'*52+b'C'*364);(out/'receipt.json').write_text('{}')
   segs=[Segment(0x1000,0x1034,'raw',0x80016000)]
   with patch.object(G,'load_modules',return_value=[m]),patch.object(G,'build',return_value=({'fingerprint':{'sha256':'test'}},out/'module.bin')) as build:receipts=G.project_segments(segs,out,'dungeon_test',root)
   build.assert_called_once();self.assertEqual(receipts[0]['projected_rows'],['dungeon/table']);self.assertEqual(segs[0].bytes_path.read_bytes(),b'T'*52)
 def test_native_table_replaces_raw_and_gap_stays_raw(self):
  m=manifest()
  with tempfile.TemporaryDirectory(dir=ROOT/'work') as td:
   root=Path(td);out=root/'proof';out.mkdir();blob=b'T'*52+b'C'*300+b'N'*64;(out/'module.bin').write_bytes(blob);(out/'receipt.json').write_text('{}')
   segs=[Segment(0x1000,0x2000,'raw',0x80016000)]
   for a in m['members']:segs.append(Segment(a['foff'],a['foff']+a['size'],'c',a['vma'],match=SimpleNamespace(config='2.7.2-cdk-G0',source=root/a['source'])))
   with patch.object(G,'load_modules',return_value=[m]),patch.object(G,'build',return_value=({'fingerprint':{'sha256':'test'}},out/'module.bin')):receipts=G.project_segments(segs,out,'dungeon_test',root)
   self.assertEqual(receipts[0]['projected_rows'],[a['id'] for a in G.all_members(m)])
   self.assertEqual([(s.start,s.end) for s in segs if s.kind=='raw'],[(0x1034,0x2000)])
   self.assertEqual([s.bytes_path.read_bytes() for s in segs if s.module_key],[b'T'*52,b'C'*300,b'N'*64])
 @unittest.skipUnless((ROOT/"baserom/slus_006.14").is_file(), "baserom/slus_006.14 (made by tools/setup.sh) is not here")
 def test_partial_function_rejected(self):
  with patch.object(G,'load_modules',return_value=[manifest()]),self.assertRaisesRegex(ValueError,'partial'):G.project_segments([Segment(0x2004,0x212C,'c',0x80017004,match=True)],ROOT/'work','dungeon_test',ROOT)

class JumpTableRow(unittest.TestCase):
 """A jump_table row names the file of its owner, so the records have to say that a switch of that owner makes the table.

 The tree has a module with one separate table (dungeon/table of dungeon/owner), a module whose record lists all that stands
 before its code (dungeon/switch of dungeon/first, dungeon/later of dungeon/second), and a placed copy of the second one."""
 NAMES={'entry':(0x3000,4),'switch':(0x3004,48),'later':(0x3034,12),'first':(0x3040,64),'second':(0x3080,64)}
 def setUp(self):
  t=tempfile.TemporaryDirectory();self.addCleanup(t.cleanup);self.root=Path(t.name)
  one=manifest();one['data_members'][0]['source']='src/dungeon/owner.c'
  def a(name):foff,size=self.NAMES[name];return dict(id='dungeon/'+name,source='src/dungeon/%s.c'%('second' if name in ('second','later') else 'actions'),foff=foff,vma=0x80170000+foff,size=size)
  def d(name,kind,**kw):foff,size=self.NAMES[name];return dict(kw,kind=kind,section='.rodata',foff=foff,vma=0x80170000+foff,size=size)
  two=dict(key='test_owned',container='dungeon',membership_evidence='docs/members.json',members=[dict(a(n),function='func_%08X'%(0x80170000+self.NAMES[n][0])) for n in ('first','second')],data_members=[dict(a(n),symbol='D_%08X'%(0x80170000+self.NAMES[n][0])) for n in ('entry','switch','later')],owned_data=[d('entry','typed_function_pointer',symbol='the_entry',target='func_80173040'),d('switch','switch_table',owner='func_80173040'),d('later','switch_table',owner='func_80173080')])
  self.modules=[one,two];self.rows={};self.layout={};self.records={}
  for m in self.modules:
   for b in m['data_members']+m['members']:self.row(b['id'],b['foff'],b['size'],b.get('symbol') or b['function']);self.layout[b['id']]=b['source']
  self.table('dungeon/table','dungeon/owner');self.table('dungeon/switch','dungeon/first');self.table('dungeon/later','dungeon/second');self.table('dungeon/entry','dungeon/first',data_kind='native_prefix')
  self.placements=[dict(key='test_copy',module='test_owned',members=[])]
  for b in two['data_members']+two['members']:
   rid=b['id'].replace('/','/copy_');self.row(rid,b['foff']+0x6000,b['size'],'%s_%08X'%('D' if 'symbol' in b else 'func',b['vma']+0x10000),source_row=b['id']);self.placements[0]['members'].append(dict(home=b['id'],row=rid))
  self.table('dungeon/copy_switch','dungeon/copy_first');self.table('dungeon/copy_later','dungeon/copy_second');self.rows['dungeon/copy_entry'].update(row_kind='data',data_kind='entry')
 def row(self,rid,foff,size,name,**kw):self.rows[rid]=dict(kw,id=rid,container='dungeon',func=rid[8:],true_name=name,foff=foff,size=size,c_path=rid[8:]+'.c')
 def table(self,rid,owner,**kw):
  r=self.rows[rid];r.update(dict(dict(row_kind='data',data_kind='jump_table',ownership_status='evidenced',owner=owner),**kw))
  self.records[rid]=dict(id=rid,foff=hex(r['foff']),rodata_size=r['size'],rodata='jump_table' if r['data_kind']=='jump_table' else 'pointer',owner=owner,ownership_status='evidenced')
 def write(self):
  import json
  def lines(p,rr):p=self.root/p;p.parent.mkdir(parents=True,exist_ok=True);p.write_text(''.join(json.dumps(r)+'\n' for r in rr))
  lines('ledger/rows.jsonl',self.rows.values());lines('ledger/layout.jsonl',[dict(id=i,path=p) for i,p in self.layout.items()]);lines('config/overlays/dungeon.rodata_owners.jsonl',self.records.values())
  lines('config/overlays/modules.json',[dict(modules=self.modules)]);lines('config/overlays/module_placements.json',[dict(placements=self.placements)])
  for p in set(self.layout.values()):(self.root/p).parent.mkdir(parents=True,exist_ok=True);(self.root/p).write_text('void a(void) {}\n')
 def check(self):
  from gate import source_layout as L
  self.write();return L.validate(self.root)
 def ask(self,rid,change={},record={}):
  import overlay_module_gate,overlay_module_placements
  self.write();row=dict(dict(self.rows[rid],func_vram=rid[8:]),**change)
  with patch.object(overlay_module_gate,'load_modules',lambda root:self.modules),patch.object(overlay_module_placements,'load',lambda *a:self.placements):return X.data_member(self.root,'dungeon',row,dict(self.records[rid],**record))
 def refused(self,change,text='',rid='dungeon/switch'):
  """Both ask: the layout check of the whole tree, and the window gate for the one match."""
  self.setUp();change()
  for ask in (self.check,lambda:self.ask(rid)):
   with self.subTest(text=text,rid=rid,check=ask==self.check):self.assertRaisesRegex(ValueError,text,ask)
 def test_the_tables_of_switches_are_taken(self):
  self.assertEqual(self.check(),len(self.rows))
  for rid in ('dungeon/table','dungeon/switch','dungeon/later','dungeon/copy_switch','dungeon/copy_later'):
   with self.subTest(rid=rid):self.assertEqual(self.ask(rid)[1]['size'],self.rows[rid]['size'])
 def test_a_shared_file_without_a_record_of_the_table_is_refused(self):
  def no_module():self.modules.clear()
  def no_record():del self.records['dungeon/switch']
  def none():self.modules[1]['owned_data']=[];self.modules[1]['members'][0]['function']=None
  def words():self.modules[1]['owned_data'][1].update(kind='u16_parameter_record5')
  with self.subTest('module'):self.refused(no_module,'no data member')
  with self.subTest('rodata record'):self.setUp();no_record();self.assertRaisesRegex(ValueError,'rodata ownership record',self.check)
  with self.subTest('nothing listed, no name'):self.refused(none,'no switch')
  with self.subTest('no switch'):self.refused(words)
 def test_a_third_row_at_the_same_place_is_refused(self):
  def third(row=True,member=False):
   if row:self.rows['dungeon/third']=dict(self.rows['dungeon/switch'],id='dungeon/third',func='third',c_path='third.c');self.layout['dungeon/third']='src/dungeon/actions.c'
   if member:self.modules[1]['data_members'].insert(2,dict(self.modules[1]['data_members'][1],id='dungeon/third'))
  third();self.assertRaisesRegex(ValueError,'no data member.*dungeon/third',self.check)
  self.refused(lambda:third(member=True),'one data member has to stand')
 def test_two_makers_of_one_table_are_refused(self):
  def twice(at):d=self.modules[1]['owned_data'];d.insert(at,dict(d[1],owner='func_80173080'))
  for at in (1,2):
   with self.subTest(at=at):self.refused(lambda:twice(at),'owned rodata layout')
 def test_the_allocation_record_is_validated(self):
  self.refused(lambda:self.modules[1]['owned_data'][1].update(section='.data'),'owned rodata layout')
  self.refused(lambda:self.modules[1].update(allocation_model='another'),'no switch allocation')
  self.refused(lambda:self.modules[0]['allocations'][0]['slots'][0].update(source='src/dungeon/other.c'),'ownership/source',rid='dungeon/table')
  self.refused(lambda:self.modules[1]['owned_data'][1].update(owner=None),'owner outside')
 def test_another_owner_is_refused(self):
  for owner in ('dungeon/second','dungeon/entry','dungeon/nobody','dungeon/copy_first',None):
   with self.subTest(owner=owner):self.refused(lambda:self.table('dungeon/switch',owner))
  for owner in ('dungeon/copy_second','dungeon/first'):
   with self.subTest(copy=owner):self.refused(lambda:self.table('dungeon/copy_switch',owner),rid='dungeon/copy_switch')
 def test_another_file_is_refused(self):
  def ledger():
   for i in ('entry','switch','first'):self.layout['dungeon/'+i]='src/dungeon/other.c'
  self.refused(ledger,'another file than its switch')
  self.refused(lambda:self.modules[1]['data_members'][1].update(source='src/dungeon/table.c'),'source differs')
 def test_a_copy_has_the_place_and_the_name_of_its_module(self):
  c='dungeon/copy_switch'
  def moved(**kw):self.rows[c].update(kw);self.table(c,'dungeon/copy_first')
  self.refused(lambda:moved(foff=0xD004,true_name='D_80187004'),'distance',c)
  self.refused(lambda:moved(true_name='D_80183008'),'distance',c)
  self.refused(lambda:moved(size=44),'extent/identity',c)
  self.refused(lambda:self.placements[0].update(module='test_switch'),'another module',c)
  self.refused(lambda:self.placements[0]['members'].insert(0,dict(home='dungeon/later',row=c)),'no single placement',c)
  self.refused(lambda:self.placements.append(dict(self.placements[0],key='again')),'no single placement',c)
  self.refused(lambda:self.placements[0]['members'].pop(0),'every member of the module once',c)
  self.refused(lambda:self.placements.clear(),'no single placement',c)
 def test_a_copy_has_the_file_of_the_home_of_its_owner(self):
  c='dungeon/copy_switch'
  def elsewhere(**kw):self.rows['dungeon/switch'].update(kw);self.layout.update({'dungeon/'+i:'src/dungeon/elsewhere.c' for i in ('entry','first')})
  for change in (dict(data_kind='native_prefix',ownership_status='guessed'),dict(data_kind='literal')):
   with self.subTest(change=change):self.refused(lambda:elsewhere(**change),'home of the placed table is no evidenced table',c);self.refused(lambda:self.rows['dungeon/switch'].update(change),'',c)
  self.setUp();elsewhere(data_kind='native_prefix')
  for ask in (self.check,lambda:self.ask(c)):self.assertRaisesRegex(ValueError,'source differs from code owner|or its owner has another file',ask)
  self.setUp();self.rows['dungeon/switch'].update(data_kind='native_prefix');self.check();self.ask(c)
 def test_every_member_of_the_module_is_copied_once(self):
  c='dungeon/copy_switch'
  def again(home):
   r=self.rows['dungeon/copy_'+home];self.rows['dungeon/again']=dict(r,id='dungeon/again',func='again',c_path='again.c');self.placements[0]['members'].append(dict(home='dungeon/'+home,row='dungeon/again'))
  def renamed(name):self.rows[c]['true_name']=name
  self.refused(lambda:self.rows['dungeon/copy_first'].update(size=4),'no copy of its home',c)
  self.refused(lambda:self.rows['dungeon/copy_entry'].update(size=8),'',c)
  self.refused(lambda:renamed('func_80183004'),'no copy of its home',c)
  self.refused(lambda:self.rows['dungeon/copy_first'].update(true_name='D_80183040'),'no copy of its home',c)
  self.refused(lambda:self.rows['dungeon/copy_second'].update(source_row='dungeon/owner'),'no copy of its home',c)
  self.refused(lambda:self.rows['dungeon/entry'].update(size=8),'',c)
  for home in ('first','second','switch'):
   with self.subTest(home=home):self.refused(lambda:again(home),'',c)
 def test_a_copy_stands_where_the_placement_records_it(self):
  import json
  c='dungeon/copy_switch'
  def recorded(by=0,**kw):
   for a in self.placements[0]['members']:r=self.rows[a['row']];a.update(dict(foff=r['foff'],vma=int(r['true_name'][-8:],16),size=r['size']),**kw if a['row']==c else {})
   for a in self.placements[0]['members']:
    r=self.rows[a['row']];r.update(foff=r['foff']+by,true_name=r['true_name'][:-8]+'%08X'%(int(r['true_name'][-8:],16)+by))
    if a['row'] in self.records:self.records[a['row']]['foff']=hex(r['foff'])
  self.setUp();recorded();self.check();self.ask(c)
  self.refused(lambda:recorded(by=4),'not where the placement has it',c)
  for change in (dict(foff=0),dict(vma=0x80183000),dict(size=52)):
   with self.subTest(change=change):self.refused(lambda:recorded(**change),'not where the placement has it',c)
  def link(by=0,away=None):
   members=self.placements[0]['members'];self.placements[0]['image']='dungeon/copy';p=self.root/'config/link/dungeon/copy.json';p.parent.mkdir(parents=True,exist_ok=True)
   p.write_text(json.dumps(dict(entries=[dict(kind='padding',foff=0,size=4)]+[dict(row=i,home=a['home'],foff='0x%X'%(self.rows[i]['foff']+by),vma='0x'+self.rows[i]['true_name'][-8:],size=self.rows[i]['size']) for a in members for i in [a['row']] if i!=away])))
  self.setUp();link();self.check()
  for text,change in (('not where the placement has it',lambda:link(by=4)),('link list does not have every copy',lambda:link(away='dungeon/copy_second')),('link list of the placed jump table dungeon/copy_later cannot be read',lambda:self.placements[0].update(image='dungeon/none')),
    ('link list of the placed jump table dungeon/copy_later cannot be read: dungeon/copy, KeyError',lambda:(link(),(self.root/'config/link/dungeon/copy.json').write_text('{"entries":[{"row":"dungeon/copy_first"}]}')))):
   with self.subTest(text=text):self.setUp();change();self.assertRaisesRegex(ValueError,text,self.check)
 def test_nothing_else_stands_where_a_copy_stands(self):
  import copy
  c='dungeon/copy_switch';place='has to stand at the extent'
  def module(ids):
   m=copy.deepcopy(self.modules[1]);m['key']='test_direct'
   for b in m['data_members']+m['members']:b.update(id=ids(b['id']),source='src/dungeon/direct.c',foff=b['foff']+0x6000,vma=b['vma']+0x10000)
   for b in m['owned_data']:b.update(foff=b['foff']+0x6000,vma=b['vma']+0x10000)
   self.modules.append(m)
  self.refused(lambda:module(lambda i:i.replace('/','/copy_')),place,c)
  self.refused(lambda:module(lambda i:i.replace('/','/direct_')),place,c)
  def placement():
   self.placements.append(dict(key='other_copy',module='test_switch',members=[dict(home='dungeon/table',row='dungeon/other')]));self.row('dungeon/other',0x9004,4,'D_80183004',source_row='dungeon/table')
  self.refused(placement,place,c)
 def test_a_record_that_cannot_be_read_names_the_row(self):
  c='dungeon/copy_switch'
  def named(change,rid=c):
   self.setUp();change()
   for ask in (self.check,lambda:self.ask(rid)):self.assertRaisesRegex(ValueError,rid,ask)
  named(lambda:self.rows['dungeon/copy_second'].update(true_name='renamed'))
  named(lambda:self.rows['dungeon/copy_second'].pop('true_name'))
  named(lambda:self.rows.pop('dungeon/copy_second'))
  for rid in (c,'dungeon/table'):named(lambda:self.records[rid].pop('foff'),rid)
 def test_the_match_has_to_be_the_row(self):
  for rid in ('dungeon/switch','dungeon/copy_switch'):
   for change in (dict(foff=0x9008),dict(size=44),dict(true_name='D_wrong'),dict(owner='dungeon/second'),dict(ownership_status='guessed'),dict(row_kind='code'),dict(row_kind=None),dict(id='dungeon/other'),dict(source_row='dungeon/later'),dict(container='town'),dict(c_path='other.c')):
    with self.subTest(rid=rid,change=change),self.assertRaisesRegex(ValueError,'differs from its ledger row'):self.ask(rid,change)
   for change in (dict(owner='dungeon/second'),dict(rodata='numeric'),dict(ownership_status='guessed'),dict(rodata_size=44),dict(foff='0x4'),dict(id='dungeon/other')):
    with self.subTest(rid=rid,record=change),self.assertRaisesRegex(ValueError,'rodata ownership record'):self.ask(rid,record=change)
 def test_placed_rows_of_the_other_kinds_are_refused(self):
  for kind in ('function_table','descriptor_table','native_prefix'):
   with self.subTest(kind=kind):self.setUp();self.table('dungeon/copy_switch','dungeon/copy_first',data_kind=kind);self.assertRaisesRegex(ValueError,'no source rule',self.check)
   # a table with a file of its own row is compared with the path of its owner, and a placed owner has none
   with self.subTest(owner=kind):self.setUp();self.table('dungeon/entry','dungeon/copy_first',data_kind=kind);self.assertRaises(ValueError,self.check)
 def test_the_window_gate_asks_for_every_jump_table_row(self):
  import json,overlay_local_gate as O,overlay_module_gate,overlay_module_placements
  self.write();(self.root/'src/switch.c').write_text('');row=dict(self.rows['dungeon/switch'],func_vram='switch',result='MATCH')
  sb=dict(matched_sources=[dict(results=str(self.root/'rows.json'),source_dir=str(self.root/'src'))])
  for owner,text in (('dungeon/second','ledger row'),('dungeon/first','rodata ownership record')):
   (self.root/'rows.json').write_text(json.dumps([dict(row,owner=owner)]));record=dict(self.records['dungeon/switch'],owner='dungeon/second')
   with patch.object(O,'ROOT',self.root),patch.object(overlay_module_gate,'load_modules',lambda root:self.modules),patch.object(overlay_module_placements,'load',lambda *a:self.placements),patch.object(O,'rodata_owner',lambda *a:record),self.assertRaisesRegex(ValueError,text):O.load_matches(sb,0,0x10000,'dungeon')

if __name__=='__main__':unittest.main()
