"""Proof boundaries for the experimental make projection (no retail required)."""
import contextlib
import hashlib
import io
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from unittest.mock import patch

from tools.build import mkbuild as B

# Keep scoped configure's guards in the existing lander's required unit suite.
from tools.tests.test_recipe_cache import ScopedConfigureTests, ScopedBootstrapTests, InputSnapshotTests
from tools.tests.test_compile_inputs import (NameInputsTests, CcprocTraceTests,
    CompileToolClosureTests, NameMakeTests, GeneratedContentTests, SlusManifestInputsTests, GateToolExportTests)


class NinjaProjectionTests(unittest.TestCase):
    def test_pinned_recipe_commands_are_ninjas_commands(self):
        if not shutil.which('ninja'):
            self.skipTest('ninja unavailable')
        root = Path(__file__).resolve().parents[2]
        source = root/'ledger/splits/slus.build.ninja'
        edges = B.ninja_edges(source.read_text())
        actual = json.loads(subprocess.check_output(
            ['ninja', '-f', str(source), '-t', 'compdb'], cwd=root))
        expected = [e['command'] for e in edges if e['rule'] != 'phony']
        self.assertEqual(expected, [a['command'] for a in actual])
        self.assertEqual(sorted(e['explicit'] for e in edges if e['rule'] == 'cc'), [[s] for s in self.planned_sources(root)])

    @staticmethod
    def planned_sources(root):
        """What the executable compiles, read from the plans and not from the recipe: every split row once, a module's
        source in place of its members, a partition parent from its rendered text, and nothing for a retired parent."""
        rows = [json.loads(line)['src'] for line in (root/'ledger/splits/slus.jsonl').read_text().splitlines()]
        modules = json.loads((root/'config/slus_modules.json').read_text())['modules']
        plan = json.loads((root/'config/slus_partitions.json').read_text())['parents']
        parents, retired = {p['source'] for p in plan}, {p['source'] for p in plan if 'retired' in p}
        members = {m['source'] for module in modules for m in module['members']}
        sources = [s for s in rows if s not in members | retired] + [module['source'] for module in modules]
        return sorted('build/partition_sources/' + Path(s).name if s in parents else s for s in sources)

    def test_implicit_dependencies_are_not_command_inputs(self):
        edges = B.ninja_edges('''suffix = .o
rule cc
  command = cc $in -o $out $flags
build a.o b.o: cc a.c | include.h || stamp
  flags = -G0
''')
        self.assertEqual(edges[0]['command'], 'cc a.c -o a.o b.o -G0')
        self.assertEqual(edges[0]['deps'], ['a.c', 'include.h', 'stamp'])

    def test_slus_fragments_become_one_script_without_changing_inputs(self):
        argv, fragments = B.one_script_command('ld -EL -T build/ordered.ld -T config/uf.txt -T config/us.txt -o image.elf a.o b.o')
        self.assertEqual(argv.count('-T'),1)
        self.assertEqual(argv[-4:],['-o','image.elf','a.o','b.o'])
        self.assertEqual(fragments,['build_slus/build/ordered.ld','build_slus/config/uf.txt','build_slus/config/us.txt'])

    def test_unknown_ninja_syntax_fails_closed(self):
        with self.assertRaises(ValueError):
            B.ninja_edges('include other.ninja\n')

    def test_grouped_outputs_and_shell_dollars_survive(self):
        text = B.rule(['a', 'b'], ['c'], 'echo "$value"')
        self.assertIn('a b &:', text)
        self.assertIn('"$$value"', text)
        with self.assertRaises(ValueError):
            B.rule(['a b'], [], 'true')


