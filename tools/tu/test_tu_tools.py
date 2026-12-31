#!/usr/bin/env python3
"""Unit tests for the tu7 additions (no compiler, no disc): run with
    python3 -m pytest tools/tu/test_tu_tools.py      or      python3 tools/tu/test_tu_tools.py
"""
import ast
import io
import json
import os
import shutil
import struct
import sys
import tempfile
import unittest
from unittest.mock import patch
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from contextlib import redirect_stderr, redirect_stdout
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import infer_groups as I  # noqa: E402
import switch_tables as S  # noqa: E402
import tu_evidence as E  # noqa: E402
import tu_lib as T  # noqa: E402
import tu_merge as M  # noqa: E402
import tu_placements as P  # noqa: E402


def fn(i, foff, size, home, calls=(), drefs=(), rdata=(), vma_delta=0x80000000):
    return dict(i=i, foff=foff, end=foff + size, vma=foff + vma_delta, row=home, home=home, origin='row', group='',
                rdata=list(rdata), data=len(drefs), calls=['%08X' % c for c in calls],
                drefs=['%08X' % d for d in drefs], brefs=[], xrefs=[])


def unit(name, fns, groups=(), edges=()):
    return dict(summary=dict(unit=name, image=name, container=name.split('/')[0], rdata=['0x0', '0x0'],
                             data=['0x0', '0x100000'], delta='0x80000000'),
                functions=fns, groups=list(groups), edges=list(edges), jump_tables={}, data_fills=[])


class FakeRepo:
    def __init__(self):
        self.rows, self.layout, self.module_of, self.inlined = {}, {}, {}, set()
        self.root = Path('.')
        self.data_rows, self.slus_symbols, self.rows_by_container = {}, {}, {}
        self.overlay_symbols, self.placed_names, self.unplaced_names = set(), {}, {}
        self.modules_placed, self.tables = {}, {}
        self.data = []

    def slus_rows_of(self, name):
        return [i for i, r in self.rows.items() if i.startswith('slus/') and name in (r.get('defs') or [])]

    def registered_data(self, container, lo, hi):
        return any(a < hi and lo < b for a, b in self.data)

    def blob(self, c):
        return b'\0' * 0x100000


class InferTests(unittest.TestCase):
    def model(self, units, **kw):
        return I.Model(None, '.', units=units, repo=FakeRepo(), **kw)

    def test_call_locality_join_and_strong_width(self):
        # f0 is a static-looking helper called only by its neighbour f1 (width 1 -> strong under pd4_cl2)
        fs = [fn(0, 0x100, 0x40, 'u/a'), fn(1, 0x140, 0x40, 'u/b', calls=[0x80000100]), fn(2, 0x180, 0x40, 'u/c')]
        m = self.model({'town/v1': unit('town/v1', fs)})
        ev = m.gap_evidence()
        dec = m.decide(ev)
        self.assertEqual(dec[('town/v1', 'u/a', 'u/b')][:2], ('join', 'inferred-strong'))
        self.assertEqual(dec[('town/v1', 'u/b', 'u/c')][0], 'none')

    def test_cross_image_reorder_is_a_cut_and_wins_conservatively(self):
        a = [fn(0, 0x100, 0x40, 'u/a'), fn(1, 0x140, 0x40, 'u/b'), fn(2, 0x180, 0x40, 'u/c')]
        b = [fn(0, 0x200, 0x40, 'u/b'), fn(1, 0x240, 0x40, 'u/a'), fn(2, 0x280, 0x40, 'u/c')]
        m = self.model({'town/v1': unit('town/v1', a), 'town/v2': unit('town/v2', b)})
        ev = m.gap_evidence()
        self.assertTrue(any(x.startswith('CX:') for x in ev[('u/a', 'u/b')]['cut']))
        self.assertEqual(m.decide(ev)[('town/v1', 'u/a', 'u/b')][0], 'cut')

    def test_bank_order_is_only_a_weak_cut(self):
        a = [fn(0, 0x100, 0x40, 'd/a'), fn(1, 0x140, 0x40, 'd/b')]
        b = [fn(0, 0x200, 0x40, 'd/b'), fn(1, 0x240, 0x40, 'd/a')]
        m = self.model({'dungeon/bank_1': unit('dungeon/bank_1', a), 'dungeon/bank_2': unit('dungeon/bank_2', b)})
        ev = m.gap_evidence()
        self.assertFalse(ev[('d/a', 'd/b')]['cut'])
        self.assertTrue(any(x.startswith('CXB') for x in ev[('d/a', 'd/b')]['weakcut']))

    def test_proven_edges_are_hard(self):
        fs = [fn(0, 0x100, 0x40, 'u/a'), fn(1, 0x140, 0x40, 'u/b', calls=[0x80000100])]
        u = unit('town/v1', fs, edges=[dict(kind='B2', left=0, right=1, at='0x0')])
        m = self.model({'town/v1': u})
        dec = m.decide(m.gap_evidence())
        self.assertEqual(dec[('town/v1', 'u/a', 'u/b')][:2], ('cut', 'proven'))

    def test_interval_edge_drops_inferred_joins(self):
        fs = [fn(0, 0x100, 0x40, 'u/a'), fn(1, 0x140, 0x40, 'u/b', calls=[0x80000100]),
              fn(2, 0x180, 0x40, 'u/c', calls=[0x80000140])]
        u = unit('town/v1', fs, edges=[dict(kind='B1', left=0, right=2, at='0x0')])
        m = self.model({'town/v1': u})
        ev = m.gap_evidence()
        gs = m.groups(ev, m.decide(ev), 'inferred-weak')['town/v1']
        self.assertFalse(any(lo <= 0 and 2 <= hi for lo, hi, _, _ in gs))

    def test_bayes_projection(self):
        b = I.bayes(47, 3, 150, 218)
        self.assertGreater(b['p_cut_0.1'], b['p_cut_0.6'])


