"""Two separate logical jump tables, one physical section and one code cohort."""
import copy
import json
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools' / name) for name in ('gate', 'tu', 'fidelity', '.')]
import aspsx_diff as A
import overlay_data_baseline as D
import overlay_local_gate as O
import overlay_module_gate as G
import overlay_scoped_fingerprint as F
import overlay_switch_allocations as X
import tu_merge as M

BASE = 0x80000000
SOURCE = 'src/town/join.c'
CFG = '2.7.2-cdk-G0'


def row(offset, owner=None):
    name = ('D_' if owner else 'func_') + '%08X' % (BASE + offset)
    r = dict(id='town/' + name, func=name, true_name=name, foff=offset, size=12 if owner else 24,
             container='town', kind='overlay', cfg=CFG, c_path=name+'.c', stock=True,
             gate_config='config/overlays/town_test.overlay.yaml')
    if owner:
        r.update(row_kind='data', data_kind='jump_table', owner=owner['id'], ownership_status='evidenced')
    return r


def assembly(name, number):
    return f'''.text
.globl {name}
.ent {name}
{name}:
.set noreorder
lui $2,%hi($L{number}0)
addiu $2,$2,%lo($L{number}0)
jr $2
nop
.rdata
.align 3
$L{number}0:
.word $L{number}1
.word $L{number}2
.word $L{number}1
.text
$L{number}1:
jr $31
$L{number}2:
nop
.end {name}
.size {name},.-{name}
'''


class Fixture(unittest.TestCase):
    def setUp(self):
        td = tempfile.TemporaryDirectory()
        self.addCleanup(td.cleanup)
        self.root = Path(td.name)
        a, b = row(0x100), row(0x118)
        self.tables = [row(0x40, a), row(0x50, b)]
        self.rows = {r['id']: r for r in self.tables + [a, b]}
        self.ms = [dict(id=r['id'], function=r['func'], source=SOURCE, foff=r['foff'],
                        size=r['size'], vma=r['foff']+BASE) for r in (a, b)]
        self.m = dict(M.switch_allocation(self.tables, self.ms, SOURCE, BASE), key='joined', container='town',
                      members=self.ms, owned_data=[], region='here', recipe=dict(cfg=CFG, row_asflags=''),
                      membership_evidence='members.json', source=SOURCE, headers=['include/common.h'],
                      review_inputs=[SOURCE, 'members.json'], imports=[])
        self.asm = [assembly(m['function'], i+1) for i, m in enumerate(self.ms)]