class ExecutableSplitTests(unittest.TestCase):
    def test_another_split_is_made_again_whatever_its_file_time_says(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            yaml = root/'config/slus_006.14.yaml'
            yaml.parent.mkdir()
            names = root/'config/slus_006.14.symbols.txt'
            names.write_text('go = 0x80010000;\n')
            calls = []
            def run(argv, cwd=None):
                calls.append(argv[0])
                if argv[0] == '.venv/bin/splat':
                    script = root/'build_slus/build/slus_006.14.ld'
                    script.parent.mkdir(parents=True, exist_ok=True)
                    script.write_text('made from ' + yaml.read_text())
                    for kind in ('asm', 'assets'):
                        (root/'build_slus'/kind).mkdir(exist_ok=True)
                        (root/'build_slus'/kind/yaml.read_text()).write_text('')
            def splits():
                calls.clear()
                B._bootstrap()
                return calls.count('.venv/bin/splat')
            with patch.object(B, 'ROOT', root), patch.object(B, 'STATE', root/'build/.state'), patch.object(B, 'run', run):
                yaml.write_text('one')
                self.assertEqual(splits(), 1)
                self.assertEqual(splits(), 0)
                yaml.write_text('two')
                os.utime(yaml, (1, 1))
                self.assertEqual(splits(), 1)
                self.assertEqual((root/'build_slus/build/slus_006.14.ld').read_text(), 'made from two')
                for kind in ('asm', 'assets'):
                    self.assertEqual([p.name for p in (root/'build_slus'/kind).iterdir()], ['two'])
                os.utime(yaml)
                self.assertEqual(splits(), 0)
                names.write_text('go = 0x80010000;\nrun = 0x80010020;\n')
                os.utime(names, (1, 1))
                self.assertEqual(splits(), 1)
                os.utime(names)
                self.assertEqual(splits(), 0)


class CoverageTests(unittest.TestCase):
    def test_imports_exactly_fill_unowned_intervals(self):
        chunks = B.cover_image(100, 20, [dict(foff=104, size=8, origin='original_object')])
        self.assertEqual([(c['foff'],c['size'],c['origin']) for c in chunks],
                         [(100,4,'retail_import'),(104,8,'original_object'),(112,8,'retail_import')])
        self.assertEqual(sum(c['size'] for c in chunks), 20)

    def test_overlaps_and_out_of_extent_cannot_be_hidden_by_imports(self):
        for allocations in ([dict(foff=99,size=1)], [dict(foff=119,size=2)],
                            [dict(foff=100,size=8),dict(foff=107,size=8)],
                            [dict(foff=100,size=0)]):
            with self.subTest(allocations=allocations), self.assertRaises(ValueError):
                B.cover_image(100,20,allocations)


class ConstantClaimTests(unittest.TestCase):
    """A data row and the constants that a routine brings along may not hold the same bytes."""
    ROWS = [(0x1000, 0x40, 'dungeon/D_A'), (0x1040, 0x100, 'dungeon/func_B')]

    def refused(self, rows, claims, *names):
        with self.assertRaisesRegex(ValueError, 'bytes claimed twice in dungeon') as e:
            B.check_constant_claims('dungeon', rows, claims)
        for name in names:
            self.assertIn(name, str(e.exception))

    def test_neighbours_are_no_double_claim(self):
        B.check_constant_claims('dungeon', self.ROWS, [(0xFE0, 0x20, 'table'), (0x1140, 4, 'constants')])
        B.check_constant_claims('dungeon', self.ROWS, [])

    def test_the_same_bytes_and_a_part_of_them(self):
        for claim in ((0x1000, 0x40), (0xFF0, 0x11), (0x103C, 4), (0x1010, 4), (0xF00, 0x400)):
            self.refused(self.ROWS, [(*claim, 'constants')], '0x%X' % max(claim[0], 0x1000), 'constants', 'dungeon/D_A')

    def test_a_short_row_after_the_start_of_a_long_claim(self):
        self.refused([(0x1000, 4, 'a'), (0x1010, 4, 'b')], [(0x1000, 0x20, 'constants')], 'constants and b')

    def test_two_claims(self):
        self.refused([], [(0x1000, 0x20, 'constants'), (0x101C, 0x20, 'table')], 'constants and table')

    def test_two_rows_are_not_judged_here(self):
        B.check_constant_claims('dungeon', [(0x1000, 0x40, 'a'), (0x1000, 0x20, 'b')], [])

    def test_the_claims_of_a_tree(self):
        text, data = dict(section='.text.*', foff=0x2000, size=0x80), dict(section='.rodata', foff=0x1000, size=0x20)
        modules = [dict(key='m', container='dungeon', allocations=[data, text]), dict(key='n', container='town', allocations=[data]), dict(key='o', container='dungeon')]
        table = {0x3000: dict(foff=0x3000, size=0x14, owner='dungeon/func_C')}
        with patch.object(B, 'owner_switch_tables', return_value=table):
            self.assertEqual(B.constant_claims('dungeon', modules, [dict(modules[0], key='p')]),
                             [(0x1000, 0x20, 'the constants of module m'), (0x1000, 0x20, 'the constants of module p'), (0x3000, 0x14, 'the switch table of dungeon/func_C')])


class IntervalSelectionTests(unittest.TestCase):
    def test_interval_selection_reuses_production_answer_and_detects_mutation(self):
        import types
        with tempfile.TemporaryDirectory() as td:
            path = Path(td)/'regions.jsonl'
            path.write_text('{"foff_start":10,"foff_end":20}\n')
            records = lambda p: tuple(json.loads(line) for line in Path(p).read_text().splitlines())
            announced = []
            cache = types.SimpleNamespace(read_records=records, memo_read=announced.append)
            calls = []
            def original(family, offset):
                calls.append(offset)
                return 100 if 10 <= offset < 20 else None
            gate = types.SimpleNamespace(cfg_path=lambda p:path, _rowbase_proven_delta=original)
            with patch.dict('sys.modules',gate_read_cache=cache):
                with B.immutable_selection(gate):
                    self.assertEqual(gate._rowbase_proven_delta('town',11),100)
                    self.assertEqual(gate._rowbase_proven_delta('town',19),100)
                    self.assertIsNone(gate._rowbase_proven_delta('town',20))
                self.assertEqual(calls,[10,20])
                self.assertGreaterEqual(announced.count(path), 3)  # every question names the file, answered from memory or not
                with self.assertRaisesRegex(ValueError,'changed during generation'):
                    with B.immutable_selection(gate):
                        cache.read_records(path)
                        path.write_text('{}\n')


class CheckBoundaryTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.state = self.root/'build/.state'
        self.state.mkdir(parents=True)
        (self.root/'ledger').mkdir()
        (self.root/'ledger/rows.jsonl').write_text('')
        self.payloads = dict(main=b'main bytes', ovmovie=b'movie bytes', slus=b'executable')
        self.files = {}
        images = []
        for family, data in self.payloads.items():
            disc = self.root/'work/disc/extract'/family
            disc.parent.mkdir(parents=True, exist_ok=True)
            disc.write_bytes(data)
            self.files[family] = dict(disc_path=family, size=len(data), sha1=hashlib.sha1(data).hexdigest())
            output = 'build/'+family+'_'+family+'_bin.bin'
            (self.root/output).write_bytes(data)
            images.append(dict(image=family+'/'+family+'_bin', file=family, start=0, size=len(data), output=output))
        self.index = dict(files=self.files, images=images)
        self.save()
        # Synthetic census report: the gate compares the census with the committed table.
        self.report = dict(main=dict(file_bytes=10, classes=dict(c_text=4, unclassed=6), unclassed=6, c_placement_bytes=4))
        self.census_patch = patch('tools.physical_census.census', return_value=self.report)
        self.census_mock = self.census_patch.start()
        self.addCleanup(self.census_patch.stop)
        self.write_summary(self.report)
        fake_graph = type('FakeGraph', (), dict(files=self.files, documents=lambda self: {}))()
        for context in (patch.object(B,'ROOT',self.root), patch.object(B,'STATE',self.state),
                        patch.object(B,'Graph',return_value=fake_graph), patch.object(B,'selected_images',return_value=[])):
            context.start()
            self.addCleanup(context.stop)

    def save(self):
        (self.state/'index.json').write_text(json.dumps(self.index))

    def write_summary(self, report):
        from tools.physical_census import SUMMARY, table
        path = self.root/SUMMARY
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(table(report))

    def check(self):
        with contextlib.redirect_stdout(io.StringIO()):
            B.check()

    def test_all_images_and_executable_match(self):
        self.check()
        self.assertEqual(B.read(self.root/'build/check.json')['matched'],3)

    def test_census_runs_on_full_check_and_agreeing_table_passes(self):
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            B.check()
        self.census_mock.assert_called_once()
        self.assertEqual(self.census_mock.call_args.args[0], self.root)
        self.assertIn('bytes unclassed', out.getvalue())

    def test_census_differing_from_committed_table_fails(self):
        changed = json.loads(json.dumps(self.report))
        changed['main']['classes']['c_text'] += 1
        changed['main']['classes']['unclassed'] -= 1
        self.write_summary(changed)
        with self.assertRaisesRegex(ValueError,'physical class totals differ'):
            self.check()

    def test_missing_committed_table_fails(self):
        (self.root/'docs/evidence/physical_coverage.tsv').unlink()
        with self.assertRaises(FileNotFoundError):
            self.check()

    def test_missing_census_input_fails_not_passes(self):
        self.census_patch.stop()
        self.addCleanup(self.census_patch.start)  # restored so cleanup's stop stays balanced
        with self.assertRaises(FileNotFoundError):
            self.check()

    def test_receipt_binds_each_origin_file_and_decoded_proof_by_sha256(self):
        origins = self.state/'origins'
        origins.mkdir()
        (origins/'main_main_bin.json').write_text('{"cover": {}}')
        proof = self.root/'build/decoded/dungeon/menu_cache'
        proof.mkdir(parents=True)
        (proof/'proof.json').write_text('{}')
        (self.root/'config/decoded').mkdir(parents=True)
        (self.root/'config/decoded/menu_cache.json').write_text('{"image": "dungeon/menu_cache"}')
        self.check()
        receipt = B.read(self.root/'build/check.json')
        by_image = {r['image']: r for r in receipt['results']}
        self.assertEqual(by_image['main/main_bin']['origin_sha256'], hashlib.sha256(b'{"cover": {}}').hexdigest())
        self.assertNotIn('origin_sha256', by_image['ovmovie/ovmovie_bin'])
        self.assertEqual(receipt['decoded'], {'dungeon/menu_cache': hashlib.sha256(b'{}').hexdigest()})

    def test_edited_output_fails(self):
        (self.root/'build/main_main_bin.bin').write_bytes(b'bad')
        with self.assertRaisesRegex(ValueError,'retail mismatch'):
            self.check()

    def test_disc_identity_checked_before_comparing(self):
        (self.root/'work/disc/extract/main').write_bytes(b'wrong disc')
        with self.assertRaisesRegex(ValueError,'disc input identity'):
            self.check()

    def test_omitted_image_cannot_report_success(self):
        self.index['images'].pop()
        self.save()
        with self.assertRaisesRegex(ValueError,'complete image graph'):
            self.check()

    def test_changed_extent_cannot_report_success(self):
        self.index['images'][0]['size']-=1
        self.save()
        with self.assertRaisesRegex(ValueError,'extent differs'):
            self.check()


if __name__ == '__main__':
    unittest.main()

class Pass2CheckTests(unittest.TestCase):
    def test_first_difference_reports_content_and_truncation(self):
        self.assertEqual(B.first_difference(b'abX', b'abc'),2)
        self.assertEqual(B.first_difference(b'ab', b'abc'),2)
        self.assertIsNone(B.first_difference(b'abc',b'abc'))

    def test_missing_sdk_is_explicit_not_genuine(self):
        with tempfile.TemporaryDirectory() as td, patch.object(B,'ROOT',Path(td)):
            status=B.genuine_status()
            self.assertEqual(status['mode'],'maspsx_only')
            self.assertEqual(len(status['missing']),2)
            self.assertIn('--psyq',status['description'])

    def test_graph_cell_change_cannot_be_refreshed_away(self):
        import types
        with tempfile.TemporaryDirectory() as td:
            root=Path(td)
            for name in ('ledger/containers.jsonl','ledger/splits/slus.jsonl','ledger/instance_load_regions.jsonl'):
                p=root/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_text('')
            (root/'config/overlays').mkdir(parents=True)
            (root/'config/overlays/modules.json').write_text('{"modules":[]}')
            graph=types.SimpleNamespace(manifest=dict(inputs={name:B.sha(b'') for name in ('ledger/containers.jsonl','ledger/splits/slus.jsonl','ledger/instance_load_regions.jsonl')}),
                tus={'town/row':dict(recipe_witness=dict(cfg='2.7.2'))},entries={})
            with patch.object(B,'ROOT',root),self.assertRaisesRegex(ValueError,'TU/cell disagrees'):
                B.attest_graph(graph,{'town/row':dict(cfg='2.8.1')})


class MakeReceiptTests(unittest.TestCase):
    def test_changed_source_and_image_reject_levels_proof(self):
        from tools.build.make_evidence import checked_receipt
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);(root/'build').mkdir()
            (root/'unit.c').write_bytes(b'source');(root/'build/image.bin').write_bytes(b'image')
            rec=dict(schema='azure-clean.make-check.v2',images=1,matched=1,results=[dict(result='MATCH')],
                inputs={'unit.c':B.sha(b'source')},outputs={'build/image.bin':B.sha(b'image')})
            (root/'build/check.json').write_text(json.dumps(rec))
            self.assertEqual(checked_receipt(root)['matched'],1)
            (root/'unit.c').write_bytes(b'changed')
            with self.assertRaisesRegex(ValueError,'stale make check proof'):checked_receipt(root)
            (root/'unit.c').write_bytes(b'source');(root/'build/image.bin').write_bytes(b'changed')
            with self.assertRaisesRegex(ValueError,'stale make check proof'):checked_receipt(root)

    def test_failed_or_empty_check_never_grants_a_level(self):
        from tools.build.make_evidence import checked_receipt
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);(root/'build').mkdir()
            for rec in (dict(schema='azure-clean.make-check.v2',images=1,matched=0,results=[dict(result='DIFF')]),
                        dict(schema='azure-clean.make-check.v2',images=0,matched=0,results=[])):
                (root/'build/check.json').write_text(json.dumps(rec))
                with self.assertRaises(ValueError):checked_receipt(root)