class MergeTests(unittest.TestCase):
    def test_identifier_list_definition_extents(self):
        source = ('s32 narrowed(s32 value);\n'
                  's32 narrowed(value)\ns16 value;\n{\n'
                  '    if (value) { return value; }\n    return 0;\n}\n'
                  's32 next(void) { return 1; }\n')
        found, _, _ = M.definitions(source)
        self.assertEqual([f[0] for f in found], ['narrowed', 'next'])
        self.assertEqual(source[found[0][1]:found[0][2]],
                         's32 narrowed(value)\ns16 value;\n')
        self.assertEqual(source[found[0][3]-1], '}')
        for malformed in ('s32 bad(x)\ns16 y;\n{ return 0; }',
                          's32 bad(x, x)\ns16 x;\n{ return 0; }'):
            self.assertEqual(M.definitions(malformed)[0], [])

    def test_body_macro_requires_exact_review_and_refuses_conditionals(self):
        with tempfile.TemporaryDirectory(prefix='tu-macro-') as td:
            root = Path(td)
            (root / 'src').mkdir()
            (root / 'config').mkdir()
            (root / 'config/names.tsv').write_text('')
            row = dict(container='dungeon', cfg='2.7.2-cdk-G0', foff=0, size=4, func='helper')
            spec = dict(container='dungeon', header='include/merged.h', modules=[
                dict(key='test_macro', source='src/merged.c', members=['dungeon/helper'])])
            directive = '#define BODY_VALUE 1'
            with patch.object(M, 'load_repo', return_value=(
                    {'dungeon/helper': row}, {'dungeon/helper': 'src/member.c'})), \
                    patch.object(M, 'compile_obj', return_value=(root / 'unused.o', '')):
                for text, allowed, succeeds in (
                        (directive, [], False),
                        (directive, [directive], True),
                        ('#define BODY_VALUE 2', [directive], False),
                        ('#if BODY_VALUE\n#endif', ['#if BODY_VALUE', '#endif'], False)):
                    (root / 'src/member.c').write_text('int helper(void) {\n' + text + '\nreturn 1;\n}\n')
                    spec['body_directives'] = allowed
                    if succeeds:
                        M.draft(root, spec, root / 'draft', force=True)
                        self.assertIn(directive, (root / 'draft/tree/src/merged.c').read_text())
                    else:
                        with self.assertRaises(M.Refused):
                            M.draft(root, spec, root / 'draft', force=True)

    def test_promoted_c89_definition_extent(self):
        source = ('void shade(s32);\n'
                  'void shade(value)\n    u16 value;\n{\n    sink(value);\n}\n'
                  'void next(void) { shade(1); }\n')
        found, _, _ = M.definitions(source)
        self.assertEqual([f[0] for f in found], ['shade', 'next'])
        self.assertTrue(source[found[0][1]:found[0][3]].startswith('void shade(value)'))
        self.assertTrue(source[found[0][1]:found[0][3]].endswith('sink(value);\n}'))

    def test_unindexed_census_home_needs_no_placements_only_without_copies(self):
        module = dict(container='town', members=[dict(id='town/a', foff=0x1100, vma=0x80001100, size=32)])
        images = {'town/image_1000': dict(foff=0x1000, vma=0x80001000, size=0x1000),
                  'town/ll34_1000': dict(foff=0x1000, vma=0x80001000, size=0x1000),
                  'town/wrong_delta': dict(foff=0x1100, vma=0x80011100, size=32),
                  'town/file_view': dict(foff=0, vma=None, size=0x100000)}
        self.assertEqual(P.unindexed_home_image(module, images, {'town/a': dict(id='town/a')}), 'town/image_1000')
        with self.assertRaises(ValueError):
            P.unindexed_home_image(module, {'town/file_view': images['town/file_view']}, {})
        with self.assertRaises(ValueError):
            P.unindexed_home_image(module, images, {'town/b': dict(id='town/b', source_row='town/a')})
        with self.assertRaises(ValueError):
            P.unindexed_home_image(module, {'town/wrong_delta': images['town/wrong_delta']}, {})

    def test_registered_storage_alias_keeps_data_ownership(self):
        self.assertEqual(M.data_address('D_80100E24_R'), 0x80100E24)
        self.assertEqual(M.data_address('D_80100E24'), M.data_address('D_80100E24_R'))
        self.assertEqual(M.data_address('D_80100E24_1'), 0x80100E24)
        self.assertIsNone(M.data_address('func_80100E24'))

    def test_consolidate_preserves_installed_module_region(self):
        root = self._root()
        try:
            (root / 'config/overlays/modules.json').write_text(json.dumps(dict(modules=[
                dict(container='main', region='r1')])))
            out = M.consolidate_region(root, root / 'base', 'main/img')
            self.assertEqual(out['region'], 'r1')
            rec = next(r for r in M.jl(root / 'config/overlays/main.rowbase.jsonl') if r['region'] == 'r1')
            self.assertEqual([r['region'] for r in rec['consolidated']], ['r1', 'r2'])
        finally:
            shutil.rmtree(root)

    def test_consolidate_refuses_to_orphan_several_module_regions(self):
        root = self._root()
        try:
            (root / 'config/overlays/modules.json').write_text(json.dumps(dict(modules=[
                dict(container='main', region='r1'), dict(container='main', region='r2')])))
            path = root / 'config/overlays/main.rowbase.jsonl'
            before = path.read_bytes()
            with self.assertRaises(M.Refused):
                M.consolidate_region(root, root / 'base', 'main/img')
            self.assertEqual(path.read_bytes(), before)
        finally:
            shutil.rmtree(root)

    def test_consolidate_region_retains_existing_module_name(self):
        root = self._root()
        try:
            (root / 'config/overlays/modules.json').write_text(json.dumps(dict(modules=[
                dict(container='main', region='r1'), dict(container='main', region='r1')])) )
            out = M.consolidate_region(root, root / 'base', 'main/img')
            self.assertEqual(out['region'], 'r1')
            rec = next(r for r in M.jl(root / 'config/overlays/main.rowbase.jsonl') if r['region'] == 'r1')
            self.assertEqual((rec['foff_start'], rec['foff_end']), ('0x1000', '0x2000'))
            self.assertEqual([r['region'] for r in rec['consolidated']], ['r1', 'r2'])
        finally:
            shutil.rmtree(root)

    def test_consolidate_region_refuses_multiple_module_names_without_writing(self):
        root = self._root()
        try:
            p = root / 'config/overlays/main.rowbase.jsonl'
            before = p.read_bytes()
            (root / 'config/overlays/modules.json').write_text(json.dumps(dict(modules=[
                dict(container='main', region='r1'), dict(container='main', region='r2')])) )
            with self.assertRaises(M.Refused):
                M.consolidate_region(root, root / 'base', 'main/img')
            self.assertEqual(p.read_bytes(), before)
        finally:
            shutil.rmtree(root)

    def test_placement_preserves_a_resident_asset_map(self):
        sys.path.insert(0, str(HERE.parent / 'gate'))
        import tu_placements as P
        root = Path(tempfile.mkdtemp(prefix='tu11-test-'))
        try:
            (root / 'docs').mkdir()
            mp = dict(kind='rowbase', container='dungeon', region='engine',
                      asset='work/disc/containers/DUNGEON_DUNGEON.BIN',
                      file_start=0xA3000, file_end=0x100000, delta=0x7FFE5760, basis='resident engine')
            old = dict(symbol='D_800E3D7C', kind='data', vma=0x800E3D7C, foff=0xFE61C,
                       view_bytes=4, owner='retail_asset:work/disc/containers/DUNGEON_DUNGEON.BIN',
                       asset=mp['asset'], map='resident_engine', evidence='docs/home.json')
            (root / 'docs/home.json').write_text(json.dumps(dict(maps={'resident_engine': mp})))
            m = dict(key='test_g00259', container='dungeon', recipe=dict(cfg='2.7.2-cdk-G0', row_asflags=''), imports=[old])
            image = dict(image='dungeon/bank_dest', foff=0xE5D000, size=0x6000, vma=0x8016A800)
            entries = [dict(home='dungeon/home', row='dungeon/copy')]
            with patch('linklist._binding', return_value=old['vma']), patch.object(P, 'storage_image', side_effect=AssertionError):
                desc, evidence_path, proof = P.descriptor(root, m, 'dungeon/home', {'dungeon/bank_dest': image}, None, 'dungeon/bank_dest', entries)
            self.assertEqual(desc['imports'], [dict(old, evidence=evidence_path)])
            self.assertEqual(proof['maps']['resident_engine'], mp)
            self.assertEqual(proof['views'][old['symbol']], desc['imports'][0])
            with patch('linklist._binding', return_value=old['vma'] + 4):
                with self.assertRaisesRegex(ValueError, 'moves without a destination proof'):
                    P.descriptor(root, m, 'dungeon/home', {'dungeon/bank_dest': image}, None, 'dungeon/bank_dest', entries)
        finally:
            shutil.rmtree(root)

    def test_include_facade_replaces_members_once_and_keeps_order(self):
        source = '#include "game.h"\n#include "../one.c"\n#include "../two.c"\n#include "../three.c"\n'
        paths = {'src/ovmovie/one.c': 'src/ovmovie/merged.c',
                 'src/ovmovie/two.c': 'src/ovmovie/merged.c'}
        self.assertEqual(M.rewrite_include_facade(source, 'src/ovmovie/modules/all.c', paths),
                         '#include "game.h"\n#include "../merged.c"\n#include "../three.c"\n')

    def test_c89_grouped_parameter_declarations(self):
        source = ('void project(a, b, c, d, shade)\n'
                  '    Coord8 a, b;\n    Packed8 c, d;\n    u16 shade;\n'
                  '{\n    sink(shade);\n}\nvoid next(void) { }\n')
        found, _, _ = M.definitions(source)
        self.assertEqual([f[0] for f in found], ['project', 'next'])
        self.assertTrue(source[found[0][1]:found[0][3]].endswith('sink(shade);\n}'))
        self.assertEqual(M.definitions(source.replace('Coord8 a, b;', 'Coord8 a, missing;'))[0][0][0], 'next')

    def test_c_string_round_trips(self):
        for raw in (b'a"b\\c\n%d', b'\x82\x60\x82\x61', b'x\x011'):
            lit = M.c_string(raw)
            self.assertEqual(ast.literal_eval(lit).encode('latin1'), raw)

    def test_evidence_line_levels(self):
        self.assertIn('proven (string literals)', M.evidence_line(dict(evidence_level='proven', evidence=['J1:x'])))
        self.assertIn('inferred (adjacency/recipe/locality)',
                      M.evidence_line(dict(evidence_level='inferred-strong', evidence=['CL:x'])))
        self.assertEqual(M.evidence_line({}), '')

    def test_confidence_follows_the_evidence(self):
        rows = [dict(id=i, container='main', module=m, confidence=c) for i, m, c in (
            ('a', 'one.c', 'proven'), ('b', 'one.c', 'proven'), ('c', 'one.c', 'weak'), ('d', 'two.c', 'proven'))]
        self.assertEqual(M.ledger_confidence(dict(evidence_level='proven'), ['b', 'c'], rows), 'proven')
        self.assertEqual(M.ledger_confidence({}, ['a', 'b'], rows), 'proven')
        self.assertEqual(M.ledger_confidence(dict(evidence_level='signed'), ['a', 'b'], rows), 'proven')
        self.assertEqual(M.ledger_confidence({}, ['a', 'c'], rows), 'strong')
        self.assertEqual(M.ledger_confidence({}, ['a', 'd'], rows), 'strong')
        self.assertEqual(M.ledger_confidence({}, ['a', 'new'], rows), 'strong')
        self.assertEqual(M.ledger_confidence(dict(evidence_level='inferred-strong'), ['a', 'b'], rows), 'strong')

    def _root(self):
        root = Path(tempfile.mkdtemp(prefix='tu7-test-'))
        (root / 'config/link/main').mkdir(parents=True)
        (root / 'config/overlays').mkdir(parents=True)
        (root / 'config/link/main/img.json').write_text(json.dumps(dict(
            schema='azure-clean.linklist.v0', image='main/img', container='main', foff='0x1000', size='0x1000',
            vma='0x80401000', entries=[], evidence='test')))
        recs = [dict(schema='azure-clean.rowbase.v1', region='r1', foff_start='0x1100', foff_end='0x1200',
                     delta='0x80400000', base_confidence='proven', proof='p1'),
                dict(schema='azure-clean.rowbase.v1', region='r2', foff_start='0x1400', foff_end='0x1500',
                     delta='0x80400000', base_confidence='solved', proof='p2'),
                dict(schema='azure-clean.rowbase.v1', region='other', foff_start='0x5000', foff_end='0x5100',
                     delta='0x1', base_confidence='proven', proof='p3')]
        (root / 'config/overlays/main.rowbase.jsonl').write_text(
            '# header\n' + ''.join(json.dumps(r) + '\n' for r in recs))
        return root

    def test_consolidate_region_embeds_and_restores(self):
        root = self._root()
        try:
            base = root / 'base'
            out = M.consolidate_region(root, base, 'main/img')
            self.assertEqual(sorted(out['consolidated']), ['r1', 'r2'])
            recs = M.jl(root / 'config/overlays/main.rowbase.jsonl')
            self.assertEqual(len(recs), 2)
            new = next(r for r in recs if r['region'] == 'link_img')
            self.assertEqual((new['foff_start'], new['foff_end']), ('0x1000', '0x2000'))
            self.assertEqual([r['region'] for r in new['consolidated']], ['r1', 'r2'])
            M.restore(root, base)
            self.assertEqual(len(M.jl(root / 'config/overlays/main.rowbase.jsonl')), 3)
        finally:
            shutil.rmtree(root)

    def test_consolidate_region_refuses_foreign_delta(self):
        root = self._root()
        try:
            p = root / 'config/overlays/main.rowbase.jsonl'
            p.write_text(p.read_text().replace('"0x5000"', '"0x1800"').replace('"0x5100"', '"0x1900"'))
            with self.assertRaises(M.Refused):
                M.consolidate_region(root, root / 'base', 'main/img')
        finally:
            shutil.rmtree(root)

    def test_consolidation_keeps_a_live_module_region_name(self):
        root = self._root()
        try:
            (root / 'config/overlays/modules.json').write_text(json.dumps(dict(
                modules=[dict(container='main', region='r1')])) )
            result = M.consolidate_region(root, root / 'base', 'main/img')
            self.assertEqual(result['region'], 'r1')
            record = next(r for r in M.jl(root / 'config/overlays/main.rowbase.jsonl') if r['region'] == 'r1')
            self.assertEqual([r['proof'] for r in record['consolidated']], ['p1', 'p2'])
        finally:
            shutil.rmtree(root)

    def test_header_closure_follows_source_relative_shared_contract(self):
        root = self._root()
        try:
            for directory in ('include/ovmovie', 'include/shared', 'src/ovmovie/modules'):
                (root / directory).mkdir(parents=True, exist_ok=True)
            (root / 'include/ovmovie/merged.h').write_text('#include "../../src/ovmovie/modules/game.h"\n')
            (root / 'src/ovmovie/modules/game.h').write_text('#include "shared/state.h"\n')
            (root / 'include/shared/state.h').write_text('extern int state;\n')
            self.assertEqual(M.header_closure(root, 'include/ovmovie/merged.h'),
                             ['include/ovmovie/merged.h', 'src/ovmovie/modules/game.h', 'include/shared/state.h'])
        finally:
            shutil.rmtree(root)

    def test_file_view_requires_extent_and_derives_only_proven_delta(self):
        root = self._root()
        try:
            sys.path.insert(0, str(HERE.parent))
            from byte_map_format import write, LABELS
            write(root / 'link/ovmovie', dict(schema='azure-clean.linklist.v1',
                image='ovmovie/ovmovie_bin', container='ovmovie', foff=0, size=0x300000,
                vma=None, evidence='Physical file only', census={k: 0 for k in LABELS},
                entries=[dict(kind='padding', foff=0, size=0x300000, evidence='test')]))
            record = dict(schema='azure-clean.rowbase.v1', region='resident', foff_start='0x0',
                          foff_end='0x1B88', delta='0x80176800', base_confidence='proven', proof='prior proof')
            (root / 'config/overlays/ovmovie.rowbase.jsonl').write_text(json.dumps(record) + '\n')
            with self.assertRaises(M.Refused):
                M.consolidate_region(root, root / 'base', 'ovmovie/ovmovie_bin')
            result = M.consolidate_region(root, root / 'base', 'ovmovie/ovmovie_bin', 0, 0x1B88)
            self.assertEqual((result['foff_end'], result['delta']), ('0x1B88', '0x80176800'))
        finally:
            shutil.rmtree(root)

    def _data_hypothesis_root(self, label='proven_data', confidence='solved', registered=False):
        root = self._root()
        (root / 'ledger').mkdir()
        rows = [dict(id='main/registered', container='main', foff=0x1800, size=4)] if registered else []
        (root / 'ledger/rows.jsonl').write_text(''.join(json.dumps(r) + '\n' for r in rows))
        record = dict(region='foreign_guess', foff_start='0x1800', foff_end='0x2100',
                      delta='0x80410000', base_confidence=confidence, proof='old j-solve hypothesis')
        with (root / 'config/overlays/main.rowbase.jsonl').open('a') as f:
            f.write(json.dumps(record) + '\n')
        sys.path.insert(0, str(HERE.parent))
        from byte_map_format import write, LABELS
        write(root / 'link/main', dict(schema='azure-clean.linklist.v1', image='main/img', container='main',
            foff=0x1000, size=0x1000, vma=0x80401000, evidence='test image', census={k: 0 for k in LABELS},
            entries=[dict(kind='asset', foff=0x1800, size=0x800, evidence='census:audit+noncode_confirmed',
                          census_label=label, sha256='a' * 64)]))
        return root, record

    def test_data_hypothesis_supersession_is_explicit_and_preserves_remainder(self):
        root, original = self._data_hypothesis_root()
        try:
            with self.assertRaises(M.Refused):
                M.consolidate_region(root, root / 'strict', 'main/img')
            result = M.consolidate_region(root, root / 'base', 'main/img', supersede_data_hypotheses=True)
            self.assertEqual(result['superseded_data_hypotheses'], ['foreign_guess'])
            records = M.jl(root / 'config/overlays/main.rowbase.jsonl')
            remnant = next(r for r in records if r['region'] == 'foreign_guess')
            self.assertEqual((remnant['foff_start'], remnant['foff_end']), ('0x2000', '0x2100'))
            merged = next(r for r in records if r['region'] == 'link_img')
            self.assertEqual(merged['superseded_data_hypotheses'][0]['original_hypothesis'], original)
            M.restore(root, root / 'base')
            self.assertIn(original, M.jl(root / 'config/overlays/main.rowbase.jsonl'))
        finally:
            shutil.rmtree(root)

    def test_data_hypothesis_supersession_refuses_code_proven_regions_and_registered_rows(self):
        for opts in (dict(label='proven_code'), dict(confidence='proven'), dict(registered=True)):
            with self.subTest(opts=opts):
                root, original = self._data_hypothesis_root(**opts)
                try:
                    before = (root / 'config/overlays/main.rowbase.jsonl').read_bytes()
                    with self.assertRaises(M.Refused):
                        M.consolidate_region(root, root / 'base', 'main/img', supersede_data_hypotheses=True)
                    self.assertEqual((root / 'config/overlays/main.rowbase.jsonl').read_bytes(), before)
                finally:
                    shutil.rmtree(root)

    def test_reattribute_updates_split_ledger_and_rows(self):
        root = Path(tempfile.mkdtemp(prefix='tu7-test-'))
        try:
            (root / 'ledger/splits').mkdir(parents=True)
            (root / 'ledger/splits/main.jsonl').write_text(
                json.dumps(dict(func_vram='func_1', result='MATCH', config='2.7.2')) + '\n' +
                json.dumps(dict(func_vram='func_2', result='MATCH', config='2.6.3-G0')) + '\n')
            (root / 'ledger/rows.jsonl').write_text(
                json.dumps(dict(id='main/func_1', cfg='2.7.2', cell='2.7.2', flags='')) + '\n' +
                json.dumps(dict(id='main/func_2', cfg='2.6.3-G0', cell='2.6.3', flags='-G0')) + '\n')
            fr = M.Freezer(root, root / 'base')
            members = [dict(id='main/func_1', cfg='2.7.2', registered_cfg='2.7.2'),
                       dict(id='main/func_2', cfg='2.6.3-G0', registered_cfg='2.6.3-G0')]
            changed = M.reattribute(root, fr, 'main', members, '2.6.3-G0', 'test')
            self.assertEqual(changed, ['main/func_1'])
            sp = M.jl(root / 'ledger/splits/main.jsonl')
            self.assertEqual((sp[0]['config'], sp[0]['config_was']), ('2.6.3-G0', '2.7.2'))
            self.assertIn('72(c)', sp[0]['config_note'])
            rows = M.jl(root / 'ledger/rows.jsonl')
            self.assertEqual((rows[0]['cfg'], rows[0]['cell'], rows[0]['flags']), ('2.6.3-G0', '2.6.3', '-G0'))
        finally:
            shutil.rmtree(root)


