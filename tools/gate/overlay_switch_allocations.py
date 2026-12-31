"""One compiler-generated switch table and one natural contiguous text allocation.

The table has its own existing logical data row. It is never copied from retail
or supplied by C literals; native rodata emission and relocation checks own it.
"""
import json,re,struct
import overlay_native_rodata as N
MODEL='separated-switch-allocations-v1'
def enabled(m):return m.get('allocation_model')==MODEL

def validate_ownership(m,rows):
 validate(m)
 data=m['data_members'][0];slot=next(a for a in m['allocations'] if a['section']=='.rodata')['slots'][0]
 owner=next(a for a in m['members'] if a['function']==slot['owner'])
 r=rows[data['id']]
 if (r.get('row_kind'),r.get('data_kind'),r.get('ownership_status'),r.get('owner'))!=('data','jump_table','evidenced',owner['id']):raise ValueError('switch row ownership is not evidenced by the registry')

def validate(m,root=None,region=None):
 if not enabled(m) or m.get('owned_data') or len(m.get('data_members',[]))!=1 or not m.get('members') or any(a.get('body_offset') for a in m['members']):raise ValueError('unsupported separated switch cohort')
 allocations=m.get('allocations',[])
 if len(allocations)!=2 or {a['section'] for a in allocations}!={'.rodata','.text.*'}:raise ValueError('one switch and one text allocation required')
 data=next(a for a in allocations if a['section']=='.rodata');code=next(a for a in allocations if a['section']=='.text.*');row=m['data_members'][0];members=m['members']
 if any(type(a[k]) is not int for a in allocations for k in ['foff','vma','size','link_alignment']) or any(a['size']<=0 or a['size']%4 or a['foff']%4 or a['vma']%4 or a['link_alignment']!=4 for a in allocations):raise ValueError('unaligned/empty switch allocation')
 if data['foff']+data['size']>code['foff'] or data['vma']-data['foff']!=code['vma']-code['foff']:raise ValueError('overlapping/inconsistent switch allocations')
 if tuple(row[k] for k in ['foff','vma','size'])!=tuple(data[k] for k in ['foff','vma','size']):raise ValueError('logical data row does not cover switch allocation')
 if any(a['foff']!=code['foff']+sum(b['size'] for b in members[:i]) or a['vma']!=code['vma']+a['foff']-code['foff'] for i,a in enumerate(members)) or code['size']!=sum(a['size'] for a in members):raise ValueError('text allocation is not the complete natural cohort')
 slots=data.get('slots',[])
 if len(slots)!=1:raise ValueError('one complete compiler switch required')
 slot=slots[0];owners={a['function']:a for a in members}
 if set(slot)!={'kind','offset','size','owner','source'} or slot['kind']!='switch_table' or slot['offset']!=0 or slot['size']!=data['size'] or slot['owner'] not in owners or slot['source']!=owners[slot['owner']]['source'] or slot['source'] not in m['review_inputs']:raise ValueError('switch ownership/source differs')
 if code.get('slots'):raise ValueError('text does not contain literal storage slots')
 names=['.text.'+a['function'] for a in members];cut=next(i+1 for i,a in enumerate(members) if a['function']==slot['owner'])
 if m['section_order']!=names[:cut]+['.rodata']+names[cut:]:raise ValueError('switch section creation order differs')
 if region and any(not int(region['foff_start'],0)<=a['foff']<a['foff']+a['size']<=int(region['foff_end'],0) for a in allocations):raise ValueError('switch allocation outside proven region')

def tables(m):
 """The switch tables that the compiler makes for this module: [(foff, size, function that holds the switch)].

 The allocation record of the module is validated first: the one separate table of this model, or the typed list of
 everything that stands before the code.  A module without a record, or with one of another model, makes none."""
 if m.get('allocation_model') is not None or m.get('allocations'):
  if not enabled(m):raise ValueError('no switch allocation of the module: '+str(m.get('key')))
  validate(m)
  data=next(a for a in m['allocations'] if a['section']=='.rodata');found=[(data['foff']+s['offset'],s['size'],s) for s in data['slots']]
 elif m.get('owned_data'):N.validate_layout(m);found=[(d['foff'],d['size'],d) for d in m['owned_data']]
 else:found=[]
 return [(foff,size,d['owner']) for foff,size,d in found if d['kind']=='switch_table']