class MakePlacementTests(unittest.TestCase):
    def test_checked_member_needs_consumed_shared_header_without_certificates(self):
        from tools.build import make_evidence as E
        with tempfile.TemporaryDirectory() as td:
            root=Path(td)
            for d in ('src','include/shared','config/overlays'):(root/d).mkdir(parents=True,exist_ok=True)
            (root/'include/shared/unit.h').write_text('extern void unit(void);\n')
            (root/'src/unit.c').write_text('#include "shared/unit.h"\nvoid unit(void) {}\n')
            m=dict(key='unit',source='src/unit.c',headers=['include/shared/unit.h'],members=[dict(id='town/unit')])
            (root/'config/overlays/modules.json').write_text(json.dumps(dict(modules=[m])))
            (root/'config/slus_modules.json').write_text('{"modules":[]}')
            with patch.object(E,'checked_receipt',return_value=dict(rows={'town/unit':['town/check_unit']})):
                result=E.placements(root)
                self.assertEqual(result['town/unit']['images'],['town/check_unit'])
                self.assertFalse((root/'ledger/modules').exists())
                (root/'src/unit.c').write_text('void unit(void) {}\n')
                self.assertEqual(E.placements(root),{})

class SlusPlacementViewTests(unittest.TestCase):
    def test_slus_module_uses_registered_build_view_paths(self):
        from tools.build import make_evidence as E
        with tempfile.TemporaryDirectory() as td:
            root=Path(td)
            for d in ('build_slus/src','include/shared','config/overlays'):(root/d).mkdir(parents=True,exist_ok=True)
            (root/'include/shared/unit.h').write_text('extern void unit(void);\n')
            (root/'build_slus/include').symlink_to(root/'include',target_is_directory=True)
            (root/'build_slus/src/owner.c').write_text('#include "shared/unit.h"\nvoid unit(void) {}\n')
            (root/'config/overlays/modules.json').write_text('{"modules":[]}')
            m=dict(name='unit',source='src/owner.c',headers=['include/shared/unit.h'],members=[dict(id='slus/unit')])
            (root/'config/slus_modules.json').write_text(json.dumps(dict(modules=[m])))
            with patch.object(E,'checked_receipt',return_value=dict(rows={'slus/unit':['slus/slus_bin']})):
                self.assertEqual(E.placements(root)['slus/unit']['module'],'unit')