class CompiledTableTests(unittest.TestCase):
    """The tables that the compiler writes, and whether the words on the disc are such a table."""
    LISTING = '''
\t.text
\t.ent\tpick
pick:
\t.frame\t$sp,0,$31
\tsltu\t$2,$4,3
\tbeq\t$2,$0,$L7
$L6:
\t.set\tnoreorder
\tj\t$2
\t.rdata
\t.align\t3
$L5:
\t.word\t$L3
\t.word\t$L4
\t.word\t$L3
\t.text
$L3:
\tli\t$2,1
$L4:
\tli\t$2,2
$L7:
\tj\t$31
\t.end\tpick
'''

    def test_listing(self):
        self.assertEqual(S.parse(self.LISTING), {'pick': [[3, 4, 3]]})
        with self.assertRaises(ValueError):
            S.parse(self.LISTING.replace('.word\t$L4', '.word\t$L9'))

    def test_a_table_is_filed_under_the_row_that_holds_the_routine(self):
        rows = [dict(id='t/a', defs=None, func='func_80000010', true_name=None),
                dict(id='t/b', defs=['func_80000020'], func='x', true_name=None)]
        got, count = S.match('b.c', {'pick': [[1, 2]], 'other': [[1]]}, rows, {'pick': {'func_80000020'}})
        self.assertEqual(got, [dict(id='t/b', source='b.c', func='func_80000020', table=0, targets=[1, 2])])
        self.assertEqual(count, dict(without_row=1, several_addresses=0))
        rows[1]['func'] = 'func_80000030'
        got, count = S.match('b.c', {'pick': [[1, 2]]}, rows, {'pick': {'func_80000020', 'func_80000030'}})
        self.assertEqual((len(got), count), (1, dict(without_row=0, several_addresses=1)))

    def compile_with(self, script):
        """Run the program on one source with this shell script as the compiler: status, stdout, stderr, records."""
        row = dict(id='t/a', func='func_80000010', cfg='9-O2', container='town')
        with tempfile.TemporaryDirectory(prefix='tu-cc-') as td:
            root = Path(td)
            for name, text in (('ledger/rows.jsonl', json.dumps(row)), ('src/a.c', 'switch'), ('config/names.tsv', ''),
                               ('ledger/layout.jsonl', json.dumps(dict(id='t/a', path='src/a.c'))),
                               ('toolchain/compilers/gcc-9/gcc', '#!/bin/sh\n' + script)):
                (root / name).parent.mkdir(parents=True, exist_ok=True)
                (root / name).write_text(text + '\n')
            (root / 'toolchain/compilers/gcc-9/gcc').chmod(0o755)
            with patch.object(S, 'recipes', lambda root: ({'src/a.c': {('9', ())}}, {'src/a.c': [row]})), \
                    patch.dict(sys.modules, {'common': type(sys)('common')}):
                sys.modules['common'].parse_cfg = lambda cfg: ('9', ())
                out, err = io.StringIO(), io.StringIO()
                with redirect_stdout(out), redirect_stderr(err), \
                        patch.object(S, 'ProcessPoolExecutor', ThreadPoolExecutor):
                    status = S.main(['--root', td, '--out', str(root / 'out')])
            return status, json.loads(out.getvalue()), err.getvalue()

    def test_a_compiler_that_fails_in_silence_is_a_failure(self):
        write = 'while [ "$1" != -o ]; do shift; done; echo "%s" > "$2"\n'
        for script in ('exit 1', 'echo " "; exit 1', write % 'x' + 'exit 1', 'exit 0', write % ' '):
            status, said, err = self.compile_with(script)
            self.assertEqual((status, said['not_compiled'], 'src/a.c' in err), (1, 1, True), script)
        status, said, err = self.compile_with(write % '.text')
        self.assertEqual((status, said['not_compiled'], err), (0, 0, ''))

    def test_words_of_the_disc(self):
        self.assertTrue(T.fits([0x10C, 0x110, 0x10C], 0x100, 0x120, [3, 4, 3]))
        for words in ([0x10C, 0x110], [0x10C, 0x110, 0x110], [0x110, 0x10C, 0x110], [0x10C, 0x112, 0x10C],
                      [0x10C, 0x120, 0x10C]):
            self.assertFalse(T.fits(words, 0x100, 0x120, [3, 4, 3]), words)

    def test_a_copy_uses_the_source_of_its_source_row(self):
        repo = FakeRepo()
        repo.rows = {'t/copy': dict(source_row='t/a'), 't/a': dict(func='func_80000010'),
                     't/round': dict(source_row='t/round')}
        repo.tables = {'t/a': {'func_80000010': [[1, 2]]}}
        self.assertEqual(T.compiled_tables(repo, (0, 8, 't/copy', None, 'row'), 0x80500000), [[1, 2]])
        self.assertIsNone(T.compiled_tables(repo, (0, 8, 't/round', None, 'row'), 0x80500000))

    def test_a_table_belongs_to_its_routine_only(self):
        repo = FakeRepo()
        repo.rows = {'t/a': dict(func='func_80000010', true_name='func_80100010')}
        repo.tables = {'t/a': {'func_80100050': [[1, 2]]}}          # the routine 0x40 bytes after the start
        first, inner = (0, 0x40, 't/a', 't/a', 'row'), (0x40, 0x80, None, 't/a', 'inside:t/a')
        self.assertIsNone(T.compiled_tables(repo, first, 0x80500000))
        self.assertEqual(T.compiled_tables(repo, inner, 0x80500040, 0x40), [[1, 2]])
        self.assertIsNone(T.compiled_tables(repo, (0x44, 0x80, None, 't/a', 'inside:t/a'), 0x80500044, 0x44))

    def test_an_address_of_the_executable_is_no_key_to_other_rows(self):
        f = (0, 8, 'slus/b', 'slus/b', 'row')
        repo = FakeRepo()
        name = 'func_80500000'
        repo.rows = {'slus/a': dict(defs=[name]), 'slus/b': dict(defs=[name]), 'slus/c': {},
                     'town/other': dict(defs=[name])}
        repo.layout = {'slus/a': 'a.c', 'slus/c': 'c.c', 'town/other': 'o.c'}
        for other in ('town/other', 'slus/c'):
            repo.tables = {other: {name: [[1, 2]]}}
            self.assertIsNone(T.compiled_tables(repo, f, 0x80500000))
        repo.tables = {'slus/a': {name: [[1, 2]]}}                  # another row that lists the routine
        self.assertEqual(T.compiled_tables(repo, f, 0x80500000), [[1, 2]])
        repo.tables['slus/b'] = {name: [[1, 2, 3]]}                 # two sources: which one is not known
        self.assertIsNone(T.compiled_tables(repo, f, 0x80500000))

    def test_a_file_of_tables_for_other_sources_is_refused(self):
        with tempfile.TemporaryDirectory(prefix='tu-tables-') as td:
            p = Path(td) / 't'
            p.write_text(json.dumps(dict(id='t/a', source='a.c', func='f', table=0, targets=[1])) + '\n')
            self.assertEqual(T.read_tables(p, {'t/a': 'a.c'}), {'t/a': {'f': [[1]]}})
            with self.assertRaises(SystemExit):
                T.read_tables(p, {'t/a': 'b.c'})