class SwitchChain(Fixture):
    def test_one_section_in_creation_order_and_one_internal_word(self):
        X.validate_ownership(self.m, self.rows)
        names = [m['function'] for m in self.ms]
        self.assertEqual(X.tables(self.m), [(64, 12, names[0]), (80, 12, names[1])])
        self.assertEqual(G.payload_spec(self.m), [('.text.'+names[0], 24), ('.rodata', 28),
                                                 ('.text.'+names[1], 24)])
        native = X.native_manifest(self.m)
        self.assertEqual([d['kind'] for d in native['owned_data']], ['switch_table', 'alignment', 'switch_table'])
        G.N.validate_switch_assembly(native, ''.join(self.asm))
        for old, new in [('$L20:', '$L90:'), ('.word $L21', '.word $L11'), ('.word $L22', ''),
                         ('%lo($L20)', '%lo($L10)'), ('.align 3', '.align 2')]:
            with self.subTest(old=old), self.assertRaises(ValueError):
                G.N.validate_switch_assembly(native, ''.join(self.asm).replace(old, new))

    def test_no_padding_after_even_table(self):
        self.tables[0]['size'] = 16
        self.m.update(M.switch_allocation(self.tables, self.ms, SOURCE, BASE))
        X.validate_ownership(self.m, self.rows)
        self.assertEqual(len(X.native_manifest(self.m)['owned_data']), 2)
        for off in (76, 84, 88):
            self.tables[1]['foff'] = off
            self.m.update(M.switch_allocation(self.tables, self.ms, SOURCE, BASE))
            with self.assertRaises(ValueError):
                X.validate(self.m)

    def test_wrong_row_or_slot(self):
        for change in (lambda d, s: d.reverse(), lambda d, s: s.reverse(),
                       lambda d, s: d[1].update(id=d[0]['id']), lambda d, s: s.pop(),
                       lambda d, s: d.pop(),
                       lambda d, s: s[1].update(owner='elsewhere'), lambda d, s: s[1].update(offset=12),
                       lambda d, s: s[1].update(size=8), lambda d, s: d[1].update(size=8),
                       lambda d, s: d[1].update(vma=d[0]['vma']), lambda d, s: d[1].update(source='x.c'),
                       lambda d, s: s[1].update(source='x.c'), lambda d, s: s[1].update(size=0)):
            m = copy.deepcopy(self.m)
            change(m['data_members'], X.rodata(m)['slots'])
            with self.subTest(change=change), self.assertRaises(ValueError):
                X.validate(m)
        # The other routine of the cohort: a possible shape, so the registry has to refuse it.
        m = copy.deepcopy(self.m)
        X.rodata(m)['slots'][1]['owner'] = self.ms[0]['function']
        X.validate(m)
        with self.assertRaisesRegex(ValueError, 'ownership is not evidenced'):
            X.validate_ownership(m, self.rows)
        for field, value in [('owner', self.ms[0]['id']), ('data_kind', 'other'), ('ownership_status', 'guess'),
                             ('true_name', 'D_80000054')]:
            rid = self.tables[1]['id']
            with self.assertRaises(ValueError):
                X.validate_ownership(self.m, {**self.rows, rid: dict(self.rows[rid], **{field: value})})

    def test_table_load_that_gcc_263_leaves_to_the_assembler(self):
        long = 'lui $2,%hi($L10)\naddiu $2,$2,%lo($L10)\njr $2\nnop'
        asm = ''.join(self.asm)
        self.assertEqual(asm.count(long), 1)
        native = X.native_manifest(self.m)
        check = lambda text, m=native: G.N.validate_switch_assembly(m, asm.replace(long, text))
        check('lw $2,$L10($2)\n#nop\nj $2')
        for bad in ('lw $2,$L20($2)\nj $2', 'lw $2,$L10+4($2)\nj $2', 'lw $2,$L10($2)\nj $3', 'lw $3,$L10($2)\nj $3',
                    'lw $2,$L10($2)\nnop\nj $2', 'lw $2,$L10($2)\njr $31', 'la $2,$L10\nj $2'):
            with self.subTest(bad=bad), self.assertRaisesRegex(ValueError, 'dispatch'):
                check(bad)
        # Only the separated models: a module of another model keeps its rule.
        with self.assertRaises(ValueError):
            check('lw $2,$L10($2)\n#nop\nj $2', dict(native, allocations=None))

    def test_owners_out_of_order_and_a_section_longer_than_its_tables(self):
        # The registry agrees with the exchanged owners: only the order of the routines is wrong.
        a, b = self.tables
        turned = [dict(a, owner=b['owner']), dict(b, owner=a['owner'])]
        m = dict(self.m, **M.switch_allocation(turned, self.ms, SOURCE, BASE))
        with self.assertRaisesRegex(ValueError, 'owners out of order'):
            X.validate_ownership(m, {**self.rows, **{d['id']: d for d in turned}})
        for more in (-4, 4, 8):
            m = copy.deepcopy(self.m)
            X.rodata(m)['size'] += more
            with self.subTest(more=more), self.assertRaisesRegex(ValueError, 'incomplete switch allocation'):
                X.validate(m)

    def test_main_module_may_have_switch_tables_and_no_other_payload(self):
        m = dict(self.m, container='main')
        self.assertTrue(F.main_payload(m))
        self.assertTrue(F.main_payload(dict(container='main', owned_data=[], members=self.ms)))
        for change in (dict(allocation_model=None), dict(allocation_model=G.Z.P.MODEL), dict(allocation_model='other'),
                       dict(owned_data=[dict(kind='switch_table')]), dict(allocations=[], allocation_model=None)):
            with self.subTest(change=change):
                self.assertFalse(F.main_payload(dict(m, **change)))
        for change in (dict(data_members=[]), dict(allocations=[]), dict(data_members=self.m['data_members'][:1])):
            with self.subTest(change=change), self.assertRaises(ValueError):
                F.main_payload(dict(m, **change))

    def test_project_both_contexts_and_raw_word_as_one_piece(self):
        def segment(lo, hi, source=SOURCE):
            match = O.MatchEntry(lo, hi-lo, 'D_%08X' % (BASE+lo), CFG, self.root/source, 'group') if source else None
            return O.Segment(0, 'c' if match else 'raw', lo, hi, BASE+lo, 'tmp', match=match)
        left, pad, right = segment(64, 76), segment(76, 80, None), segment(80, 92)
        blob = b'a'*12 + bytes(4) + b'b'*12 + b'c'*48
        def project(segs):
            return G.Z.project_storage(self.m, segs, blob, self.root, self.root)
        for segs in ([left, pad, right], [segment(60, 80, None), right], [left, segment(76, 96, None)]):
            self.assertEqual(project(segs), [dict(section='.rodata', foff=64, size=28)])
            self.assertEqual([s.bytes_path.read_bytes() for s in segs if s.module_key], [blob[:28]])
        for segs in ([left, right], [left, pad, segment(80, 92, 'foreign.c')],
                     [left, segment(76, 80), right], [left, pad, segment(80, 88)], [left, pad, right, right]):
            with self.assertRaises(ValueError):
                project(segs)
        with self.assertRaisesRegex(ValueError, 'match identity'):
            project([left, pad, D.dataclasses.replace(right, match=left.match)])
        with self.assertRaisesRegex(ValueError, 'short linked'):
            G.Z.project_storage(self.m, [left, pad, right], blob[:24], self.root, self.root)
        segs = [right]
        self.assertEqual(project(segs), [dict(section='.rodata', foff=80, size=12)])
        self.assertEqual(segs[0].bytes_path.read_bytes(), b'b'*12)

    def test_checked_in_single_table_descriptors_and_native_records(self):
        doc = json.loads((ROOT/'config/overlays/modules.json').read_text())
        for m in doc['modules']:
            if not X.enabled(m) or len(m['data_members']) != 1:
                continue
            a = m['data_members'][0]
            d = X.rodata(m)
            owner = d['slots'][0]['owner']
            member = next(b for b in m['members'] if b['function'] == owner)
            old = M.switch_allocation(dict(a, owner=member['id'], true_name=a['symbol']),
                                      m['members'], m['source'], a['vma']-a['foff'])
            for k, value in old.items():
                self.assertEqual(json.dumps(value), json.dumps(m[k]))
            expected = [dict(kind='switch_table', section='.rodata', foff=a['foff'], vma=a['vma'],
                             size=a['size'], owner=owner)]
            self.assertEqual(json.dumps(X.native_manifest(m)['owned_data']), json.dumps(expected))

    def test_row_selection(self):
        proof = [dict(id=m['id'], offset=16*i, bytes=12) for i, m in enumerate(self.ms)]
        def select(switches, rows):
            return M.switch_data_rows(self.root, self.root, dict(container='town'),
                                      [dict(m, module='joined') for m in self.ms], 'joined',
                                      dict(switch_tables=switches), rows)
        self.assertEqual(select(proof, self.rows), self.tables)
        for bad in (proof[::-1], proof[:1]*2, [proof[0], dict(proof[1], offset=12)]):
            with self.assertRaises(M.Refused):
                select(bad, self.rows)
        for change in (dict(foff=76), dict(size=8), dict(owner='foreign'), dict(source_row='copy')):
            with self.assertRaises(M.Refused):
                select(proof, {**self.rows, self.tables[1]['id']: dict(self.tables[1], **change)})
        with self.assertRaises(M.Refused):
            select(proof, dict(self.rows, duplicate=dict(self.tables[1], id='duplicate')))


class LedgerFixture(Fixture):
    def write(self, path, obj):
        p = self.root / path
        p.parent.mkdir(parents=True, exist_ok=True)
        if path.endswith('.yaml'):
            p.write_text(O.yaml.safe_dump(obj))
        else:
            p.write_text(''.join(json.dumps(r)+'\n' for r in obj) if path.endswith('.jsonl') else json.dumps(obj))

    def setUp(self):
        super().setUp()
        self.source = self.root / SOURCE
        self.source.parent.mkdir(parents=True)
        self.source.write_text('/* toy switch owners */\n')
        self.write('config/overlays/modules.json', dict(schema=G.SCHEMA, modules=[self.m]))
        self.write('config/overlays/town.rowbase.jsonl', [dict(region='here', base_confidence='proven',
                   foff_start='0', foff_end='0x200', delta=hex(BASE))])
        self.write('ledger/rows.jsonl', self.rows.values())
        self.write('ledger/layout.jsonl', [dict(id=i, path=SOURCE) for i in self.rows])
        self.write('ledger/layout_inline.jsonl', [dict(member_id=m['id'], tu_new=SOURCE) for m in self.ms])
        group = dict(container='town', module='join.c', module_index=1)
        self.write('members.json', dict(ledger_group=group, members=list(self.rows), confidence='strong',
                                        basis=['test'], coverage_complete=True))
        self.assign = [dict(id=i, **group) for i in self.rows]
        self.write('ledger/modules.jsonl', self.assign)
        self.levels = [dict(id=m['id'], level=3, pins_left=0, tail_jumps=0, l4_residue=[]) for m in self.ms]
        self.write('ledger/levels.jsonl', self.levels)
        self.write('ledger/baseline.jsonl', [])
        self.container = self.root/'work/disc/containers/TOWN_TOWN.BIN'
        self.container.parent.mkdir(parents=True)
        self.container.write_bytes(bytes(512))
        self.records = [dict(D.measurement(d, bytes(12), bytes(12), G.sha(self.source), self.source,
                        self.container, 'town', BASE+d['foff'], 'proven', switch_owner=d['owner'],
                        foff=d['foff'], switch_context=X.switch_context(self.m, bytes(76), self.root, G)), id=d['id'])
                        for d in self.tables]

    def load(self):
        self.assertEqual(G.load_modules(self.root), [self.m])