class SlusAssemblyDependencyTests(unittest.TestCase):
    def test_shared_include_is_a_dependency_of_slus_assembly(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);(root/'build_slus').mkdir()
            (root/'build_slus/asm').mkdir()
            (root/'build_slus/include').mkdir()
            (root/'build_slus/asm/unit.s').write_text('.include "labels.inc"\n')
            (root/'build_slus/include/labels.inc').write_text('.macro glabel name\n.endm\n')
            (root/'build_slus/build.ninja').write_text('rule as\n  command = as $in -o $out\nbuild build/asm/unit.o: as asm/unit.s\n')
            with patch.object(B,'ROOT',root):
                rules,count=B.slus_rules([])
            assembly=next(r for r in rules if r.startswith('build_slus/build/asm/unit.o:'))
            self.assertIn('build_slus/include/labels.inc',assembly.splitlines()[0])
            self.assertNotIn('build/.state/headers.ok',assembly.splitlines()[0])
            self.assertEqual(count,0)


class ContentReuseTests(unittest.TestCase):
    def test_generate_cli_shares_bootstrap_snapshot(self):
        original_cwd = Path.cwd()
        with tempfile.TemporaryDirectory() as td:
            root = Path(td); state = root/'build/.state'
            previous_tempdir = tempfile.tempdir
            try:
                with patch.object(B, 'ROOT', root), patch.object(B, 'STATE', state), \
                     patch.object(B, 'bootstrap') as bootstrap, patch.object(B, 'generate') as generate, \
                     patch('tools.build.export_gate_tools.verify'), patch('sys.argv', ['mkbuild.py', 'generate']):
                    B.main()
                self.assertIs(bootstrap.call_args.args[0], generate.call_args.kwargs['snapshot'])
                self.assertIsInstance(bootstrap.call_args.args[0], B.content_cache.Snapshot)
            finally:
                os.chdir(original_cwd)
                tempfile.tempdir = previous_tempdir

    def test_bootstrap_cache_binds_outputs_sources_and_environment(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);state=root/'build/.state';state.mkdir(parents=True)
            (root/'src').mkdir();source=root/'src/unit.c';source.write_text('int a;')
            calls=[]
            def bootstrap():
                calls.append(1)
                B.write(root/'build_slus/build.ninja','rules')
                B.write(root/'build_slus/build/slus_006.14.ld','script')
            with patch.object(B,'ROOT',root),patch.object(B,'STATE',state), \
                 patch.object(B,'_bootstrap',side_effect=bootstrap),contextlib.redirect_stdout(io.StringIO()):
                B.bootstrap();first=(state/'setup.ok').stat().st_mtime_ns
                B.bootstrap();self.assertEqual(len(calls),1)
                self.assertEqual((state/'setup.ok').stat().st_mtime_ns,first)
                st=source.stat();source.write_text('int b;')
                os.utime(source,ns=(st.st_atime_ns,st.st_mtime_ns))
                B.bootstrap();self.assertEqual(len(calls),2)
                (root/'build_slus/build.ninja').write_text('tampered')
                B.bootstrap();self.assertEqual(len(calls),3)
                with patch.dict(os.environ,AZURE_TEST_BOOTSTRAP='changed'):
                    B.bootstrap();self.assertEqual(len(calls),4)

    def test_identical_stamp_and_ledger_preserve_mtimes(self):
        from common import write_jsonl
        with tempfile.TemporaryDirectory() as td:
            root=Path(td); state=root/'build/.state';state.mkdir(parents=True)
            (root/'h.h').write_text('int a;\n')
            (state/'headers.list').write_text('["h.h"]')
            ledger=root/'rows.jsonl'
            write_jsonl(ledger, [dict(id='unit')]);first=ledger.stat().st_mtime_ns
            write_jsonl(ledger, iter([dict(id='unit')]))
            self.assertEqual(ledger.stat().st_mtime_ns, first)
            with patch.object(B,'ROOT',root),patch.object(B,'STATE',state):
                B.write_stamp('headers');first=(state/'headers.ok').stat().st_mtime_ns
                os.utime(root/'h.h', None)
                B.write_stamp('headers')
                self.assertEqual((state/'headers.ok').stat().st_mtime_ns,first)

    def test_generation_reuses_only_current_inputs_and_generated_bytes(self):
        import types
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);state=root/'build/.state';state.mkdir(parents=True)
            (root/'src').mkdir();source=root/'src/unit.c';source.write_text('int x;')
            (root/'build_slus').mkdir();(root/'build_slus/build.ninja').write_text('')
            calls=[]
            def generate():
                calls.append(1)
                B.put(state/'index.json',dict(inputs=['src/unit.c']))
                B.put(state/'recipes/unit.json',dict(source='src/unit.c'))
                B.write(root/'build/build.mk','images:\n')
            modules=types.SimpleNamespace(closure_snapshot=contextlib.nullcontext)
            with patch.object(B,'ROOT',root),patch.object(B,'STATE',state),patch.object(B,'load_gate'), \
                 patch.object(B,'_generate',side_effect=generate),patch.dict('sys.modules',overlay_module_gate=modules), \
                 contextlib.redirect_stdout(io.StringIO()):
                B.generate();first=(root/'build/build.mk').stat().st_mtime_ns
                B.generate()
                self.assertEqual(len(calls),1)
                self.assertEqual((root/'build/build.mk').stat().st_mtime_ns,first)
                (root/'build/build.mk').write_text('tampered')
                B.generate();self.assertEqual(len(calls),2)
                st=source.stat();source.write_text('int y;')
                os.utime(source,ns=(st.st_atime_ns,st.st_mtime_ns))
                B.generate();self.assertEqual(len(calls),3)
                (root/'src/added.c').write_text('int z;')
                B.generate();self.assertEqual(len(calls),4)
                # Equal bytes through a different link must not reuse an old view.
                target=root/'src/target.c';target.write_text(source.read_text())
                source.unlink();source.symlink_to(target)
                B.generate();self.assertEqual(len(calls),5)

    def test_closure_reuses_shared_headers_and_detects_midrun_change(self):
        from gate import overlay_module_gate as M
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);(root/'src').mkdir();(root/'include').mkdir()
            (root/'src/a.c').write_text('#include "shared.h"\n')
            (root/'src/b.c').write_text('#include "shared.h"\n')
            header=root/'include/shared.h';header.write_text('#include "leaf.h"\n')
            (root/'include/leaf.h').write_text('int a;\n')
            expected={'include/shared.h','include/leaf.h'}
            with patch.object(M,'read_text',wraps=M.read_text) as reads:
                with M.closure_snapshot():
                    self.assertEqual(M.closure(root,['src/a.c']),expected|{'src/a.c'})
                    self.assertEqual(M.closure(root,['src/b.c']),expected|{'src/b.c'})
                self.assertEqual(reads.call_count,4)
            with self.assertRaisesRegex(ValueError,'include inputs changed'):
                with M.closure_snapshot():
                    M.closure(root,['src/a.c'])
                    st=header.stat();header.write_text('int b;\n')
                    os.utime(header,ns=(st.st_atime_ns,st.st_mtime_ns))
            with self.assertRaisesRegex(ValueError,'include inputs changed'):
                with M.closure_snapshot():
                    M.closure(root,['src/a.c'])
                    (root/'src/shared.h').write_text('int shadows;\n')

    def test_closure_cycles_keep_every_dependency(self):
        from gate import overlay_module_gate as M
        with tempfile.TemporaryDirectory() as td:
            root=Path(td)
            (root/'a.h').write_text('#include "b.h"\n#include "c.h"\n')
            (root/'b.h').write_text('#include "a.h"\n')
            (root/'c.h').write_text('int c;')
            with M.closure_snapshot():
                self.assertEqual(M.closure(root,['a.h']),{'a.h','b.h','c.h'})
                self.assertEqual(M.closure(root,['b.h']),{'a.h','b.h','c.h'})

    def test_rowbase_cache_preserves_first_match_and_deferred_errors(self):
        from gate import overlay_module_gate  # install sibling imports
        from gate import overlay_local_gate as G
        with tempfile.TemporaryDirectory() as td:
            path=Path(td)/'rowbase.jsonl'
            rec=dict(foff_start='0x10',foff_end='0x20',delta='0x1000',base_confidence='proven')
            path.write_text(json.dumps(rec)+'\nnot-json\n')
            with patch.object(G,'cfg_path',return_value=path):
                self.assertEqual(G._rowbase_proven_delta('town',0x12),0x1000)
                self.assertEqual(G._rowbase_proven_delta('town',0x1F),0x1000)
                with self.assertRaisesRegex(SystemExit,':2: invalid rowbase record'):
                    G._rowbase_proven_delta('town',0x20)
                st=path.stat();rec['delta']='0x2000';path.write_text(json.dumps(rec)+'\n')
                os.utime(path,ns=(st.st_atime_ns,st.st_mtime_ns))
                self.assertEqual(G._rowbase_proven_delta('town',0x12),0x2000)