class TableSignTests(unittest.TestCase):
    """Two routines with a switch table each: what the place of the tables says about their file."""
    BASE = 0x80010000
    CDK = '2.7.2-cdk'

    def signs(self, words, tables, cells=None, claimed=()):
        data = struct.pack('<%dI' % len(words), *words)
        tabs = {self.BASE + 4 * at: (f, n, '') for at, f, n in tables}
        n = 1 + max(f for _, f, _ in tables)
        return T.table_signs(data, self.BASE, self.BASE + len(data), tabs, cells or [self.CDK] * n,
                             lambda lo, hi: 'a symbol' if any(lo <= x < hi for x in claimed) else None)

    def test_odd_table_zero_word_table_is_one_file(self):
        signs, silent = self.signs([9] * 5 + [0] + [9] * 4, [(0, 3, 5), (6, 7, 4)])
        self.assertEqual([(s['sign'], s['left'], s['right']) for s in signs], [('join', 3, 7)])
        self.assertEqual(silent, {})

    def test_odd_table_then_table_is_a_border(self):
        signs, _ = self.signs([9] * 9, [(0, 3, 5), (5, 7, 4)])
        self.assertEqual([(s['sign'], s['left'], s['right']) for s in signs], [('new', 3, 7)])

    def test_file_that_starts_off_the_grid_speaks_too(self):
        # the compiler counts from the start of its file, the linker sets that on a multiple of 4
        signs, _ = self.signs([1] + [9] * 5 + [0] + [9] * 4, [(1, 0, 5), (7, 1, 4)])
        self.assertEqual([s['sign'] for s in signs], ['join'])
        signs, _ = self.signs([1] + [9] * 9, [(1, 0, 5), (6, 1, 4)])
        self.assertEqual([s['sign'] for s in signs], ['new'])

    def test_even_table_says_nothing(self):
        for at in (0, 1):
            signs, silent = self.signs([1] * at + [9] * 10, [(at, 0, 6), (at + 6, 1, 4)])
            self.assertEqual((signs, silent), ([], {'even table': 1}))
        signs, silent = self.signs([9] * 6 + [0] + [9] * 4, [(0, 0, 6), (7, 1, 4)])
        self.assertEqual((signs, silent), ([], {'other data between': 1}))

    def test_other_data_between_says_nothing(self):
        between = {'other data between': 1}
        self.assertEqual(self.signs([9] * 5 + [0x2C004081] + [9] * 4, [(0, 0, 5), (6, 1, 4)]), ([], between))
        self.assertEqual(self.signs([9] * 5 + [0] * 3 + [9] * 4, [(0, 0, 5), (8, 1, 4)]), ([], between))

    def test_a_zero_word_with_an_owner_says_nothing(self):
        words, tabs = [9] * 5 + [0] + [9] * 4, [(0, 0, 5), (6, 1, 4)]
        for byte in range(4):
            self.assertEqual(self.signs(words, tabs, claimed=[self.BASE + 20 + byte]),
                             ([], {'the zero word belongs to a symbol': 1}))
        self.assertEqual(len(self.signs(words, tabs, claimed=[self.BASE + 24])[0]), 1)

    def test_compiler_rule(self):
        tabs, words = [(0, 0, 5), (6, 2, 4)], [9] * 5 + [0] + [9] * 4
        for cells, why in ((['2.6.3'] * 3, 'another compiler'), ([self.CDK, None, '2.6.3'], 'another compiler'),
                           ([self.CDK, '2.6.3', self.CDK], 'another compiler between'),
                           ([None, self.CDK, self.CDK], 'compiler not registered')):
            self.assertEqual(self.signs(words, tabs, cells), ([], {why: 1}))
        self.assertEqual(len(self.signs(words, tabs, [self.CDK, None, self.CDK])[0]), 1)

    def test_same_routine_and_wrong_order_say_nothing(self):
        words = [9] * 5 + [0] + [9] * 4
        self.assertEqual(self.signs(words, [(0, 1, 5), (6, 1, 4)]), ([], {'same routine': 1}))
        self.assertEqual(self.signs(words, [(0, 2, 5), (6, 1, 4)]), ([], {'tables not in routine order': 1}))