def only(found,text):
 if len(found)!=1:raise ValueError('%s (%d found)'%(text,len(found)))
 return found[0]

def address(name):
 """('D' or 'func', the address) of the name that a row has by its place"""
 m=re.fullmatch(r'(D|func)_([0-9A-F]{8})',name)
 if not m:raise ValueError('no name of a place: %r'%name)
 return m[1],int(m[2],16)

def sole(modules,placements,rows,row):
 """No other member of a module and no other copy of a placement stands at the extent of the row."""
 def at(x):return x['foff']<row['foff']+row['size'] and row['foff']<x['foff']+x['size']
 found=[b['id'] for n in modules if n['container']==row['container'] for b in n.get('data_members',[])+n['members'] if b['id']==row['id'] or at(b)]
 found+=[a['row'] for p in placements for a in p['members'] if a['row']==row['id'] or a['row'] in rows and rows[a['row']]['container']==row['container'] and at(rows[a['row']])]
 if found!=[row['id']]:raise ValueError('one data member has to stand at the extent of the jump table, and one function at that of its owner: %s has %s'%(row['id'],', '.join(found) or 'none'))

def recorded(r):
 try:return int(str(r['foff']),0)
 except (KeyError,ValueError):raise ValueError('rodata ownership record without an offset: %s'%r.get('id')) from None

def placed_as(m,p,rows,container):
 """Every member of the module stands once in the placement, and every copy has the size, the kind of name and the distance of its home.

 The coordinates that the placement or its link list records for a copy (foff, vma, size) are those of the row."""
 members={x['id']:x for x in m.get('data_members',[])+m['members']};apart=set()
 if sorted(a['home'] for a in p['members'])!=sorted(members) or len({a['row'] for a in p['members']})!=len(members):raise ValueError('placement does not have every member of the module once')
 for a in p['members']:
  b,h,r=members[a['home']],rows[a['home']],rows[a['row']];name=b.get('symbol') or b['function'];kind,vma=address(r['true_name'])
  if (h['foff'],h['size'],h['true_name'])!=(b['foff'],b['size'],name):raise ValueError('home row differs from the module: '+h['id'])
  if (r['container'],r.get('source_row'),r['size'],kind)!=(container,h['id'],h['size'],address(name)[0]):raise ValueError('placed row is no copy of its home (container, source_row, size, name): '+r['id'])
  apart.add((r['foff']-b['foff'],vma-b['vma']))
 if len(apart)!=1:raise ValueError('placed row is not at the distance of its module')
 for a in p['members']+p.get('projected',[]):
  r=rows[a['row'] if 'row' in a else a['id']];have=dict(foff=r['foff'],size=r['size'],vma=address(r['true_name'])[1])
  if any(k in a and int(str(a[k]),0)!=have[k] for k in have):raise ValueError('placed row is not where the placement has it: '+r['id'])
 if 'projected' in p and sorted(a['id'] for a in p['projected'])!=sorted(a['row'] for a in p['members']):raise ValueError('the link list does not have every copy of the placement once')

def jump_table(modules,placements,records,rows,rid):
 """(module, data member) of a jump_table row, or ValueError with the row: it has to be a table that a switch of its owner makes.

 The row names the file of its owner, so no text of its own shows what it is.  What the ledger says of the row and of its
 owner has to be what the module says: one data member with this extent and name, one switch_table there in the validated
 allocation record, held by the function of the owner, and one file for both.  The rodata_owners record names the same.
 A placed copy is asked through its home: one placement has the row and its owner, as copies of the home table and of
 the function that holds the switch, and it copies the whole module (placed_as).  The home row is evidenced as well, as a
 jump_table or as the native_prefix of its module (the rule of ledger_integrity.py); that it is the table of a switch, the
 allocation record says in both cases."""
 try:return _jump_table(modules,placements,records,rows,rid)
 except (ValueError,LookupError,TypeError,AttributeError) as e:
  if isinstance(e,ValueError) and rid in str(e):raise
  raise ValueError('jump table %s: %s'%(rid,e if isinstance(e,ValueError) else 'its records cannot be read, %s %s'%(type(e).__name__,e))) from e