class Registry(LedgerFixture):
    @unittest.skipUnless((ROOT / 'PIN').is_file(), 'verify imports the project PIN')
    def test_only_switch_measurement_requests_a_view_before_graph_validation(self):
        import verify as V
        for kind in ('jump_table', 'native_prefix'):
            with patch.object(V, 'ROOT', self.root), patch.dict(V._ROOTS, clear=True), \
                 patch.object(V.subprocess, 'run') as run, patch.object(D, 'measure_object_row', return_value={}):
                V.verify_data(dict(self.tables[0], data_kind=kind), self.source)
                self.assertEqual('--for-switch-measurement' in run.call_args.args[0], kind == 'jump_table')

    def test_only_absent_level_and_exact_owner_measurement(self):
        self.assertEqual(G._load_modules(self.root, measuring=self.tables[0]['id']), [self.m])
        with self.assertRaisesRegex(ValueError, 'missing exact'):
            self.load()
        self.write('ledger/baseline.jsonl', self.records)
        self.load()
        fp = F.screening(self.m, {r['id']: r for r in self.levels}, {r['id']: r for r in self.records}, G)
        self.assertIsNone(fp[self.tables[0]['id']]['level'])
        for fields in (dict(exact=False), dict(exact=1), dict(switch_owner='foreign'), dict(foff=0),
                       dict(bytes=4), dict(placement='unproven'), dict(status='failed'), dict(src_sha='old'),
                       dict(proof='text'), dict(relocations='masked')):
            self.write('ledger/baseline.jsonl', self.records + [dict(self.records[1], **fields)])
            with self.subTest(fields=fields), self.assertRaisesRegex(ValueError, 'missing exact'):
                self.load()
        self.write('ledger/baseline.jsonl', self.records)
        self.source.write_text('changed')
        with self.assertRaisesRegex(ValueError, 'missing exact'):
            self.load()

    def test_a_different_data_model_cannot_use_the_exception(self):
        self.write('ledger/baseline.jsonl', self.records)
        m = copy.deepcopy(self.m)
        del m['allocation_model'], m['allocations'], m['section_order']
        m['owned_data'] = []
        for i, d in enumerate(m['data_members']):
            d['foff'] = 0x100 - 24 + i*12
            d['vma'] = BASE+d['foff']
            self.rows[d['id']]['foff'] = d['foff']
            m['owned_data'].append(dict(kind='switch_table', section='.rodata', foff=d['foff'],
                                        vma=d['vma'], size=12, owner=self.ms[i]['function']))
        self.write('ledger/rows.jsonl', self.rows.values())
        self.write('config/overlays/modules.json', dict(schema=G.SCHEMA, modules=[m]))
        with self.assertRaisesRegex(KeyError, self.tables[0]['id']):
            G.load_modules(self.root)
        self.write('ledger/levels.jsonl', self.levels+[dict(self.levels[0], id=d['id'], level=2) for d in self.tables])
        self.assertEqual(G.load_modules(self.root), [m])

    def test_present_levels_and_code_keep_their_screens(self):
        self.write('ledger/baseline.jsonl', self.records)
        d = dict(self.levels[0], id=self.tables[1]['id'], level=2)
        self.write('ledger/levels.jsonl', self.levels+[d])
        self.load()
        for change in (dict(level=-1), dict(level=0), dict(level=1), dict(pins_left=1), dict(tail_jumps=1),
                       dict(l4_residue=['unknown'])):
            self.write('ledger/levels.jsonl', self.levels+[dict(d, **change)])
            with self.assertRaisesRegex(ValueError, 'data prefix eligibility'):
                self.load()
        for code in (self.levels[:1], [self.levels[0], dict(self.levels[1], level=2)]):
            self.write('ledger/levels.jsonl', code)
            with self.assertRaises((ValueError, KeyError)):
                self.load()

    def test_long_receipt_digests_must_agree(self):
        a = self.tables[0]
        a['size'] = 16
        self.m.update(M.switch_allocation(self.tables,self.ms,SOURCE,BASE))
        self.write('ledger/rows.jsonl',self.rows.values())
        self.write('config/overlays/modules.json',dict(schema=G.SCHEMA,modules=[self.m]))
        for rec in self.records:
            rec['switch_context'] = X.switch_context(self.m, bytes(76), self.root, G)
        self.records[0].update(D.measurement(a, bytes(16), bytes(16), G.sha(self.source), self.source,
                                             self.container, 'town', BASE+64, 'proven'))
        self.write('ledger/baseline.jsonl',self.records)
        self.load()
        self.records[0]['generated_sha'] = '0'*64
        self.write('ledger/baseline.jsonl',self.records)
        with self.assertRaisesRegex(ValueError,'stale switch table'):
            self.load()

    def test_switch_copies_and_conflicting_ledgers(self):
        self.write('ledger/baseline.jsonl', self.records)
        a,b = self.tables
        lev = dict(self.levels[0], id=b['id'], level=2)
        self.write('ledger/levels.jsonl', self.levels+[dict(id=b['id'], level=-1), lev])
        with self.assertRaisesRegex(ValueError, 'duplicate switch level'):
            self.load()
        self.write('ledger/levels.jsonl', self.levels+[lev])
        self.write('ledger/modules.jsonl', self.assign+[dict(self.assign[1], module='other.c')])
        with self.assertRaisesRegex(ValueError, 'duplicate switch assignment'):
            self.load()
        self.write('ledger/modules.jsonl', self.assign)
        self.load()
        for rid,home in [(b['id'],a['id']), (a['owner'],b['owner'])]:
            self.write('ledger/layout.jsonl', [dict(id=i, path=SOURCE) for i in self.rows if i!=rid])
            self.write('ledger/rows.jsonl', [dict(r, source_row=home) if r['id']==rid else r
                                             for r in self.rows.values()])
            with self.assertRaisesRegex(ValueError, 'placed copy'):
                self.load()

    def test_missing_switch_inputs_are_diagnosed(self):
        self.write('ledger/baseline.jsonl', self.records)
        self.write('ledger/levels.jsonl', self.levels[:1])
        with self.assertRaisesRegex(ValueError, 'code level'):
            self.load()
        rid = self.tables[1]['id']
        self.write('ledger/levels.jsonl', self.levels+[dict(self.levels[0], id=rid, level=2)])
        self.write('ledger/baseline.jsonl', self.records[:1])
        with self.assertRaisesRegex(ValueError, 'data baseline'):
            self.load()
        self.write('ledger/layout.jsonl', [dict(id=i, path=SOURCE) for i in self.rows if i!=rid])
        self.write('ledger/rows.jsonl', [r for i,r in self.rows.items() if i!=rid])
        with self.assertRaisesRegex(ValueError, 'registry row'):
            self.load()

    def test_duplicate_assignment_and_occupied_padding(self):
        self.write('ledger/baseline.jsonl', self.records)
        self.write('ledger/modules.jsonl', self.assign+self.assign[:1])
        with self.assertRaisesRegex(ValueError, 'cohort'):
            self.load()
        self.write('ledger/modules.jsonl', self.assign)
        self.write('ledger/rows.jsonl', [*self.rows.values(), self.tables[1]])
        with self.assertRaisesRegex(ValueError, 'duplicate row'):
            self.load()
        self.write('ledger/rows.jsonl', [*self.rows.values(), dict(row(76), size=4)])
        with self.assertRaisesRegex(ValueError, 'occupies'):
            self.load()