class SignScanTests(unittest.TestCase):
    """The signs read from code: three routines, two switch tables, two small variables."""
    BASE, GP = 0x80010000, 0x80010100
    TEXT = 0x40

    def analyse(self, pad=True, cell='2.7.2-cdk', gp=GP, first=(2,) * 5, compiled=(2,) * 5,
                own=(), also=(), change=None):
        """first: the words of the first table on the disc, as instructions of routine 0; compiled: the table
        that the compiler writes, or several of them (None: no record); own, also: more instructions of routine 0, 1;
        change(repo): more records."""
        text = self.TEXT
        second = 4 * len(first) + (4 if pad else 0)
        code = [text, text + 0x20, text + 0x40]
        rdata = [self.BASE + code[0] + 4 * k for k in first] + [0] * pad + [self.BASE + code[2] + 8] * 4
        rdata += [0x01010101] * (16 - len(rdata))
        jr = [0x03E00008, 0]

        def routine(table, *more):
            return ([0x3C028001, 0x24420000 + table] + list(more) + [0] * 4)[:6] + jr
        gp0, gp4 = 0x8F830000, 0x8F840004           # lw $3,0($28) / lw $4,4($28)
        built = 0x8C450100                          # lw $5,0x100($2) after lui $2
        words = rdata + routine(0, gp0, *own) + ([0x3C028001, built, gp4] + list(also) + [0] * 3)[:6] + jr
        words += routine(second, gp0, gp4)
        blob = struct.pack('<%dI' % len(words), *words).ljust(0x200, b'\0')
        repo = FakeRepo()
        name = ['func_%08X' % (self.BASE + a) for a in code]
        repo.rows = {'t/%d' % i: dict(cell=cell, func=name[i]) for i in range(3)}
        repo.tables = {'t/2': {name[2]: [[2] * 4]}}
        if compiled:
            more = [list(compiled)] if isinstance(compiled[0], int) else [list(c) for c in compiled]
            repo.tables['t/0'] = {name[0]: more}
        repo.blob = lambda c: blob
        if change:
            change(repo)
        ents = [dict(kind='tu', foff=a, row='t/%d' % i, home='t/%d' % i, size=0x20) for i, a in enumerate(code)]
        u = dict(unit='town/v1', image='town/v1', container='town', extent=(0, 0x200), delta=self.BASE,
                 rdata=(0, text), text=(text, 0xA0), data=(0xA0, 0x200), entries=ents, text_gaps=[],
                 gp=gp, start_edge=True, end_edge=True, pre_data=[], post_data=[])
        return T.analyse(repo, u)

    def said(self, **kw):
        d = self.analyse(**kw)
        return [len(d['table_joins']), len(d['table_borders'])], d['table_silent']

    def test_tables(self):
        d = self.analyse(pad=True)
        self.assertEqual([(j['left'], j['right'], j['words']) for j in d['table_joins']], [(0, 2, 5)])
        self.assertEqual((d['table_borders'], d['edges']), ([], []))
        d = self.analyse(pad=False)
        self.assertEqual((d['table_joins'], d['edges']), ([], []))
        self.assertEqual([(e['left'], e['right']) for e in d['table_borders']], [(0, 2)])
        for pad in (True, False):
            self.assertEqual(self.said(pad=pad, cell='2.6.3'), ([0, 0], {'another compiler': 1}))

    def test_a_registered_zero_word_says_nothing(self):
        def data(repo):
            repo.data = [(0x14, 0x18)]
        self.assertEqual(self.said(change=data), ([0, 0], {'the zero word belongs to a data row': 1}))

        def symbol(repo):
            repo.overlay_symbols = {self.BASE + 0x14}
        self.assertEqual(self.said(change=symbol), ([0, 0], {'the zero word belongs to a symbol': 1}))

        def placed(repo):
            repo.placed_names = {'town': {0x14}}
        self.assertEqual(self.said(change=placed), ([0, 0], {'the zero word belongs to a symbol': 1}))

    def test_a_name_without_a_place_is_shown(self):
        def named(repo):
            repo.unplaced_names = {self.BASE + 0x14: {'some_text'}}
        self.assertEqual([j['names_without_place'] for j in self.analyse(change=named)['table_joins']], [['some_text']])

    def test_records_of_the_repository(self):
        row = dict(id='t/d', container='town', foff=0x14, size=4, row_kind='data')
        names = ['0x80010014\tD_80010014\ta\ttext\ttown:0x14', '0x80010020\tD_80010020\tb\tdata at DUNGEON +0x20',
                 '0x80010030\tD_80010030\tc\ttext']
        with tempfile.TemporaryDirectory(prefix='tu-repo-') as td:
            for name, text in (('ledger/rows.jsonl', json.dumps(row)), ('ledger/layout.jsonl', ''),
                               ('config/names.tsv', '\n'.join(names)),
                               ('config/overlays/abs_syms.txt', 'D_80010040 = 0x80010040; // x'),
                               ('config/overlays/town.switch_tables.jsonl', json.dumps(dict(foff='0x80', size=8)))):
                (Path(td) / name).parent.mkdir(parents=True, exist_ok=True)
                (Path(td) / name).write_text(text + '\n' if text else '')
            repo = T.Repo(td)
            self.assertEqual([repo.registered_data('town', a, a + 4) for a in (0x10, 0x14, 0x17, 0x18, 0x84, 0x88)],
                             [False, True, True, False, True, False])
            self.assertFalse(repo.registered_data('dungeon', 0x14, 0x18))
        self.assertEqual((dict(repo.placed_names), repo.unplaced_names, repo.overlay_symbols),
                         ({'town': {0x14}, 'dungeon': {0x20}}, {0x80010030: {'c'}}, {0x80010040}))

    def test_a_reference_into_the_zero_word_says_nothing(self):
        for at in (0x14, 0x15):
            also = [0x3C068001, 0x90C70000 + at]    # lui $6 / lbu $7,at($6)
            self.assertEqual(self.said(also=also), ([0, 0], {'the zero word belongs to a reference': 1}))

    def test_a_table_read_too_short_is_no_border(self):
        # six words, and the code also names the second: the scan sees one word and then five
        six = (2, 3, 4, 5, 6, 7)
        got, silent = self.said(pad=False, first=six, compiled=six, own=[0x3C068001, 0x8CC70004])
        self.assertEqual(got, [0, 0])
        self.assertEqual(silent, {'differs from the compiled table': 2})

    def test_a_second_table_does_not_vouch_for_a_part_of_the_first(self):
        # as above, and the routine has another table, of five words in the same order as the last five
        six = (2, 3, 4, 5, 6, 7)
        got, silent = self.said(pad=False, first=six, compiled=(six, (1, 2, 3, 4, 5)), own=[0x3C068001, 0x8CC70004])
        self.assertEqual((got, silent), ([0, 0], {'a compiled table of the routine has no place': 2}))

    def test_an_ambiguous_place_says_nothing(self):
        # three words of one table; the compiled table of two words fits on the first two and on the last two
        words = {0: 0x108, 4: 0x10C, 8: 0x110}
        ways = T.table_places([[0, 1]], [0, 4], lambda a, n: [words.get(a + 4 * k, 0) for k in range(n)], 0x100, 0x140)
        self.assertEqual(ways, [((0, 2),), ((4, 2),)])
        got, silent = self.said(first=(2, 3, 4), compiled=(2, 3), own=[0x3C068001, 0x8CC70004])
        self.assertEqual((got, silent), ([0, 0], {'differs from the compiled table': 1,
                                                  'the compiled tables fit in several ways': 1}))

    def test_two_tables_of_one_routine_take_their_places_in_order(self):
        words = {0: 0x108, 4: 0x10C, 8: 0x108, 12: 0x10C}
        ways = T.table_places([[0, 1], [0, 1]], [8, 0], lambda a, n: [words.get(a + 4 * k, 0) for k in range(n)],
                              0x100, 0x140)
        self.assertEqual(ways, [((0, 2), (8, 2))])

    def test_a_rejected_table_proves_nothing(self):
        # routines 0 and 1 share a text behind the tables; with the table of routine 0 their pool holds that of 2
        def text(repo):
            data = bytearray(repo.blob('town'))
            data[0x30:0x40] = b'some text\0\0\0\0\0\0\0'
            repo.blob = lambda c: bytes(data)
        ref = [0x3C068001, 0x24C60030]              # lui $6 / addiu $6,0x30
        for compiled, proven in (((2,) * 5, [(0, 2)]), (None, [(0, 1)]), ((2,) * 4, [(0, 1)])):
            d = self.analyse(own=ref, also=ref, compiled=compiled, change=text)
            self.assertEqual([(g['first'], g['last']) for g in d['groups']], proven)

    def test_a_table_read_too_long_is_no_join(self):
        # the compiler writes four words; the fifth on the disc is another pointer into the routine
        self.assertEqual(self.said(first=(2, 3, 4, 5, 6), compiled=(2, 3, 4, 5)),
                         ([0, 0], {'differs from the compiled table': 1}))

    def test_no_compiled_table_says_nothing(self):
        d = self.analyse(compiled=None)
        self.assertEqual((d['table_joins'], d['table_silent']), ([], {'no compiled table to compare': 1}))
        self.assertEqual(d['tables_not_judged'], {'80010000': 'no compiled table to compare'})

    def test_a_table_of_two_routines_is_counted(self):
        d = self.analyse(also=[0x3C068001, 0x8CC70000])
        self.assertEqual((d['table_joins'], d['table_silent']), ([], {'table used by two routines': 1}))
        self.assertEqual((d['tables_not_judged'], d['summary']['tables_not_judged']),
                         ({'80010000': 'table used by two routines'}, 1))

    def test_small_data(self):
        # routine 1 builds the address of the first variable: that neither joins nor parts
        got = [(g['at'], g['users']) for g in self.analyse()['gp_joins']]
        self.assertEqual(got, [('80010100', [0, 2]), ('80010104', [1, 2])])

    def test_unknown_register_value_is_counted(self):
        d = self.analyse(gp=None)
        self.assertEqual((d['gp_joins'], d['gp_not_judged']['routines']), ([], [0, 1, 2]))
        self.assertEqual(d['summary']['gp_routines_not_judged'], 3)
        self.assertEqual(self.analyse()['gp_not_judged'], {})

    def test_table_border_against_small_data_is_undecided(self):
        m = I.Model(None, '.', units={'town/v1': self.analyse(pad=False)}, repo=FakeRepo())
        ev = m.gap_evidence()
        dec = m.decide(ev)
        # the border is somewhere in 0..2; routines 1 and 2 share another variable, which it does not contradict
        for level in I.LEVELS[1:]:
            self.assertEqual([g[:2] for g in m.groups(ev, dec, level)['town/v1']], [(0, 0), (1, 2)])
        self.assertEqual({k[1]: v for k, v in m.withdrawn.items()},
                         {'GP:town/v1@80010100': (0, 2, ['JT:town/v1@80010014'])})