class CheckImageCopyLinkTests(unittest.TestCase):
    def test_link_lists_are_parsed_only_for_a_row_with_a_copy_record(self):
        from unittest.mock import MagicMock
        ll = MagicMock()
        ll.copy_links.return_value = {'town/other': {1: (2, None)}}
        self.assertEqual(B.copy_link_check_object(ll, 'root', 'town/unit', 'obj.o', 'town', 0x10), {})
        ll.load.assert_not_called()
        ll.copy_link_object.assert_not_called()

    def test_row_with_a_record_binds_at_its_link_list_offset(self):
        from unittest.mock import MagicMock
        ll = MagicMock()
        ll.copy_links.return_value = {'town/unit': {1: (2, None)}}
        ll.load.return_value = (None, None, {'town/unit': {'foff': 0x20}}, None)
        ll.copy_link_object.return_value = {'a': 'b'}
        self.assertEqual(B.copy_link_check_object(ll, 'root', 'town/unit', 'obj.o', 'town', 0x10), {'a': 'b'})
        ll.copy_link_object.assert_called_once_with('root', 'town/unit', 'obj.o', container='town', foff=0x20)
        ll.copy_links.return_value = {'town/unit': {1: (2, None)}}
        ll.load.return_value = (None, None, {}, None)
        B.copy_link_check_object(ll, 'root', 'town/unit', 'obj.o', 'town', 0x10)
        self.assertEqual(ll.copy_link_object.call_args.kwargs['foff'], 0x10)