@unittest.skipUnless(shutil.which('mipsel-linux-gnu-as'), 'MIPS binutils required')
class Objects(LedgerFixture):
    def assemble(self, name, indices):
        obj = self.root / (name+'.o')
        asm = ''.join(self.asm[i].replace('.text', '.section .text.'+self.ms[i]['function']+',"ax",@progbits')
                      .replace('.rdata', '.section .rodata,"a",@progbits') for i in indices)
        subprocess.run(['mipsel-linux-gnu-as', '-EL', '-march=r3000', '-G0', '-o', obj, '-'],
                       input=asm, text=True, check=True)
        return obj

    def setUp(self):
        super().setUp()
        (self.root/'tools').symlink_to(ROOT/'tools')
        self.obj = self.assemble('joined', [0, 1])
        self.retail = bytearray(0x200)
        for i, d in enumerate(self.tables):
            vma = BASE + self.ms[i]['foff']
            struct.pack_into('<3I', self.retail, d['foff'], vma+16, vma+20, vma+16)
            struct.pack_into('<6I', self.retail, vma-BASE, 0x3c028000, 0x24420000+d['foff'],
                             0x00400008, 0, 0x03e00008, 0)
        self.container.write_bytes(self.retail)
        self.write('config/overlays/town.rodata_owners.jsonl',
                   [dict(id=r['id'], foff=r['foff'], rodata_size=r['size'], owner=r['owner'],
                         rodata='jump_table', ownership_status='evidenced') for r in self.tables])
        self.write('split.json', [dict(r, func_vram=r['func'], result='MATCH', config=CFG) for r in self.tables])
        self.write('ledger/splits/town.jsonl', json.loads((self.root/'split.json').read_text()))
        for d in self.tables:
            (self.root / d['c_path']).symlink_to(self.source)
        window = dict(file_start=0, file_end=512, vram_start=BASE)
        self.write(self.tables[0]['gate_config'], dict(name='town_test', options=dict(target_path=str(self.container)),
                   standalone_build=dict(window=window, split_results='split.json',
                                         matched_sources=[dict(results='split.json', source_dir=str(self.root))])))

    def measure(self, d):
        with patch.object(D, '_gate', return_value=O), patch.object(O, 'ROOT', self.root), \
             patch.object(O, '_RODATA_OWNERS', {}), patch.object(O, 'compile_c_segments', return_value=[self.obj]):
            return D.verify_object_row(d, self.source, self.root)

    def test_measurement_still_checks_other_matches_in_the_window(self):
        split = []
        modules = [self.m]
        for off, kind, model in [(16, 'native_prefix', dict(prefix_provenance='proof')),
                                  (32, 'function_table', dict(allocation_model=G.Z.P.MODEL))]:
            r = row(off, self.ms[0])
            (self.root / r['c_path']).symlink_to(self.source)
            split.append(dict(r, data_kind=kind, func_vram=r['func'], result='MATCH', config=CFG))
            modules.append(dict(model, data_members=[dict(id=r['id'], foff=off, size=12, symbol=r['func'])]))
        self.write('split.json', split)
        sb = dict(matched_sources=[dict(results='split.json', source_dir=str(self.root))])
        with patch.object(O, 'ROOT', self.root), patch.object(O, '_RODATA_OWNERS', {}):
            # These two other matches use their own extent and identity screens.
            matches, _ = O.load_matches(sb, 0, 512, 'town', measurement_modules=modules)
            self.assertEqual(len(matches), 2)
            for other in modules[1:]:
                with self.assertRaisesRegex(ValueError, 'lacks one complete'):
                    O.load_matches(sb, 0, 512, 'town', measurement_modules=[m for m in modules if m != other])

    def test_entries_under_their_row_number_are_bound_to_their_place(self):
        names = [m['function'] for m in self.ms]
        text = lambda o: [s['name'] for s in G.sections(o) if s['name'].startswith('.text.')]
        self.assertEqual(D.bind_entries(self.m, self.obj, self.rows, self.root, G), self.obj)
        whole = D.switch_bytes(self.m, self.obj, self.root, self.root, self.container, G)
        def renamed(new):
            out = self.root/'renamed.o'
            args = [x for a, b in zip(names, new) if a != b for x in
                    ('--redefine-sym', a+'='+b, '--rename-section', '.text.%s=.text.%s' % (a, b))]
            subprocess.run(['mipsel-linux-gnu-objcopy', *args, self.obj, out], check=True)
            return out
        rows = copy.deepcopy(self.rows)
        rows[self.ms[1]['id']]['func'] = 'func_90000118'
        obj = renamed([names[0], 'func_90000118'])
        bound = D.bind_entries(self.m, obj, rows, self.root, G)
        self.assertEqual(text(bound), ['.text.'+n for n in names])
        with patch.object(G, 'rows', return_value=rows):
            self.assertEqual(D.switch_bytes(self.m, obj, self.root, self.root, self.container, G), whole)
        for new in ([names[0], 'func_90000200'], ['func_90000118', names[1]], ['func_90000118', 'func_90000200']):
            with self.subTest(new=new), self.assertRaisesRegex(ValueError, 'order or name'):
                D.bind_entries(self.m, renamed(new), rows, self.root, G)
        with self.assertRaisesRegex(ValueError, 'order or name'):
            D.bind_entries(self.m, self.assemble('turned', [1, 0]), rows, self.root, G)
        with self.assertRaisesRegex(ValueError, 'inventory'):
            D.bind_entries(self.m, self.assemble('alone', [0]), rows, self.root, G)

    def test_first_measurement_selects_the_owned_table_at_its_real_address(self):
        records = []
        for d in self.tables:
            rec = self.measure(d)
            self.assertTrue(rec['exact'], rec)
            self.assertEqual((rec['bytes'], rec['link_vram'], rec['switch_owner']),
                             (d['size'], BASE+d['foff'], d['owner']))
            records.append(dict(rec, id=d['id']))
        self.write('ledger/baseline.jsonl', records)
        self.load()
        self.retail[80] ^= 4
        self.container.write_bytes(self.retail)
        self.assertFalse(self.measure(self.tables[1])['exact'])
        self.assertTrue(self.measure(self.tables[0])['exact'])

    def test_worker_can_start_two_pending_cohorts(self):
        # A disjoint second cohort has no measurements yet either.
        first = self.m
        rows = [row(0x180), row(0x198)]
        data = [row(0xc0+i*16, r) for i,r in enumerate(rows)]
        ms = [dict(m, id=r['id'], function=r['func'], foff=r['foff'], vma=BASE+r['foff'])
              for m,r in zip(self.ms, rows)]
        other = 'src/town/second.c'
        (self.root/other).write_bytes(self.source.read_bytes())
        for m in ms:
            m['source'] = other
        second = dict(first,source=other)
        second.update(M.switch_allocation(data,ms,other,BASE), key='second', members=ms,
                      membership_evidence='second.json', review_inputs=[other,'second.json'])
        self.write('config/overlays/modules.json', dict(schema=G.SCHEMA, modules=[first,second]))
        group = dict(container='town', module='two.c', module_index=2)
        ids = [r['id'] for r in data+rows]
        self.write('second.json', dict(ledger_group=group, members=ids, confidence='strong',
                                       coverage_complete=True, basis=['test']))
        self.write('ledger/rows.jsonl', list(self.rows.values())+data+rows)
        self.write('ledger/layout.jsonl', [dict(id=i,path=other if i in ids else SOURCE) for i in list(self.rows)+ids])
        self.write('ledger/layout_inline.jsonl', [dict(member_id=m['id'],tu_new=m['source']) for m in self.ms+ms])
        self.write('ledger/levels.jsonl', self.levels+[dict(self.levels[0], id=m['id']) for m in ms])
        self.write('ledger/modules.jsonl', self.assign+[dict(id=i,**group) for i in ids])
        self.assertTrue(self.measure(self.tables[0])['exact'])
        with self.assertRaisesRegex(ValueError, 'missing exact'):
            G.graph(self.root)

    def test_stale_or_contradictory_measurements_do_not_authorize_graph(self):
        rr = [dict(self.measure(d), id=d['id']) for d in self.tables]
        self.write('ledger/baseline.jsonl', rr)
        self.load()
        for field in ('gate_config', 'object_sha'):
            self.write('ledger/baseline.jsonl', [rr[0], dict(rr[1], **{field:'wrong'})])
            with self.assertRaisesRegex(ValueError, field):
                G.graph(self.root)
        self.write('ledger/baseline.jsonl', rr)
        for pos in (0x118, 76, 80):
            bad = bytearray(self.retail)
            bad[pos] ^= 4
            self.container.write_bytes(bad)
            with self.assertRaisesRegex(ValueError, 'stale'):
                G.graph(self.root)
        failed = self.measure(self.tables[1])
        self.assertEqual(failed['subs'], 1)
        self.write('ledger/baseline.jsonl', [rr[0], dict(failed, id=self.tables[1]['id'], exact=True)])
        with self.assertRaisesRegex(ValueError, 'subs'):
            G.graph(self.root)

    def test_changed_include_invalidates_switch_measurement(self):
        header = self.root/'include/common.h'
        header.parent.mkdir(exist_ok=True)
        self.source.write_text('#include "common.h"\nint target(void){ return CASE; }\n')
        header.write_text('#define CASE 4\n')
        self.write('ledger/baseline.jsonl', [dict(self.measure(d), id=d['id']) for d in self.tables])
        self.load()
        header.write_text('#define CASE 0\n')
        with self.assertRaisesRegex(ValueError, 'stale switch.*includes'):
            G.graph(self.root)

    def test_measurement_uses_the_actual_split_source_and_container(self):
        b = self.tables[1]
        split = json.loads((self.root/'split.json').read_text())
        kind = split[1].pop('data_kind')
        self.write('split.json', split)
        self.assertIn('data_kind', self.measure(b)['err'])
        split[1]['data_kind'] = kind
        self.write('split.json', split)
        alias = self.root/b['c_path']
        alias.unlink()
        alias.write_text('/* foreign */')
        self.assertIn('source', self.measure(b)['err'])
        alias.unlink()
        alias.symlink_to(self.source)
        other = self.root/'wrong.bin'
        other.write_bytes(self.retail)
        self.retail[80] ^= 4
        self.container.write_bytes(self.retail)
        cfg = O.yaml.safe_load((self.root/b['gate_config']).read_text())
        cfg['options']['target_path'] = str(other)
        self.write(b['gate_config'], cfg)
        self.assertIn('different retail container', self.measure(b)['err'])

    def test_legacy_fingerprint_binds_latest_first_measurement(self):
        self.write('ledger/baseline.jsonl', self.records)
        with patch.object(G, 'closure', return_value=[]), patch.object(G, 'sha', return_value='fixed'), \
             patch.object(G.shutil, 'which', return_value=str(self.source)):
            before = G.legacy_fingerprint(self.m, self.root, windows=False)
            self.write('ledger/baseline.jsonl', self.records + [dict(self.records[0], object_sha='changed')])
            after = G.legacy_fingerprint(self.m, self.root, windows=False)
        self.assertNotEqual(before['sha256'], after['sha256'])
        self.assertEqual(after['screening'][self.tables[0]['id']]['baseline']['object_sha'], 'changed')

    def test_wrong_measurement_source_owner_and_explicit_seed_refused(self):
        for change in (dict(owner=self.ms[0]['id']), dict(ownership_status='guess'), dict(size=8)):
            self.assertFalse(self.measure(dict(self.tables[1], **change))['exact'])
        self.source = self.root/'other.c'
        self.source.write_text('/* foreign */')
        self.assertIn('source', self.measure(self.tables[1])['err'])
        self.write('ledger/levels.jsonl', self.levels+[dict(id=self.tables[1]['id'], level=-1)])
        self.assertIn('eligibility', self.measure(self.tables[1])['err'])

    def test_one_new_table_measures_without_counting_its_code_or_gnu_tail(self):
        d = self.tables[0]
        self.m.update(M.switch_allocation(d, self.ms[:1], SOURCE, BASE), members=self.ms[:1])
        self.write('config/overlays/modules.json', dict(schema=G.SCHEMA, modules=[self.m]))
        self.write('ledger/modules.jsonl', self.assign[::2])
        evidence = json.loads((self.root/'members.json').read_text())
        self.write('members.json', dict(evidence, members=[d['id'], d['owner']]))
        split = json.loads((self.root/'split.json').read_text())
        self.write('split.json', split[:1])
        self.obj = self.assemble('single', [0])
        rec = self.measure(d)
        self.assertTrue(rec['exact'], rec)
        self.assertEqual(rec['bytes'], 12)
        self.write('ledger/baseline.jsonl', [dict(rec, id=d['id'])])
        self.load()
        self.write('ledger/baseline.jsonl', [dict(rec, id=d['id'], exact=False)])
        with self.assertRaisesRegex(ValueError, 'missing exact'):
            self.load()

    def test_nonzero_disc_gap_and_changed_code_refused(self):
        for off in (79, 0x118):
            self.retail[off] ^= 1
            self.container.write_bytes(self.retail)
            rec = self.measure(self.tables[1])
            self.assertFalse(rec['exact'])
            self.assertIn('code or alignment', rec['err'])
            self.retail[off] ^= 1

    def test_both_objects_have_to_own_all_words_and_dispatches(self):
        cooked, pad = G.Z.prepare(self.m, self.obj.read_bytes(), self.root)
        self.assertEqual(pad[0]['trimmed'], 4)
        ma = A.View(A.read_elf(cooked))
        ge = copy.deepcopy(ma)
        ge.obj.sections = {'.text': bytes(48), '.rdata': ma.obj.sections['.rodata']}
        ge.obj.relocs = [('.rdata',) + r[1:] for r in ma.obj.relocs if r[0]=='.rodata']
        ge.rel = {('.rdata', off): v for (sec, off), v in ma.rel.items() if sec == '.rodata'}
        for i, m in enumerate(self.ms):
            ge.funcs[m['function']] = ('.text', 24*i, 24*i+24)
            for pos in (0, 4):
                ge.rel['.text', 24*i+pos] = ma.rel['.text.'+m['function'], pos]
        X.check_views(self.m, ma, ge, {})
        def dirty(view, section):
            data = bytearray(view.obj.sections[section])
            data[15] = 1
            view.obj.sections[section] = bytes(data)
        for target, section in [(ma, '.rodata'), (ge, '.rdata')]:
            for change in (lambda v: dirty(v, section), lambda v: v.rel.pop((section, 20)),
                           lambda v: v.obj.symbols.update(hidden=(section, 12, 'local', 4)),
                           lambda v: v.rel.update({(section, 20): v.rel[section, 0]}),
                           lambda v: v.obj.relocs.append((section, 12, '32', None, 0))):
                bad = copy.deepcopy(target)
                change(bad)
                with self.assertRaises(ValueError):
                    X.check_views(self.m, bad if target is ma else ma, bad if target is ge else ge, {})
        ge.rel['.text', 28] = ge.rel['.text', 4]
        with self.assertRaisesRegex(ValueError, 'does not address'):
            X.check_views(self.m, ma, ge, {})

    def test_gap_has_no_spanning_symbol_or_code_reference(self):
        saved = self.asm[0]
        self.asm[0] = saved.replace('$L10:', '.globl long_data\nlong_data:\n.size long_data,16\n$L10:')
        self.obj = self.assemble('span', [0,1])
        self.assertIn('symbol in switch alignment', self.measure(self.tables[1])['err'])
        self.asm[0] = saved.replace('jr $2\nnop', 'lui $3,%hi($L10+12)\naddiu $3,$3,%lo($L10+12)')
        self.obj = self.assemble('ref', [0,1])
        struct.pack_into('<II', self.retail, 264, 0x3c038000, 0x2463004c)
        self.container.write_bytes(self.retail)
        self.assertIn('targets switch alignment', self.measure(self.tables[1])['err'])

    def test_signed_low_relocation_at_second_table(self):
        self.asm[0] = self.asm[0].replace('.word $L11\n.word $L12\n.word $L11',
                                          '.rept 8192\n.word $L11\n.endr')
        self.tables[0]['size'] = 32768
        self.tables[1]['foff'] = 64+32768
        for i,member in enumerate(self.ms):
            member['vma'] += 0x9000
            member['foff'] += 0x9000
            name = 'func_%08X' % member['vma']
            self.asm[i] = self.asm[i].replace(member['function'], name)
            member['function'] = name
        self.m.update(M.switch_allocation(self.tables, self.ms, SOURCE, BASE))
        obj = self.assemble('wide', [0,1])
        cooked, _ = G.Z.prepare(self.m, obj.read_bytes(), self.root)
        view = A.View(A.read_elf(cooked))
        native = X.native_manifest(self.m)
        G.N.validate_relocations(native, view)
        view.rel['.text.'+self.ms[1]['function'], 0] = ('HI16', ('sec','.rodata',0))
        with self.assertRaisesRegex(ValueError, 'does not address'):
            G.N.validate_relocations(native, view)

    def test_prove_rebases_only_the_second_dispatch(self):
        for i in range(2):
            self.assemble('joined_m%02d' % i, [i])
        self.write('spec.json', dict(modules=[dict(key='joined', source=SOURCE)]))
        self.write('members.json', [dict(m, cfg=CFG, module='joined', path=str(i)+'.c') for i, m in enumerate(self.ms)])
        def compile_obj(root, src, cfg, work, name, **kw):
            return self.root / (name+'.o'), ''
        with patch.object(M, 'compile_obj', side_effect=compile_obj):
            ok, res = M.prove(self.root, self.root)
            self.assertTrue(ok, res)
            self.assertEqual([s['offset'] for s in res['joined']['switch_tables']], [0, 16])
            raw = self.obj.read_bytes()
            original = self.asm[:]
            for i,indices,name in [(0,[0],'joined_m00'), (1,[0,1],'joined'), (0,[0,1],'joined')]:
                before = (self.root/(name+'.o')).read_bytes()
                self.asm[i] = original[i].replace('.text\n$L%d1:' % (i+1),
                    'occupied:\n.word 0\n.text\n$L%d1:' % (i+1))
                self.assemble(name,indices)
                ok, res = M.prove(self.root,self.root)
                self.assertFalse(ok)
                self.assertIn('symbol', res['joined']['merged_other_sections']['switch_error'])
                (self.root/(name+'.o')).write_bytes(before)
                self.asm[i] = original[i]
            self.asm[0] = '.rdata\n' + original[0]
            self.assemble('joined', [0,1])
            ok, res = M.prove(self.root,self.root)
            self.assertFalse(ok)
            self.assertIn('order', res['joined']['merged_other_sections']['switch_error'])
            headers = G.Z.elf_headers(raw)[2]
            for section, byte in [('.rodata', 15), ('.rodata', 16), ('.rodata', 28),
                                  ('.text.'+self.ms[1]['function'], 4), ('.text.'+self.ms[1]['function'], 6)]:
                bad = bytearray(raw)
                bad[headers[section][1][4]+byte] ^= 4
                self.obj.write_bytes(bad)
                self.assertFalse(M.prove(self.root, self.root)[0], (section, byte))

    def test_install_measurement_writes_all_or_none(self):
        args = (self.root, M.Freezer(self.root, self.root/'base'), self.m, self.rows, self.tables,
                self.obj.read_bytes(), G.sha(self.source))
        window = self.tables[1]['gate_config']
        self.tables[1]['gate_config'] = 'config/overlays/missing.overlay.yaml'
        with self.assertRaisesRegex(M.Refused, 'window'):
            M.first_switch_baselines(*args)
        self.assertFalse(M.jl(self.root/'ledger/baseline.jsonl'))
        self.tables[1]['gate_config'] = window
        p = 'ledger/splits/town.jsonl'
        split = M.jl(self.root/p)
        self.write(p, split[:1])
        with self.assertRaisesRegex(M.Refused, 'split row'):
            M.first_switch_baselines(*args)
        self.assertFalse(M.jl(self.root/'ledger/baseline.jsonl'))
        self.write(p, split)
        self.retail[80] ^= 4
        self.container.write_bytes(self.retail)
        with self.assertRaises(M.Refused):
            M.first_switch_baselines(*args)
        self.assertFalse(M.jl(self.root/'ledger/baseline.jsonl'))
        self.retail[80] ^= 4
        self.container.write_bytes(self.retail)
        M.first_switch_baselines(*args)
        self.load()

    def _install_fixture(self):
        work = self.root / 'draft'
        self.source.unlink()
        ms = [dict(m, module='joined', name=m['function'], path='src/town/%d.c' % i, cfg=CFG)
              for i, m in enumerate(self.ms)]
        self.write('draft/spec.json', dict(container='town', header='include/test.h', modules=[
            dict(key='joined', source=SOURCE, members=[m['id'] for m in ms])]))
        self.write('draft/members.json', ms)
        self.write('config/overlays/modules.json', dict(schema=G.SCHEMA, modules=[]))
        self.write('ledger/layout_inline.jsonl', [])
        self.write('ledger/modules.jsonl', [dict(r, confidence='strong') for r in self.assign])
        paths = {m['id']: m['path'] for m in ms}
        paths.update({d['id']: m['path'] for d, m in zip(self.tables, ms)})
        # Keep one table in its owner's file and one at the sparse layout's default path.
        del paths[self.tables[1]['id']]
        old_table = self.root/'src/town'/self.tables[1]['c_path']
        old_table.write_text('/* retired data */')
        self.write('ledger/layout.jsonl', [dict(id=k, path=v) for k, v in paths.items()])
        for p in ['config/names.tsv', 'config/slus_006.14.symbols.txt', 'config/overlays/abs_syms.txt',
                  'draft/tree/include/test.h']:
            (self.root/p).parent.mkdir(parents=True, exist_ok=True)
            (self.root/p).touch()
        contents = ''
        for i, m in enumerate(ms):
            text = 'void %s(void) {}\n' % m['name']
            for folder in (self.root, work/'pre'):
                (folder/m['path']).parent.mkdir(parents=True, exist_ok=True)
                (folder/m['path']).write_text(text)
            contents += text
            self.assemble('joined_m%02d' % i, [i])
        (work/'tree'/SOURCE).parent.mkdir(parents=True)
        (work/'tree'/SOURCE).write_text(contents)
        def compile_obj(root, src, cfg, work, name, **kw):
            return self.root / (name+'.o'), ''
        return work, old_table, compile_obj

    def test_install_preserves_conflicting_assignments_and_sources(self):
        work, old_table, compile_obj = self._install_fixture()
        with patch.object(M, 'compile_obj', side_effect=compile_obj):
            path = 'ledger/modules.jsonl'
            original = M.jl(self.root/path)
            for member in (original[0], original[2]):
                duplicate = original + [dict(member, module='other.c')]
                self.write(path, duplicate)
                with self.assertRaisesRegex(M.Refused, 'duplicate switch assignment'):
                    M.install(self.root, work, self.root/'base', gate=False)
                self.assertEqual(M.jl(self.root/path), duplicate)
            self.write(path, original)
            other = row(0x180)
            old_table.write_text('void func_80000180(void) {}')
            self.write('ledger/rows.jsonl', list(self.rows.values()) + [other])
            layout = 'ledger/layout.jsonl'
            self.write(layout, M.jl(self.root/layout)+[dict(id=other['id'], path=str(old_table.relative_to(self.root)))])
            with self.assertRaisesRegex(M.Refused, 'collides with a default row path'):
                M.install(self.root, work, self.root/'base', gate=False)
            self.assertEqual(old_table.read_text(), 'void func_80000180(void) {}')

    def test_install_repoints_every_row_and_regenerates_the_graph(self):
        work, old_table, compile_obj = self._install_fixture()
        with patch.object(M, 'compile_obj', side_effect=compile_obj):
            _, bad = M.install(self.root, work, self.root/'base', gate=False)
        self.assertFalse(bad)
        self.assertFalse(old_table.exists())
        self.assertEqual(G.graph(self.root)['edges'][0]['rows'], list(self.rows))
        self.assertEqual(set(M.load_repo(self.root)[1].values()), {SOURCE})
        self.assertEqual([r['id'] for r in M.jl(self.root/'ledger/baseline.jsonl')],
                         [r['id'] for r in self.tables])
        self.assertEqual(G.load_modules(self.root)[0]['allocations'], self.m['allocations'])

    # The errors that the module gate has to refuse, each planted alone in an accepted module.
    def accepted(self):
        self.write('ledger/baseline.jsonl', [dict(self.measure(d), id=d['id']) for d in self.tables])
        G.graph(self.root)
        self.assertEqual(self.linked(), self.disc())

    def disc(self):
        return bytes(self.retail[64:92])

    def linked(self, obj=None):
        """The .rodata piece of the object as the disc has it: every word and the word between the tables."""
        cooked, _ = G.Z.prepare(self.m, (obj or self.obj).read_bytes(), self.root)
        view = A.View(A.read_elf(cooked))
        N = G.N
        N.validate_relocations(X.native_manifest(self.m), view)
        at = {m['function']: m['vma'] for m in self.ms}
        return X.resolve_storage(self.m, view, X.rodata(self.m), at, A)

    def refused(self, text):
        self.write('ledger/baseline.jsonl', [dict(self.measure(d), id=d['id']) for d in self.tables])
        with self.assertRaisesRegex((ValueError, KeyError), text):
            G.graph(self.root)

    def manifest(self, change):
        m = copy.deepcopy(self.m)
        change(m, X.rodata(m))
        self.write('config/overlays/modules.json', dict(schema=G.SCHEMA, modules=[m]))

    def test_plant_one_table_word_changed(self):
        self.accepted()
        right = self.asm[1]
        self.asm[1] = right.replace('.word $L21\n.word $L22', '.word $L22\n.word $L22')
        self.obj = self.assemble('word', [0, 1])
        self.asm[1] = right
        self.assertNotEqual(self.linked(), self.disc())
        self.refused('missing exact')
        self.obj = self.assemble('again', [0, 1])
        self.accepted()
        for off in range(64, 92, 4):        # and every word of the disc, the one between the tables too
            self.retail[off] ^= 4
            self.container.write_bytes(self.retail)
            with self.subTest(off=off), self.assertRaisesRegex(ValueError, 'stale switch'):
                G.graph(self.root)
            self.retail[off] ^= 4
        self.container.write_bytes(self.retail)
        self.accepted()

    def test_plant_two_tables_swapped(self):
        self.accepted()
        one, two = self.asm
        cut = lambda t: t[t.index('.rdata'):t.index('.text\n$L')]
        self.asm = [one.replace(cut(one), cut(two)), two.replace(cut(two), cut(one))]
        self.obj = self.assemble('swapped', [0, 1])
        with self.assertRaises(ValueError):
            self.linked()
        self.refused('missing exact')
        self.manifest(lambda m, d: m['data_members'].reverse())
        with self.assertRaisesRegex(ValueError, 'cover'):
            G.load_modules(self.root)

    def test_plant_gap_word_changed(self):
        self.accepted()
        self.retail[76] = 1
        self.container.write_bytes(self.retail)
        with self.assertRaisesRegex(ValueError, 'stale switch code, includes, alignment'):
            G.graph(self.root)
        self.assertNotEqual(self.linked(), self.disc())
        self.refused('missing exact')
        self.retail[76] = 0
        self.container.write_bytes(self.retail)
        self.accepted()
        self.asm[0] = self.asm[0].replace('.word $L12\n.word $L11\n', '.word $L12\n.word $L11\n.word 1\n')
        self.obj = self.assemble('gap', [0, 1])
        with self.assertRaises(ValueError):
            self.linked()
        self.refused('missing exact')

    def test_plant_wrong_owner(self):
        self.accepted()
        self.manifest(lambda m, d: d['slots'][1].update(owner=self.ms[0]['function']))
        with self.assertRaisesRegex(ValueError, 'ownership is not evidenced'):
            G.load_modules(self.root)
        # The same wrong owner in every record: only the dispatch of the object still knows.
        wrong = dict(self.tables[1], owner=self.ms[0]['id'])
        self.tables[1].update(wrong)
        self.write('ledger/rows.jsonl', self.rows.values())
        self.write('split.json', [dict(r, func_vram=r['func'], result='MATCH', config=CFG) for r in self.tables])
        self.write('config/overlays/town.rodata_owners.jsonl',
                   [dict(id=r['id'], foff=r['foff'], rodata_size=r['size'], owner=r['owner'],
                         rodata='jump_table', ownership_status='evidenced') for r in self.tables])
        self.m = json.loads((self.root/'config/overlays/modules.json').read_text())['modules'][0]
        X.validate_ownership(self.m, self.rows)
        with self.assertRaises(ValueError):
            self.linked()
        self.refused('missing exact')

    def test_plant_wrong_length(self):
        self.accepted()
        for size in (8, 16):
            self.manifest(lambda m, d: d['slots'][0].update(size=size))
            with self.assertRaises(ValueError):
                G.load_modules(self.root)
        # A consistent wrong length: 16 and 8 bytes, or 12 and 8.
        for sizes in ((16, 12), (12, 8), (8, 12)):
            for d, size in zip(self.tables, sizes):
                d['size'] = size
            b = self.tables[1]
            b['foff'] = 64 + sizes[0] + -sizes[0] % 8
            b['func'] = b['true_name'] = 'D_%08X' % (BASE + b['foff'])
            self.m = dict(self.m, **M.switch_allocation(self.tables, self.ms, SOURCE, BASE))
            X.validate_ownership(self.m, self.rows)
            with self.subTest(sizes=sizes), self.assertRaises(ValueError):
                self.linked()

    def test_plant_a_table_missing(self):
        self.accepted()
        def drop(m, d):
            del m['data_members'][1], d['slots'][1]
            d['size'] = 12
        self.manifest(drop)
        with self.assertRaises(ValueError):
            G.load_modules(self.root)
        self.manifest(lambda m, d: d['slots'].pop())
        with self.assertRaisesRegex(ValueError, 'one distinct data row per switch'):
            G.load_modules(self.root)
        self.manifest(lambda m, d: None)
        self.obj = self.assemble('one', [0])
        with self.assertRaises(ValueError):
            self.linked()

    def test_plant_level_below_two_with_an_inexact_baseline(self):
        self.accepted()
        exact = M.jl(self.root/'ledger/baseline.jsonl')
        rid = self.tables[1]['id']
        level = lambda n: self.write('ledger/levels.jsonl', self.levels + [dict(self.levels[0], id=rid, level=n)])
        for n in (-1, 0, 1, None):          # never, not even with the exact measurement
            level(n)
            with self.subTest(level=n), self.assertRaises((ValueError, TypeError)):
                G.load_modules(self.root)
        self.write('ledger/levels.jsonl', self.levels)
        self.load()                         # the one new case: no level yet, exact measurement
        for change in (dict(exact=False), dict(subs=1), dict(status='failed'), dict(bytes=8)):
            self.write('ledger/baseline.jsonl', [exact[0], dict(exact[1], **change)])
            for n in (-1, 0, 1, None):
                level(n)
                with self.subTest(level=n, change=change), self.assertRaises((ValueError, TypeError)):
                    G.load_modules(self.root)
            self.write('ledger/levels.jsonl', self.levels)
            with self.subTest(change=change), self.assertRaisesRegex(ValueError, 'missing exact'):
                G.load_modules(self.root)