class SignGroupTests(unittest.TestCase):
    J = dict(left=1, right=3, at='80010018', words=5)

    def model(self, joins=(), borders=(), gp=(), n=5, **kw):
        fs = [fn(i, 0x100 + 0x40 * i, 0x40, 'u/%d' % i) for i in range(n)]
        u = dict(unit('town/v1', fs, **kw), table_joins=list(joins), table_borders=list(borders), gp_joins=list(gp))
        m = InferTests.model(self, {'town/v1': u})
        ev = m.gap_evidence()
        dec = m.decide(ev)
        return m, ev, dec

    def groups(self, *a, level='signed', **kw):
        m, ev, dec = self.model(*a, **kw)
        return [(lo, hi, lvl) for lo, hi, lvl, _ in m.groups(ev, dec, level)['town/v1'] if hi > lo]

    def test_table_join_takes_everything_between_and_proves_nothing(self):
        self.assertEqual(self.groups(joins=[self.J]), [(1, 3, 'signed')])
        self.assertEqual(self.groups(joins=[self.J], level='proven'), [])

    def test_small_data_join_is_a_sign(self):
        g = dict(left=1, right=2, at='100', users=[1, 2])
        self.assertEqual(self.groups(gp=[g], level='proven'), [])
        self.assertEqual(self.groups(gp=[g]), [(1, 2, 'signed')])

    def test_literals_and_signs_together_are_signed(self):
        g = [dict(gid=0, first=0, last=1, literals=[])]
        self.assertEqual(self.groups(joins=[self.J], groups=g), [(0, 3, 'signed')])
        self.assertEqual(self.groups(joins=[self.J], groups=g, level='proven'), [(0, 1, 'proven')])

    def test_a_cut_never_loses_to_a_sign(self):
        g = dict(left=1, right=2, at='100', users=[1, 2])
        near = dict(left=1, right=2, at='80010014', words=5)
        wide = dict(left=1, right=3, at='80010014', words=5)
        literal = dict(kind='B2', left=2, right=3, at='0x0')
        for kw in (dict(gp=[g], borders=[near]), dict(joins=[self.J], borders=[near]),
                   dict(joins=[self.J], borders=[wide]),
                   dict(joins=[self.J], edges=[literal]), dict(joins=[self.J], edges=[dict(literal, left=1)])):
            m, ev, dec = self.model(**kw)
            self.assertEqual(len(m.withdrawn), 1, kw)
            for level in I.LEVELS:
                self.assertFalse([x for x in m.groups(ev, dec, level)['town/v1'] if x[1] > x[0]], kw)

    def ordered(self, images, signed=None):
        """Images as {name: homes in their order}; signed: the image with a table join over its first three."""
        us = {}
        for k, (name, homes) in enumerate(images.items()):
            fs = [fn(i, 0x1000 * k + 0x40 * i, 0x40, 'u/' + h) for i, h in enumerate(homes)]
            j = [dict(left=0, right=2, at='80010018', words=5)] if name == signed else []
            us[name] = dict(unit(name, fs), table_joins=j)
        m = InferTests.model(self, us)
        ev = m.gap_evidence()
        return m, ev, m.decide(ev)

    def test_the_order_of_the_engine_is_a_weak_cut_in_a_bank(self):
        images = {'dungeon/bank_1': '012', 'dungeon/engine': '021'}
        m, ev, dec = self.ordered(images, signed='dungeon/bank_1')
        self.assertEqual((m.withdrawn, dec['dungeon/bank_1', 'u/0', 'u/1'][:2]), ({}, ('join', 'signed')))
        self.assertEqual([g[:3] for g in m.groups(ev, dec, 'signed')['dungeon/bank_1']], [(0, 2, 'signed')])
        # without the sign the pair is open: the order neither cuts nor joins
        m, ev, dec = self.ordered(images)
        got = dec['dungeon/bank_1', 'u/0', 'u/1']
        self.assertEqual((got[0], [x.split(':')[0] for x in got[2]]), ('none', ['CXB']))

    def test_the_order_of_a_bank_is_still_a_cut_in_the_engine(self):
        images = {'dungeon/bank_1': '021', 'dungeon/engine': '012'}
        m, ev, dec = self.ordered(images)
        self.assertEqual(dec['dungeon/engine', 'u/0', 'u/1'][:2], ('cut', 'inferred-strong'))
        m, ev, dec = self.ordered(images, signed='dungeon/engine')
        self.assertEqual(list(m.withdrawn), [('dungeon/engine', 'JT:dungeon/engine@80010018')])

    def test_a_block_between_two_orders_is_no_strong_join_in_a_bank(self):
        # 1, 2 stand together in both images, and what stands beside them differs
        m, ev, dec = self.ordered({'dungeon/bank_1': '0123', 'dungeon/engine': '3120'})
        self.assertEqual(dec['dungeon/engine', 'u/1', 'u/2'][:2], ('join', 'inferred-strong'))
        self.assertEqual(dec['dungeon/bank_1', 'u/1', 'u/2'][0], 'none')

    def test_literal_join_against_a_border_is_undecided(self):
        g = [dict(gid=0, first=1, last=2, literals=[])]
        m, ev, dec = self.model(groups=g, borders=[dict(left=1, right=2, at='80010014', words=5)])
        self.assertEqual(dec['town/v1', 'u/1', 'u/2'][0], 'conflict')
        self.assertFalse([x for x in m.groups(ev, dec, 'inferred-weak')['town/v1'] if x[1] > x[0]])

    def test_joins_that_cross_an_interval_together_are_dropped_in_it(self):
        gs = [dict(left=0, right=2, at='100', users=[0, 2]), dict(left=2, right=4, at='104', users=[2, 4])]
        m, ev, dec = self.model(gp=gs, borders=[dict(left=1, right=3, at='80010014', words=5)])
        self.assertEqual([x[:4] for x in m.crossed(dec)], [('town/v1', 1, 3, 'JT:town/v1@80010014')])
        self.assertEqual([x[:2] for x in m.groups(ev, dec, 'signed')['town/v1'] if x[1] > x[0]], [(0, 1), (3, 4)])

    def test_a_row_with_many_routines_does_not_spread_a_join(self):
        # routines 0, 1 and 4, 5 are registered under one row; only 0 and 1 share a variable
        fs = [fn(i, 0x100 + 0x40 * i, 0x40, h) for i, h in enumerate(['x/code'] * 2 + ['x/a', 'x/b'] + ['x/code'] * 2)]
        g = dict(left=0, right=1, at='100', users=[0, 1])
        m = InferTests.model(self, {'slus/slus_bin': dict(unit('slus/slus_bin', fs), gp_joins=[g])})
        ev = m.gap_evidence()
        gs = m.groups(ev, m.decide(ev), 'inferred-weak')['slus/slus_bin']
        self.assertEqual([x[:3] for x in gs if x[1] > x[0]], [(0, 1, 'signed')])

    def test_parts_of_a_row_have_the_same_name_in_every_image(self):
        a = [fn(0, 0x100, 0x40, 'x/a'), dict(fn(1, 0x140, 0x40, 'x/a'), origin='inside:x/a')]
        b = [fn(0, 0x700, 0x40, 'x/a'), dict(fn(1, 0x740, 0x40, 'x/a'), origin='inside:x/a')]
        self.assertEqual(I.tokens('v1', a), (['x/a', 'x/a+40'], {}))
        self.assertEqual(I.tokens('v1', a), I.tokens('v2', b))

    def test_a_row_keeps_its_own_start_behind_another_routine(self):
        fs = [fn(i, 0x100 + 0x40 * i, 0x40, 'H') for i in range(6)]
        fs = [fs[0]] + [dict(f, origin='inside:H') for f in fs[1:]]
        fs[3].update(home=None, row=None, origin='symbol')
        self.assertEqual(I.tokens('s', fs)[0], ['H', 'H+40', 'H+80', 's@1C0', 'H+100', 'H+140'])
        g = dict(left=1, right=2, at='100', users=[1, 2])
        m = InferTests.model(self, {'slus/slus_bin': dict(unit('slus/slus_bin', fs), gp_joins=[g])})
        ev = m.gap_evidence()
        gs = m.groups(ev, m.decide(ev), 'signed')['slus/slus_bin']
        self.assertEqual([x[:2] for x in gs if x[1] > x[0]], [(1, 2)])

    def test_a_lost_join_of_a_copy_is_counted(self):
        g = [dict(gid=0, first=0, last=1, literals=[])]
        us = {'town/v1': unit('town/v1', self.places('ab', 0x100), groups=g),
              'town/v2': unit('town/v2', self.places('abca', 0x500))}
        m = InferTests.model(self, us)
        ev = m.gap_evidence()
        self.assertEqual(m.lost_joins(ev), 1)
        self.assertEqual(m.decide(ev)['town/v2', 'u/a@town/v2@500', 'u/b'][0], 'none')

    @staticmethod
    def places(homes, first):
        return [dict(fn(i, first + 0x40 * i, 0x40, 'u/' + h), row='u/%s_%X' % (h, first)) for i, h in enumerate(homes)]

    def two_images(self, names, same_module, **sign):
        us = {names[0]: dict(unit(names[0], self.places('ab', 0x100), groups=sign.get('groups', ())),
                             **{k: v for k, v in sign.items() if k != 'groups'}),
              names[1]: unit(names[1], self.places('ab', 0x500))}
        repo = FakeRepo()
        for home in 'ab':
            repo.modules_placed.update({'u/%s_100' % home: 'M', 'u/%s_500' % home: 'M' if same_module else 'N'})
        m = I.Model(None, '.', units=us, repo=repo)
        ev = m.gap_evidence()
        dec = m.decide(ev)
        return [dec[n, 'u/a', 'u/b'][0] for n in names]

    def test_a_sign_travels_only_between_places_of_one_module(self):
        for names in (('town/v1', 'town/v2'), ('dungeon/bank_1', 'dungeon/bank_10')):
            for sign, says in ((dict(table_joins=[dict(left=0, right=1, at='80010018', words=5)]), 'join'),
                               (dict(gp_joins=[dict(left=0, right=1, at='100', users=[0, 1])]), 'join'),
                               (dict(groups=[dict(gid=0, first=0, last=1, literals=[])]), 'join'),
                               (dict(table_borders=[dict(left=0, right=1, at='80010014', words=5)]), 'cut')):
                self.assertEqual(self.two_images(names, True, **sign), [says, says])
                self.assertEqual(self.two_images(names, False, **sign), [says, 'none'])

    def test_a_border_of_one_bank_leaves_the_inferred_join_of_another(self):
        def two(first):
            fs = self.places('ab', first)
            fs[1]['calls'] = ['%08X' % fs[0]['vma']]
            return fs
        us = {'dungeon/bank_1': dict(unit('dungeon/bank_1', two(0x100)),
                                     table_borders=[dict(left=0, right=1, at='80010014', words=5)]),
              'dungeon/bank_2': unit('dungeon/bank_2', two(0x500))}
        dec = (lambda m: m.decide(m.gap_evidence()))(InferTests.model(self, us))
        self.assertEqual(dec['dungeon/bank_1', 'u/a', 'u/b'][:2], ('cut', 'signed'))
        self.assertEqual(dec['dungeon/bank_2', 'u/a', 'u/b'][0], 'join')

    def test_table_border_between_neighbours_and_as_an_interval(self):
        fs = [fn(i, 0x100 + 0x40 * i, 0x40, 'u/%d' % i, calls=[0x80000100 + 0x40 * (i - 1)] if i else ())
              for i in range(5)]

        def groups(**border):
            u = dict(unit('town/v1', fs), table_borders=[dict(at='80010014', **border)])
            m = InferTests.model(self, {'town/v1': u})
            ev = m.gap_evidence()
            return [g[:2] for g in m.groups(ev, m.decide(ev), 'inferred-weak')['town/v1'] if g[1] > g[0]]
        self.assertEqual(groups(left=2, right=3), [(0, 2), (3, 4)])
        # routines without a table stand between: the border is somewhere in 1..3
        self.assertEqual(groups(left=1, right=3), [(0, 1), (3, 4)])


    def test_a_sign_withdrawn_at_its_origin_goes_nowhere(self):
        for signs in ([(0, 2)], [(0, 1), (1, 2)]):
            joins = [dict(left=a, right=b, at='8001001%d' % a, words=5) for a, b in signs]
            us = {'town/v1': dict(unit('town/v1', self.places('abc', 0x100),
                                       edges=[dict(kind='B1', left=0, right=2, at='0x0')]), table_joins=joins),
                  'town/v2': unit('town/v2', self.places('abc', 0x500))}
            repo = FakeRepo()
            repo.modules_placed = {f['row']: 'M' for u in us.values() for f in u['functions']}
            m = I.Model(None, '.', units=us, repo=repo)
            ev = m.gap_evidence()
            dec = m.decide(ev)
            for name in us:
                self.assertFalse([g for g in m.groups(ev, dec, 'inferred-weak')[name] if g[1] > g[0]], (signs, name))
        # without the interval edge both places have the group
        us['town/v1']['edges'] = []
        m = I.Model(None, '.', units=us, repo=repo)
        ev = m.gap_evidence()
        got = m.groups(ev, m.decide(ev), 'signed')
        self.assertEqual([[g[:2] for g in got[n]] for n in us], [[(0, 2)], [(0, 2)]])

    def test_a_third_image_brings_no_strong_cut_into_a_bank(self):
        images = {'dungeon/bank_1': '012', 'dungeon/engine': '021', 'dungeon/view': '012'}
        m, ev, dec = self.ordered(images, signed='dungeon/bank_1')
        self.assertTrue(ev['u/0', 'u/1']['cut'])                    # the view and the engine differ
        self.assertEqual(dec['dungeon/view', 'u/0', 'u/1'][0], 'cut')
        self.assertEqual([g[:3] for g in m.groups(ev, dec, 'signed')['dungeon/bank_1']], [(0, 2, 'signed')])