def _jump_table(modules,placements,records,rows,rid):
 def evidenced(r,kinds):return r.get('row_kind')=='data' and r.get('data_kind') in kinds and r.get('ownership_status')=='evidenced'
 row=rows[rid];owner=rows.get(row.get('owner'))
 if not evidenced(row,('jump_table',)):raise ValueError('no evidenced jump table: '+rid)
 if owner is None or owner['id']==rid or owner.get('row_kind')=='data' or owner['container']!=row['container']:raise ValueError('jump table without the row of a function as its owner: '+rid)
 placed=[p for p in placements for a in p['members'] if a['row']==rid]
 if row.get('source_row'):
  p=only(placed,'jump table row is in no single placement: '+rid);copies={a['row']:a['home'] for a in p['members']}
  if copies[rid]!=row['source_row'] or copies.get(owner['id'])!=owner.get('source_row') or not owner.get('source_row'):raise ValueError('placement does not have the jump table and its owner as copies of their homes: '+rid)
  home,held=rows[row['source_row']],rows[owner['source_row']]
  if not evidenced(home,('jump_table','native_prefix')):raise ValueError('home of the placed table is no evidenced table: '+rid)
 else:
  if placed or owner.get('source_row'):raise ValueError('jump table is not a placed row, but a placement or its owner is: '+rid)
  p,home,held=None,row,owner
 m,a=only([(m,a) for m in modules for a in m.get('data_members',[]) if a['id']==home['id']],'jump table row is no data member of one native module: '+rid)
 if p and p['module']!=m['key'] or m['container']!=row['container'] or home['container']!=row['container']:raise ValueError('jump table is of another module than its record: '+rid)
 if (home['foff'],home['size'],home.get('true_name'))!=(a['foff'],a['size'],a['symbol']) or row['size']!=a['size']:raise ValueError('jump table extent/identity differs from the module: '+rid)
 for r in (home,held)+((row,owner) if p else ()):sole(modules,placements,rows,r)
 function=only([o for foff,size,o in tables(m) if (foff,size)==(a['foff'],a['size'])],'no switch of the module makes this jump table: '+rid)
 b=only([b for b in m['members'] if function and b['function']==function],'the switch of the jump table is in no function of the module: '+rid)
 if b['id']!=held['id'] or home.get('owner')!=b['id']:raise ValueError('jump table owner is not the function that holds the switch: '+rid)
 if (held['foff'],held['size'],held.get('true_name'))!=(b['foff'],b['size'],b['function']):raise ValueError('owner of the jump table differs from the module: '+rid)
 if a['source']!=b['source']:raise ValueError('jump table source differs from its switch: '+rid)
 if p:placed_as(m,p,rows,row['container'])
 r=only([r for r in records if r.get('id')==rid or recorded(r)==row['foff']],'rodata ownership record of the jump table: '+rid)
 if (r.get('id'),recorded(r),r.get('rodata_size'),r.get('owner'),r.get('rodata'),r.get('ownership_status'))!=(rid,row['foff'],row['size'],owner['id'],'jump_table','evidenced'):raise ValueError('rodata ownership record of the jump table differs: '+rid)
 return m,a

def layout_sources(root,rows,rids):
 """{jump_table row: the file that its module names}, from the records of the tree as they are written."""
 def doc(name,key):return json.loads((root/'config/overlays'/name).read_text())[key] if (root/'config/overlays'/name).is_file() else []
 def ledger(family):
  p=root/'config/overlays'/(family+'.rodata_owners.jsonl');return [json.loads(l) for l in p.read_text().splitlines() if l.strip() and l[0]!='#'] if p.is_file() else []
 modules,placements=doc('modules.json','modules'),doc('module_placements.json','placements');records={f:ledger(f) for f in {rows[i]['container'] for i in rids}}
 for p in placements:
  copies={a['row'] for a in p['members']};asked=sorted(copies.intersection(rids))
  if 'image' in p and asked:
   try:p['projected']=[dict(id=e['row'],foff=e['foff'],vma=e['vma'],size=e['size']) for e in json.loads((root/'config/link'/(p['image']+'.json')).read_text())['entries'] if e.get('row') in copies]
   except (OSError,ValueError,LookupError,TypeError,AttributeError) as e:raise ValueError('link list of the placed jump table %s cannot be read: %s, %s %s'%(asked[0],p['image'],type(e).__name__,e)) from e
 return {i:jump_table(modules,placements,records[rows[i]['container']],rows,i)[1]['source'] for i in rids}