@unittest.skipUnless(shutil.which('mipsel-linux-gnu-as'), 'MIPS binutils required')
class OneRoutineTwoSwitches(unittest.TestCase):
    """One routine with two switches: with an alignment word between its tables, and with none."""
    def case(self, words):
        name = 'func_80000100'
        table = lambda n, count: '.rdata\n.align 3\n$L%d0:\n' % n + '.word $L1\n.word $L2\n'*(count//2) + '.word $L1\n'*(count % 2)
        asm = '.text\n.globl %s\n.ent %s\n%s:\n.set noreorder\n' % (name, name, name)
        for n, count in enumerate(words, 1):
            asm += 'lui $2,%%hi($L%d0)\naddiu $2,$2,%%lo($L%d0)\njr $2\nnop\n' % (n, n) + table(n, count) + '.text\n'
        asm += '$L1:\njr $31\n$L2:\nnop\n.end %s\n.size %s,.-%s\n' % (name, name, name)
        owner = dict(row(0x100), size=40)
        second = 0x40 + words[0]*4 + -words[0]*4 % 8
        tables = [dict(row(f, owner), size=w*4) for f, w in zip((0x40, second), words)]
        ms = [dict(id=owner['id'], function=name, source=SOURCE, foff=0x100, size=40, vma=BASE+0x100)]
        m = dict(M.switch_allocation(tables, ms, SOURCE, BASE), key='one', container='town', members=ms, owned_data=[],
                 source=SOURCE, review_inputs=[SOURCE])
        td = tempfile.TemporaryDirectory()
        self.addCleanup(td.cleanup)
        obj = Path(td.name)/'one.o'
        subprocess.run(['mipsel-linux-gnu-as', '-EL', '-march=r3000', '-G0', '-o', obj, '-'], text=True, check=True,
                       input=asm.replace('.text', '.section .text.'+name+',"ax",@progbits').replace('.rdata', '.section .rodata,"a",@progbits'))
        return asm, owner, tables, m, obj.read_bytes()

    def test_both_tables_are_checked(self):
        for words in ((5, 8), (8, 7)):
            asm, owner, tables, m, blob = self.case(words)
            with self.subTest(words=words):
                rows = {r['id']: r for r in tables+[owner]}
                X.validate_ownership(m, rows)
                native = X.native_manifest(m)
                G.N.validate_switch_assembly(native, asm)
                cooked, _ = G.Z.prepare(m, blob, ROOT)
                view = A.View(A.read_elf(cooked))
                G.N.validate_relocations(native, view)
                # Two tables given as one, with the length of both: the object and the assembly each refuse it.
                whole = dict(tables[0], size=tables[1]['foff']+tables[1]['size']-tables[0]['foff'])
                joined = dict(m, **M.switch_allocation([whole], m['members'], SOURCE, BASE))
                X.validate(joined)
                one = X.native_manifest(joined)
                with self.assertRaises(ValueError):
                    G.N.validate_relocations(one, view)
                with self.assertRaises(ValueError):
                    G.N.validate_switch_assembly(one, asm)
                # The dispatch of the second switch reads the first table.
                at = '.text.func_80000100'
                view.rel[at, 16], view.rel[at, 20] = view.rel[at, 0], view.rel[at, 4]
                with self.assertRaises(ValueError):
                    G.N.validate_relocations(native, view)