class ScoreTests(unittest.TestCase):
    """Leave-strings-out scores the groups as they are made, per image."""
    def score(self, one, two, module=False):
        us = {'dungeon/bank_1': one, 'dungeon/bank_2': two}
        return I.literal_loo(I.Model(None, '.', units=us, repo=FakeRepo(), hide_strings=True))

    def test_a_join_of_another_bank_is_no_success(self):
        fs = SignGroupTests.places
        one = dict(unit('dungeon/bank_1', fs('ab', 0x100)), table_joins=[dict(left=0, right=1, at='80010018', words=5)])
        two = unit('dungeon/bank_2', fs('ab', 0x500), groups=[dict(gid=0, first=0, last=1, literals=[])])
        got = self.score(one, two)['levels']['signed']
        self.assertEqual([got[k] for k in ('true_join_gaps', 'joined', 'recall', 'j1_spans_reproduced_whole')],
                         [1, 0, 0.0, 0])

    def test_borders_are_scored(self):
        fs = SignGroupTests.places
        exact, wide = (dict(left=0, right=k, at='8001001%d' % k, words=5) for k in (1, 2))
        lit = [dict(gid=0, first=0, last=2, literals=[])]
        edge = [dict(kind='B2', left=0, right=1, at='0x0')]
        got = self.score(dict(unit('dungeon/bank_1', fs('abc', 0x100), groups=lit), table_borders=[exact, wide]),
                         dict(unit('dungeon/bank_2', fs('abc', 0x500), edges=edge), table_borders=[exact, wide]))
        got = got['per_signal_on_truth']
        self.assertEqual(got['JT cut'], dict(on_true_join=1, on_true_cut=1))
        self.assertEqual(got['JT cut, interval'], dict(on_true_join=1, on_true_cut=1, all=2))


