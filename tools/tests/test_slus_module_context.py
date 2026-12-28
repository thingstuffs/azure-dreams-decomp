"""Grouped row edits compile real sibling/data context and invalidate shared evidence."""
import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import slus_module_context as C
from row_db import slus_edges
from fidelity.slus_iso import SlusView


class ModuleContextTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        for p in ('config', 'src/slus', 'raw/slus', 'include', 'scratch'):
            (self.root / p).mkdir(parents=True)
        self.module = {
            'name': 'sample', 'source': 'src/sample.c',
            'members': [{'id': 'slus/a', 'source': 'src/a.c', 'functions': ['a']},
                        {'id': 'slus/b', 'source': 'src/b.c', 'functions': ['b']}],
            'headers': ['include/shared.h'],
            'recipe': {'ccver': '2.7.2-cdk', 'ccflags': '', 'asflags': ''},
            'data': [], 'evidence': 'docs/evidence/sample.md'}
        (self.root / 'config/slus_modules.json').write_text(json.dumps({'version': 1, 'modules': [self.module]}))
        (self.root / 'include/shared.h').write_text('extern int count;\nint a(void);\nint b(void);\n')
        (self.root / 'src/slus/sample.c').write_text('#include "shared.h"\nint count = 4;\n#include "a.c"\n#include "b.c"\n')
        (self.root / 'src/slus/a.c').write_text('int a(void) { return count + 1; }\n')
        (self.root / 'src/slus/b.c').write_text('int b(void) { return a(); }\n')
        self.row = {'id': 'slus/a', 'kind': 'slus', 'c_path': 'src/a.c'}

    @unittest.skipUnless(shutil.which('cc'), 'host compiler unavailable')
    def test_candidate_uses_actual_definition_and_sibling(self):
        candidate = self.root / 'scratch/candidate.c'
        candidate.write_text('int a(void) { return count + 3; }\n')
        wrapper = C.compilation_source(self.row, candidate, self.root / 'scratch', root=self.root)
        main = self.root / 'scratch/main.c'
        main.write_text('#include "shared.h"\nint main(void) { return b() != 7; }\n')
        exe = self.root / 'scratch/program'
        subprocess.run(['cc', '-I', str(self.root / 'include'), str(wrapper), str(main), '-o', str(exe)], check=True)
        self.assertEqual(subprocess.run([str(exe)]).returncode, 0)
        self.assertIn('count + 1', (self.root / 'src/slus/a.c').read_text())

    def test_all_shared_inputs_invalidate_both_rows(self):
        sibling = dict(self.row, id='slus/b', c_path='src/b.c')
        for path in C.input_paths(self.module, self.root):
            before = C.fingerprint(self.row, self.root)
            self.assertEqual(before, C.fingerprint(sibling, self.root))
            path.write_text(path.read_text() + '\n/* changed */\n')
            self.assertNotEqual(before, C.fingerprint(self.row, self.root))
            self.assertEqual(C.fingerprint(self.row, self.root), C.fingerprint(sibling, self.root))

    def test_historical_raw_source_stays_standalone(self):
        raw = self.root / 'raw/slus/a.c'
        raw.write_text('int a(void) { return 0; }\n')
        self.assertEqual(C.compilation_source(self.row, raw, self.root / 'scratch', self.root), raw)

    def test_missing_reordered_or_undeclared_includes_refused(self):
        source = self.root / 'src/slus/sample.c'
        for text in ('#include "a.c"\n', '#include "b.c"\n#include "a.c"\n', '#include "extra.c"\n'):
            source.write_text(text)
            with self.assertRaises(ValueError):
                C.compilation_source(self.row, self.root / 'src/slus/a.c', self.root / 'scratch', self.root)

    def test_inlined_wrapper_uses_recorded_physical_tu(self):
        from source_layout import slus_source
        import layout_apply as A
        import guarded_package as P
        (self.root / 'ledger').mkdir()
        (self.root / 'ledger/rows.jsonl').write_text(''.join(json.dumps({
            'id': 'slus/' + name, 'container': 'slus', 'c_path': 'src/' + name + '.c'}) + '\n'
            for name in ('a', 'b')))
        tree = self.root / 'tree.tsv'
        tree.write_text('current_path\tproposed_path\nsrc/slus/sample.c\tsrc/engine/audio/sample.c\n')
        inline = self.root / 'inline.tsv'
        inline.write_text('tu_current\tinclude_line\tinclude_token\tmember_source\tmember_id\tmanifest_key\tmember_order\tcondition_depth\thold\n' + ''.join(
            'src/slus/sample.c\t%d\t%s.c\tsrc/slus/%s.c\tslus/%s\tsample\t%d\t0\t\n' % (order+2, name, name, name, order)
            for order, name in enumerate(('a', 'b'), 1)))
        changes, report = A.plan(self.root, tree, inline=inline)
        A.apply_reviewed(self.root, changes, report, report['plan_sha256'])
        moved = self.root / 'src/engine/audio/sample.c'
        self.assertFalse((self.root / 'src/slus/a.c').exists())
        self.assertEqual(slus_source('src/a.c', self.root), moved)
        self.assertEqual(slus_source('src/sample.c', self.root), moved)
        self.assertEqual(C.compilation_source(self.row, moved,
                                              self.root / 'scratch', self.root), moved)
        candidate = self.root / 'scratch/candidate.c'
        candidate.write_text('int a(void) { return 3; }\n')
        with self.assertRaisesRegex(ValueError, 'edit the inlined physical TU'):
            C.compilation_source(self.row, candidate, self.root / 'scratch', self.root)

    def test_the_inline_records_are_read_once_for_all_owners(self):
        import source_layout as S
        count = 5
        recipe = self.module['recipe']
        owners = [dict(self.module, name='part%d' % i, source='src/part%d.c' % i,
                       members=[{'id': 'slus/m%d' % i, 'source': 'src/m%d.c' % i, 'functions': ['m%d' % i]}])
                  for i in range(count)]
        for i in range(count):
            # The even members are written out in their module's file; the odd ones are included.
            text = 'int m%d(void) { return %d; }\n' % (i, i)
            if i % 2:
                (self.root / ('src/slus/m%d.c' % i)).write_text(text)
                text = '#include "m%d.c"\n' % i
            (self.root / ('src/slus/part%d.c' % i)).write_text('#include "code.%d.inc.c"\n' % i + text)
        (self.root / 'src/slus/code.c').write_text('int rest(void) { return 9; }\n')
        parent = {'id': 'slus/code', 'source': 'src/code.c', 'recipe': recipe,
                  'functions': ['rest'] + ['f%d' % i for i in range(count)],
                  'parts': [{'module': 'part%d' % i, 'functions': ['f%d' % i]} for i in range(count)]}
        paths = {'remainders': {'src/code.c': 'src/code.rest.c'},
                 'parts': {'slus/code': {'part%d' % i: 'src/code.%d.inc.c' % i for i in range(count)}}}
        rendered = {'remainder': 'int rest(void) { return 9; }\n',
                    'parts': {'part%d' % i: 'int f%d(void) { return %d; }\n' % (i, i) for i in range(count)}}
        records = [{'member_id': 'slus/m%d' % i, 'tu_new': 'src/slus/part%d.c' % i} for i in range(0, count, 2)]
        row = {'id': 'slus/code', 'kind': 'slus', 'c_path': 'src/code.c'}
        out = self.root / 'scratch/views'
        with patch.object(C, 'partition_context', return_value=([parent], owners, {})), \
             patch.object(C.partitions, 'output_paths', return_value=paths), \
             patch.object(C.partitions, 'render_parent', return_value=rendered), \
             patch.object(S, 'inline_records', return_value=records) as read:
            C.compilation_sources(row, self.root / 'src/slus/code.c', out, self.root)
        self.assertEqual(read.call_count, 1)
        for i in range(count):
            text = (out / 'partition_context/src' / ('part%d.c' % i)).read_text()
            self.assertEqual('m%d.c' % i in text, bool(i % 2))
            self.assertIn('code.%d.inc.c' % i, text)

    def test_logical_rows_survive_one_physical_edge(self):
        ninja = 'build build/src/sample.o: cc src/sample.c\n  ccver = 2.7.2-cdk\n  ccflags = \n  asflags = \n'
        edges = slus_edges(ninja, self.root)
        self.assertEqual([e['src'] for e in edges], ['src/a.c', 'src/b.c'])
        self.assertEqual([e['out'] for e in edges], ['build/src/a.o', 'build/src/b.o'])

    def test_individual_recipe_move_refused(self):
        with self.assertRaisesRegex(ValueError, 'verify all members together'):
            C.require_individual_recipe(self.row, self.root)

    def test_conflicting_and_incomplete_recipe_trials_refused_before_build(self):
        view = object.__new__(SlusView)
        view.modules = [self.module]
        self.assertIn('conflicting', view.gate({'a': (None, '2.8.1', ''), 'b': (None, '2.7.2-cdk', '')})['detail'])
        self.assertIn('every member', view.gate({'a': (None, '2.8.1', '')})['detail'])


if __name__ == '__main__':
    unittest.main()