def data_member(root,family,row,record):
 """The module and the data member of a jump_table match.  The match has to be the row of the ledger in every field that both have."""
 import overlay_module_gate as G
 import overlay_module_placements as P
 import source_layout as L
 rid='%s/%s'%(family,row['func_vram']);rows=L.registry(root);r=rows.get(rid);modules=G.load_modules(root)
 if r is None:raise ValueError('jump table match has no ledger row: '+rid)
 fields=['row_kind','data_kind','ownership_status','owner','foff','size','true_name']+[k for k in row if k in r or k=='source_row']
 differ=sorted({k for k in fields if row.get(k)!=r.get(k)}|({'config'} if row.get('config',r.get('cfg'))!=r.get('cfg') else set()))
 if differ:raise ValueError('jump table match differs from its ledger row: %s (%s)'%(rid,', '.join(differ)))
 m,a=jump_table(modules,P.load(root,modules),[record],rows,rid)
 if any(L.row_relative(i,root)!=a['source'] for i in (rid,r['owner'])):raise ValueError('jump table or its owner has another file than its switch: '+rid)
 return m,a

def native_manifest(m):
 validate(m);data=next(a for a in m['allocations'] if a['section']=='.rodata');slot=data['slots'][0]
 return dict(m,owned_data=[dict(kind='switch_table',section='.rodata',foff=data['foff'],vma=data['vma'],size=data['size'],owner=slot['owner'])])

def prepare(m,blob,root):
 validate(m,root);cooked,padding=N.prepare_object(native_manifest(m),blob,root/'tools/build/slus_rodata_trim.py')
 return cooked,[] if padding is None else [padding]

def check_views(m,ma,ge,addresses):
 validate(m);expected={a['function'] for a in m['members']}
 if set(ma.funcs)!=expected or set(ge.funcs)!=expected or ma.obj.unknown or ge.obj.unknown:raise ValueError('complete switch function inventory differs')
 if any(body for name,body in ge.obj.sections.items() if name not in {'.text','.rdata','.rodata'}) or any(v[2]=='common' for v in ge.obj.symbols.values()):raise ValueError('unowned genuine switch allocation')
 cursor=0
 for a in m['members']:
  if ma.funcs[a['function']]!=('.text.'+a['function'],0,a['size']) or ge.funcs[a['function']]!=('.text',cursor,cursor+a['size']):raise ValueError('switch text extent/order differs')
  cursor+=a['size']
 if len(ge.obj.sections['.text'])!=cursor:raise ValueError('unaccounted genuine switch text')
 native=native_manifest(m)
 if N.validate_relocations(native,ma)!=N.validate_relocations(native,ge):raise ValueError('genuine switch ownership differs')

def resolve_storage(m,view,allocation,addresses,A):
 if allocation['section']!='.rodata':raise ValueError('unsupported switch storage')
 name='__native_switch_allocation__';assert name not in view.funcs
 section=next(s for s in ['.rdata','.rodata'] if view.obj.sections.get(s));view.funcs[name]=(section,0,allocation['size'])
 try:words,masked=A.resolve_tokens(view,name,allocation['vma'],addresses.get,0x80080994,section_anchors={'.rodata':allocation['vma']})
 finally:del view.funcs[name]
 if masked:raise ValueError('unresolved genuine switch table')
 return struct.pack('<'+'I'*len(words),*words)

def proof(m,raw,cooked,ma,ge,assembly,root,artifacts):
 return N.make_proof(native_manifest(m),raw,cooked,ma,ge,assembly,root/'tools/build/slus_rodata_trim.py',artifacts)