class ExportTests(unittest.TestCase):
    def test_one_line_per_level_and_every_image_once(self):
        def two(first):
            fs = SignGroupTests.places('ab', first)
            fs[1]['calls'] = ['%08X' % fs[0]['vma']]
            return fs
        us = {'dungeon/bank_1': dict(unit('dungeon/bank_1', two(0x100)),
                                     table_joins=[dict(left=0, right=1, at='80010018', words=5)]),
              'dungeon/bank_2': unit('dungeon/bank_2', two(0x500)),
              'dungeon/bank_3': unit('dungeon/bank_3', two(0x900))}
        m = InferTests.model(self, us)
        ev = m.gap_evidence()
        dec = m.decide(ev)
        uniq = I.unique_groups(m, {x: m.groups(ev, dec, x) for x in I.LEVELS})
        got = [(sorted(g['units']), g['level']) for g in uniq.values()]
        self.assertEqual(sorted(got), [(['dungeon/bank_1'], 'signed'),
                                       (['dungeon/bank_2', 'dungeon/bank_3'], 'inferred-strong')])


    def test_the_proven_part_of_a_larger_group_has_its_line(self):
        us = {'town/v1': dict(unit('town/v1', SignGroupTests.places('abc', 0x100),
                                   groups=[dict(gid=0, first=0, last=1, literals=[])]),
                              table_joins=[dict(left=0, right=2, at='80010018', words=5)])}
        m = InferTests.model(self, us)
        ev = m.gap_evidence()
        dec = m.decide(ev)
        uniq = I.unique_groups(m, {x: m.groups(ev, dec, x) for x in I.LEVELS})
        self.assertEqual(sorted((g['lo'], g['hi'], g['level']) for g in uniq.values()),
                         [(0, 1, 'proven'), (0, 2, 'signed')])


class UnreadImageTests(unittest.TestCase):
    ENTRY = dict(foff='0x0', size=8, row='t/a', home='t/a')

    def units(self, maps, images, blob=None):
        repo = FakeRepo()
        repo.rows_by_container = {'ovmovie': [dict(foff=0, size=8), dict(foff=4, size=4)], 'dungeon': []}
        if blob:
            repo.blob = blob
        with patch.object(T, 'slus_unit', lambda repo, d: dict(unit='slus/slus_bin')):
            out, skipped = T.units(repo, maps, images)
        return [u['unit'] for u in out], [(s['unit'], s['reason']) for s in skipped]

    def test_image_without_a_map_is_named(self):
        self.assertEqual(self.units({}, ['dungeon/bank_1', 'slus/slus_bin']),
                         ([], [('dungeon/bank_1', T.NO_MAP), ('slus/slus_bin', T.NO_MAP)]))

    def test_map_without_code_is_named(self):
        d = dict(image='x', container='main', foff='0x0', size=64, vma='0x80010000',
                 entries=[dict(foff='0x0', size=64, kind='asset')])
        out, skipped = self.units({c: d for c in T.MAIN_CHILDREN}, ['main/main_bin'])
        self.assertEqual(out, [])
        self.assertEqual(skipped[1:], [(c, 'no code entries') for c in T.MAIN_CHILDREN])

    def test_view_without_one_address_is_named(self):
        d = dict(image='ovmovie/ovmovie_bin', container='ovmovie', foff='0x0', size=64, entries=[self.ENTRY])
        self.assertEqual(self.units({'ovmovie/ovmovie_bin': d}, ['ovmovie/ovmovie_bin']),
                         ([], [('ovmovie/ovmovie_bin', 'no single address: the rows give 0')]))

    def test_container_that_cannot_be_read_is_named(self):
        def blob(container):
            raise PermissionError(13, 'Permission denied')
        d = dict(image='dungeon/bank_1', container='dungeon', foff='0x0', size=64, vma='0x80010000',
                 entries=[self.ENTRY])
        self.assertEqual(self.units({'dungeon/bank_1': d}, ['dungeon/bank_1'], blob),
                         ([], [('dungeon/bank_1', 'container not readable: Permission denied')]))

    def test_folder_that_cannot_be_listed_stops_the_run(self):
        def refuse(folder):
            raise PermissionError(13, 'Permission denied')
        with patch.object(os, 'listdir', refuse):
            with self.assertRaises(PermissionError):
                T.decoded_images('.')

    def test_no_units_stop_the_run(self):
        with tempfile.TemporaryDirectory(prefix='tu-units-') as td:
            for summary in (None, '[]'):
                if summary:
                    (Path(td) / 'summary.json').write_text(summary)
                with self.assertRaises(SystemExit):
                    T.load_units(td)

    def test_an_earlier_sweep_leaves_nothing(self):
        class Repo(FakeRepo):
            read = ['town/v1', 'town/v2']

            def maps(self):
                return {}

            def one_link_images(self):
                return ['town/v1', 'town/v2']
        repo = Repo()

        def units(repo, maps, images):
            return ([dict(unit=i, image=i) for i in images if i in repo.read],
                    [dict(image=i, unit=i, reason='x') for i in images if i not in repo.read])

        def analyse(repo, u):
            return dict(unit(u['unit'], []), summary=defaultdict(int, unit=u['unit']), table_silent={})

        def sweep(td, *more):
            with patch.object(T, 'Repo', lambda root: repo), patch.object(T, 'units', units), \
                    patch.object(T, 'analyse', analyse), patch.object(E, 'ProcessPoolExecutor', ThreadPoolExecutor), \
                    patch.object(T, 'decoded_images', lambda root: []), patch('builtins.print'):
                return E.main(['--out', td, *more])

        def held(td):
            return sorted(I.Model(td, '.', repo=repo).units)
        with tempfile.TemporaryDirectory(prefix='tu-sweep-') as td:
            self.assertEqual((sweep(td), held(td)), (0, ['town/v1', 'town/v2']))
            repo.read = ['town/v1']
            self.assertEqual((sweep(td), held(td)), (0, ['town/v1']))
            self.assertEqual(os.listdir(Path(td) / 'units'), ['town__v1.json'])
            repo.read = []
            self.assertEqual((sweep(td), os.listdir(Path(td) / 'units')), (1, []))
            with self.assertRaises(SystemExit):
                held(td)
            # a worker that dies leaves files without a list; they are not read, and the next sweep takes them away
            repo.read = ['town/v1', 'town/v2']

            def dies(repo, u):
                if u['unit'] == 'town/v2':
                    raise MemoryError
                return whole(repo, u)
            whole, analyse = analyse, dies
            with self.assertRaises(MemoryError):
                sweep(td)
            analyse = whole
            self.assertEqual(os.listdir(Path(td) / 'units'), ['town__v1.json'])
            with self.assertRaises(SystemExit):
                T.load_unit(td, 'town/v1')
            repo.read = ['town/v2']
            self.assertEqual((sweep(td), held(td)), (0, ['town/v2']))
            self.assertEqual(os.listdir(Path(td) / 'units'), ['town__v2.json'])
            with self.assertRaises(SystemExit):
                T.load_unit(td, 'town/v1')
            repo.read = ['town/v1']
            self.assertEqual(sweep(td), 0)
            with self.assertRaises(SystemExit):                     # a sweep that stops before it starts
                sweep(td, '--image', 'town/none')
            with self.assertRaises(SystemExit):
                held(td)

    def test_a_request_with_nothing_readable_is_written_down_and_fails(self):
        class Repo(FakeRepo):
            def maps(self):
                return {}

            def one_link_images(self):
                return ['dungeon/bank_1']
        with tempfile.TemporaryDirectory(prefix='tu-empty-') as td:
            with patch.object(T, 'Repo', lambda root: Repo()), patch('builtins.print'):
                status = E.main(['--out', td, '--image', 'dungeon/bank_1', '--workers', '1'])
            self.assertEqual(status, 1)
            self.assertEqual([s['reason'] for s in json.loads((Path(td) / 'skipped.json').read_text())], [T.NO_MAP])


if __name__ == '__main__':
    unittest.main()
