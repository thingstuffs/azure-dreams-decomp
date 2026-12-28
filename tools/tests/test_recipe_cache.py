"""Scoped configure must emit the same bytes as a fresh full enumeration."""
import contextlib
import io
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import types
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from tools.build import mkbuild as B, content_cache
from tools.build.recipe_cache import RecipeCache, load


def load_blob(blob):
    with tempfile.NamedTemporaryFile(suffix='.gz') as f:
        f.write(blob); f.flush()
        return load(Path(f.name))


class ScopedConfigureTests(unittest.TestCase):
    def setUp(self):
        global M
        from gate import overlay_module_gate as M
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.state = self.root/'build/.state'
        for d in ('src', 'include', 'config', 'build_slus', 'build/.state'):
            (self.root/d).mkdir(parents=True, exist_ok=True)
        self.write('src/a.c', '#include "shared.h"\nint a;\n')
        self.write('src/b.c', '#include "shared.h"\nint b;\n')
        self.write('include/shared.h', '#include "leaf.h"\n')
        self.write('include/leaf.h', 'int leaf;\n')
        self.write('config/selection.json', '{"flag": "old"}')
        self.write('build_slus/build.ninja', '')
        self.calls = []

    def write(self, name, text):
        (self.root/name).write_text(text)

    def produce(self):
        """Small graph using the production checkpoint and closure paths."""
        selection = json.loads((self.root/'config/selection.json').read_text())
        commands, images = [], []
        for name in ('a', 'b'):
            def recipe():
                self.calls.append(name)
                # via_flat: read the row through its flat view link, as the overlay gate does
                path = (self.root/'build_ovl/layout_flat/c' if getattr(self, 'via_flat', False) else self.root/'src')/(name+'.c')
                return dict(source='src/'+name+'.c', flag=selection['flag'], evidence=B.sha(path.read_bytes()))
            spec = B.checkpoint('recipe:'+name, recipe)
            spec['dependencies'] = sorted(B.include_closure(M, self.root, [spec['source']]))
            key = B.sha(json.dumps(spec, sort_keys=True).encode())[:24]
            B.put(self.state/'recipes'/(key+'.json'), spec)
            B.put(self.state/'images'/(name+'.json'), dict(recipe=key))
            commands.append(B.rule(['obj/'+key], spec['dependencies'], 'cc '+spec['source']))
            images.append(name)
        B.put(self.state/'index.json', dict(inputs=['config/selection.json'], images=images))
        B.write(self.root/'build/build.mk', ''.join(commands))

    def generate(self, full=False):
        gate = types.SimpleNamespace(closure_snapshot=M.closure_snapshot)
        with patch.object(B, 'ROOT', self.root), patch.object(B, 'STATE', self.state), \
             patch.object(B, 'load_gate'), patch.object(B, '_generate', side_effect=self.produce), \
             patch.dict('sys.modules', overlay_module_gate=gate), contextlib.redirect_stdout(io.StringIO()):
            B.generate(full=full)

    def outputs(self):
        marker = json.loads((self.state/'configure.json').read_text())
        return {n: (self.root/n).read_bytes() for n in marker['outputs']
                if n != 'build/.state/configure-cache.json.gz'}

    def current_dependencies(self):
        keys = [json.loads((self.state/'images'/(n+'.json')).read_text())['recipe'] for n in ('a', 'b')]
        return {d for k in keys for d in json.loads((self.state/'recipes'/(k+'.json')).read_text())['dependencies']}

    def assert_full_equal(self):
        scoped = self.outputs()
        self.generate(full=True)
        self.assertEqual(scoped, self.outputs())

    def test_source_same_mtime_and_new_evidence_key_match_full(self):
        self.generate()
        self.calls.clear()
        p = self.root/'src/a.c'; st = p.stat()
        p.write_text(p.read_text()+'extern void stop(void);\n')
        os.utime(p, ns=(st.st_atime_ns, st.st_mtime_ns))
        self.generate()
        self.assertEqual(self.calls, ['a'])
        self.assert_full_equal()

    def test_header_closure_change_and_cycle_match_full(self):
        self.generate()
        self.calls.clear()
        self.write('include/shared.h', '#include "leaf.h"\n#include "shared.h"\n')
        self.generate()
        self.assertEqual(self.calls, [])
        self.assert_full_equal()

    def test_new_local_header_shadows_fallback_and_matches_full(self):
        self.generate()
        self.calls.clear()
        self.write('src/shared.h', 'int local;\n')
        self.generate()
        self.assertEqual(self.calls, ['a', 'b'])
        for p in (self.state/'recipes').glob('*.json'):
            if 'src/shared.h' in json.loads(p.read_text())['dependencies']:
                break
        else:
            self.fail('local include shadow was not discovered')
        self.assert_full_equal()

    def test_file_set_edits_elsewhere_keep_records_and_match_full(self):
        # The guard binds source/include presence per record, not globally: adding, removing or renaming a file
        # that no record read (or listed the directory of) regenerates nothing.
        (self.root/'src/other').mkdir()
        self.write('src/other/x.c', 'int x;\n')
        self.generate(); self.calls.clear()
        for edit in (lambda: self.write('src/other/new.c', 'int n;\n'),
                     lambda: (self.root/'src/other/new.c').rename(self.root/'src/other/renamed.c'),
                     lambda: (self.root/'src/other/renamed.c').unlink()):
            edit()
            self.generate()
            self.assertEqual(self.calls, [])
            self.assert_full_equal()
            self.generate(); self.calls.clear()  # the full run left a cold cache: warm it again

    def test_new_sibling_regenerates_only_records_that_read_its_directory(self):
        self.generate(); self.calls.clear()
        self.write('src/c.c', 'int c;\n')  # the recipes read src/a.c and src/b.c: src/ is their directory
        self.generate()
        self.assertEqual(self.calls, ['a', 'b'])
        self.assert_full_equal()

    def test_review_ledger_edit_keeps_configure_warm(self):
        (self.root/'ledger').mkdir(exist_ok=True)
        for name in ('ledger/clone_sources.jsonl', 'ledger/baseline.jsonl'):
            self.write(name, '{"row": 1}\n')
        self.generate(); self.calls.clear()
        self.write('ledger/clone_sources.jsonl', '{"row": 2}\n')
        self.generate()
        self.assertEqual(self.calls, [])
        self.write('ledger/baseline.jsonl', '{"row": 2}\n')  # a configure ledger stays in the guard
        self.generate()
        self.assertEqual(self.calls, ['a', 'b'])
        self.assert_full_equal()

    def test_cache_subdirectory_leaves_a_recorded_listing(self):
        """Records bind the listing of a read file's directory; an untracked cache/ there (live ledger/cache) does
        not count, any other new entry does."""
        (self.root/'ledger').mkdir(exist_ok=True)
        self.write('ledger/layout.jsonl', '{}\n')
        context = dict(schema=1, root=str(self.root))
        def run(saved=None):
            cache = RecipeCache(self.root, {}, context, saved)
            cache.memo('reader', lambda: (self.root/'ledger/layout.jsonl').read_text())
            return cache, dict(guard=cache.guard, records=cache.records)
        _, saved = run()
        self.assertIn('ledger', saved['records']['reader']['inputs'])
        (self.root/'ledger/cache').mkdir()
        cache, _ = run(saved)
        self.assertEqual((cache.hits, cache.misses), (1, 0))
        self.write('ledger/new.jsonl', '{}\n')
        cache, _ = run(saved)
        self.assertEqual((cache.hits, cache.misses), (0, 1))

    def test_removed_and_renamed_header_rebind_the_closure(self):
        self.generate(); self.calls.clear()
        (self.root/'include/leaf.h').rename(self.root/'include/leaf2.h')
        self.write('include/shared.h', '#include "leaf2.h"\n')
        self.generate()
        self.assertEqual(self.calls, [])
        deps = self.current_dependencies()
        self.assertIn('include/leaf2.h', deps)
        self.assertNotIn('include/leaf.h', deps)
        self.assert_full_equal()

    def test_header_created_in_an_existing_subdirectory_shadows_and_matches_full(self):
        # a.c includes "sub/leaf.h", found at include/sub/leaf.h; src/sub/ already exists, so only the closure's
        # recorded resolution miss (src/sub/leaf.h) can see the new header
        (self.root/'include/sub').mkdir()
        self.write('include/sub/leaf.h', 'int leaf;\n')
        (self.root/'src/sub').mkdir()
        self.write('src/sub/other.h', 'int other;\n')
        self.write('src/a.c', '#include "sub/leaf.h"\nint a;\n')
        self.generate(); self.calls.clear()
        self.write('src/sub/leaf.h', 'int local;\n')
        self.generate()
        deps = self.current_dependencies()
        self.assertIn('src/sub/leaf.h', deps)
        self.assertNotIn('include/sub/leaf.h', deps)
        self.assert_full_equal()

    def flat_view(self, **targets):
        """build_ovl/layout_flat/c/<name> -> <root>/<target> (absolute, like materialize_flat)."""
        flat = self.root/'build_ovl/layout_flat/c'
        flat.mkdir(parents=True, exist_ok=True)
        for name, target in targets.items():
            link = flat/(name+'.c')
            if os.path.lexists(link):
                link.unlink()
            link.symlink_to(self.root/target)

    def test_flat_view_entry_added_keeps_records_and_matches_full(self):
        # A file added directly in src/<container>/ adds a flat view link (and changes that listing): records that
        # read other rows through their own links keep them; before, the guard context bound every view link.
        self.via_flat = True
        (self.root/'src/other').mkdir()
        self.write('src/other/x.c', 'int x;\n')
        self.flat_view(a='src/a.c', b='src/b.c')
        self.generate(); self.calls.clear()
        self.flat_view(x='src/other/x.c')
        self.generate()
        self.assertEqual(self.calls, [])
        self.assert_full_equal()
        self.generate(); self.calls.clear()
        (self.root/'build_ovl/layout_flat/c/x.c').unlink()
        self.generate()
        self.assertEqual(self.calls, [])
        self.assert_full_equal()

    def test_flat_view_link_repointed_regenerates_its_reader(self):
        # A row moved to another existing file without its old file changing (a layout edit): only the link moved
        self.via_flat = True
        (self.root/'src/other').mkdir()
        self.write('src/other/a.c', '#include "shared.h"\nint moved;\n')
        self.flat_view(a='src/a.c', b='src/b.c')
        self.generate(); self.calls.clear()
        self.flat_view(a='src/other/a.c')
        self.generate()
        self.assertEqual(self.calls, ['a'])
        self.assert_full_equal()

    def test_authority_edit_invalidates_all_records(self):
        self.generate(); self.calls.clear()
        self.write('config/selection.json', '{"flag": "new"}')
        self.generate()
        self.assertEqual(self.calls, ['a', 'b'])
        self.assert_full_equal()

    def test_sdk_availability_invalidates_the_unchanged_fast_path(self):
        self.generate(); self.calls.clear()
        for name in ('toolchain/genuine/bin/wibo', 'toolchain/genuine/psyq/psyq4.4/ASPSX.EXE'):
            p = self.root/name; p.parent.mkdir(parents=True, exist_ok=True); p.write_bytes(b'tool')
        self.generate()
        self.assertEqual(self.calls, ['a', 'b'])
        self.assert_full_equal()

    def test_missing_or_edited_generated_file_and_cache_force_full(self):
        self.generate()
        for name in ('build/build.mk', 'build/.state/configure-cache.json.gz', 'build/.state/images/a.json'):
            self.calls.clear()
            (self.root/name).write_bytes(b'tampered')
            self.generate()
            self.assertEqual(self.calls, ['a', 'b'])
            self.assert_full_equal()

    def test_symlink_and_environment_changes_force_full(self):
        self.generate(); self.calls.clear()
        p = self.root/'include/leaf.h'
        p.unlink(); p.symlink_to(self.root/'include/shared.h')
        self.generate()
        self.assertEqual(self.calls, ['a', 'b'])
        self.assert_full_equal()
        self.calls.clear()
        with patch.dict(os.environ, AZURE_SCOPED_TEST='changed'):
            self.generate()
        self.assertEqual(self.calls, ['a', 'b'])
        self.calls.clear()
        with patch.dict(os.environ, CPATH=str(self.root/'include')):
            self.generate()
        self.assertEqual(self.calls, ['a', 'b'])

    def test_owner_and_review_source_reads_are_record_dependencies(self):
        inputs = content_cache.hashes(self.root, content_cache.inventory(self.root, ('src', 'include', 'config')))
        cache = RecipeCache(self.root, inputs, {})
        def producer():
            return (self.root/'src/a.c').read_text() + (self.root/'src/b.c').read_text()
        original = cache.memo('projection', producer)
        saved_path = self.state/'cache.gz'; saved_path.write_bytes(cache.blob())
        self.write('src/b.c', 'int changed_owner;\n')
        changed = content_cache.hashes(self.root, inputs)
        next_cache = RecipeCache(self.root, changed, {}, load(saved_path))
        self.assertNotEqual(next_cache.memo('projection', producer), original)
        self.assertEqual(next_cache.misses, 1)

    def test_driver_edit_reuses_only_unchanged_include_closures(self):
        for name, text in {'tools/build/mkbuild.py': 'driver one',
                           'tools/gate/overlay_module_gate.py': 'walker one'}.items():
            p = self.root/name; p.parent.mkdir(parents=True, exist_ok=True); p.write_text(text)
        names = ['tools/build/mkbuild.py', 'tools/gate/overlay_module_gate.py',
                 'src/a.c', 'include/shared.h', 'include/leaf.h']
        calls = []
        def walk(root, starts):
            calls.append(tuple(starts))
            return ['src/a.c', 'include/shared.h', 'include/leaf.h']
        module = types.SimpleNamespace(closure=walk, closure_probes=lambda root, starts: [])
        def cache(entry='same entry'):
            return RecipeCache(self.root, content_cache.hashes(self.root, names), {},
                               load(self.state/'cache.gz'), closure_entry=entry)
        initial = cache()
        expected = initial.closure(module, self.root, ['src/a.c'])
        initial.memo('other:a', lambda: 'row one', lambda value: [])
        (self.state/'cache.gz').write_bytes(initial.blob())
        self.write('tools/build/mkbuild.py', 'driver two')
        changed_driver = cache()
        self.assertEqual(changed_driver.closure(module, self.root, ['src/a.c']), expected)
        self.assertEqual(len(calls), 1)
        changed_driver.memo('other:a', lambda: 'row two', lambda value: [])
        self.assertEqual((changed_driver.hits, changed_driver.misses), (1, 1))
        module.closure = lambda root, starts: ['src/a.c']
        rebound = cache()
        self.assertEqual(rebound.closure(module, self.root, ['src/a.c']), ['src/a.c'])
        self.assertEqual(rebound.misses, 1)
        module.closure = walk
        module.__name__ = 'different_walker_module'
        different_module = cache()
        different_module.closure(module, self.root, ['src/a.c'])
        self.assertEqual(different_module.misses, 1)
        del module.__name__
        changed_entry = cache('different entry')
        changed_entry.closure(module, self.root, ['src/a.c'])
        self.assertEqual(len(calls), 3)
        self.write('tools/gate/overlay_module_gate.py', 'walker two')
        changed_walker = cache()
        changed_walker.closure(module, self.root, ['src/a.c'])
        self.assertEqual(len(calls), 4)
        self.write('include/leaf.h', 'int changed_leaf;\n')
        changed_header = cache()
        changed_header.closure(module, self.root, ['src/a.c'])
        self.assertEqual(len(calls), 5)

    def test_ledger_or_link_config_edit_keeps_include_closures(self):
        for name, text in {'tools/build/mkbuild.py': 'driver', 'tools/gate/overlay_module_gate.py': 'walker',
                           'tools/gate/asm_paths.py': 'paths', 'ledger/rows.jsonl': '{"id": 1}\n',
                           'config/link/town/a.json': '{}'}.items():
            p = self.root/name; p.parent.mkdir(parents=True, exist_ok=True); p.write_text(text)
        names = ['tools/build/mkbuild.py', 'tools/gate/overlay_module_gate.py', 'tools/gate/asm_paths.py',
                 'ledger/rows.jsonl', 'config/link/town/a.json', 'src/a.c', 'include/shared.h', 'include/leaf.h']
        calls = []
        def walk(root, starts):
            calls.append(tuple(starts))
            return ['src/a.c', 'include/shared.h', 'include/leaf.h']
        module = types.SimpleNamespace(closure=walk, closure_probes=lambda root, starts: [])
        def cache():
            return RecipeCache(self.root, content_cache.hashes(self.root, names), {},
                               load(self.state/'cache.gz'), closure_entry='entry')
        initial = cache()
        expected = initial.closure(module, self.root, ['src/a.c'])
        initial.memo('other:a', lambda: 'row one', lambda value: [])
        (self.state/'cache.gz').write_bytes(initial.blob())
        self.write('ledger/rows.jsonl', '{"id": 2}\n')
        self.write('config/link/town/a.json', '{"moved": 1}')
        data_changed = cache()
        self.assertEqual(data_changed.closure(module, self.root, ['src/a.c']), expected)
        self.assertEqual(len(calls), 1)
        data_changed.memo('other:a', lambda: 'row two', lambda value: [])
        self.assertEqual((data_changed.hits, data_changed.misses), (1, 1))
        self.assertEqual(data_changed.guard_reason, 'authority inputs changed; include closures kept')
        self.write('tools/gate/asm_paths.py', 'paths two')
        helper_changed = cache()
        helper_changed.closure(module, self.root, ['src/a.c'])
        self.assertEqual(len(calls), 2)

    def test_closure_guard_binds_the_toolchain(self):
        base = {'tools/build/recipe_cache.py': 'a', 'toolchain/compilers/gcc-x/gcc': 'g', 'toolchain/compilers/gcc-x/cpp': 'c',
                'ledger/rows.jsonl': 'r'}
        guard = RecipeCache.closure_guard_for(base, {}, 'entry')
        self.assertEqual(RecipeCache.closure_guard_for(dict(base, **{'ledger/rows.jsonl': 'r2'}), {}, 'entry'), guard)
        for name in ('tools/build/recipe_cache.py', 'toolchain/compilers/gcc-x/gcc', 'toolchain/compilers/gcc-x/cpp'):
            self.assertNotEqual(RecipeCache.closure_guard_for(dict(base, **{name: 'changed'}), {}, 'entry'), guard, name)
        self.assertNotEqual(RecipeCache.closure_guard_for(dict(base, **{'toolchain/compilers/gcc-x/cc1': 'new'}), {},
                                                          'entry'), guard)

    def test_closure_record_binds_its_resolution_misses(self):
        calls = []
        def walk(root, starts):
            calls.append(1)
            return ['src/a.c', 'include/shared.h']
        miss = self.root/'src/shared.h'  # tried before include/shared.h resolved
        module = types.SimpleNamespace(closure=walk, closure_probes=lambda root, starts: [miss])
        names = ['src/a.c', 'include/shared.h']
        first = RecipeCache(self.root, content_cache.hashes(self.root, names), {})
        self.assertEqual(first.closure(module, self.root, ['src/a.c']), ['include/shared.h', 'src/a.c'])
        self.assertEqual(first.closure_probe_names(), ['src/shared.h'])
        saved = load_blob(first.blob())
        self.write('src/unrelated.h', 'int u;\n')  # a new file the walk never tried: the record still holds
        second = RecipeCache(self.root, content_cache.hashes(self.root, names + ['src/unrelated.h']), {}, saved)
        self.assertEqual(second.guard, first.guard)
        second.closure(module, self.root, ['src/a.c'])
        self.assertEqual((len(calls), second.hits), (1, 1))
        self.assertEqual(second.closure_probe_names(), ['src/shared.h'])
        self.write('src/shared.h', 'int local;\n')  # the miss now exists: the record is stale
        third = RecipeCache(self.root, content_cache.hashes(self.root, names + ['src/shared.h']), {}, saved)
        third.closure(module, self.root, ['src/a.c'])
        self.assertEqual((len(calls), third.misses), (2, 1))
        module.closure_probes = None  # a walker that cannot report its misses is never cached
        fourth = RecipeCache(self.root, {}, {}, saved)
        fourth.closure(module, self.root, ['src/a.c'])
        self.assertEqual((len(calls), fourth.closure_probe_names(), fourth.records), (3, None, {}))

    def test_walker_module_identity_changes_within_one_configure(self):
        calls = []
        def walk(root, starts):
            calls.append(1)
            return starts
        module = types.SimpleNamespace(__name__='first', closure=walk, closure_probes=lambda root, starts: [])
        cache = RecipeCache(self.root, {}, {})
        cache.closure(module, self.root, ['src/a.c'])
        module.__name__ = 'second'
        cache.closure(module, self.root, ['src/a.c'])
        self.assertEqual(len(cache.records), 2)
        self.assertEqual(len(calls), 2)

    def test_input_mutation_during_generation_cannot_publish_receipt(self):
        self.generate()
        marker = (self.state/'configure.json').read_bytes()
        self.write('src/a.c', 'int first_change;\n')
        original = self.produce
        def racing_producer():
            original()
            self.write('src/a.c', 'int second_change;\n')
        with patch.object(self, 'produce', side_effect=racing_producer):
            with self.assertRaisesRegex(ValueError, 'inputs changed during generation'):
                self.generate()
        self.assertEqual((self.state/'configure.json').read_bytes(), marker)

    def test_external_header_link_still_binds_its_logical_input(self):
        # Some configured include trees are links. Their bytes must remain a
        # dependency even when realpath lies outside the cache's root.
        nested = self.root/'nested'
        (nested/'include').mkdir(parents=True)
        header = self.root/'external.h'; header.write_text('int old;\n')
        (nested/'include/shared.h').symlink_to(header)
        before = content_cache.hashes(nested, ['include/shared.h'])
        cache = RecipeCache(nested, before, {})
        cache.memo('headers', lambda: ['include/shared.h'],
                   lambda found: [nested/n for n in found])
        saved = dict(guard=cache.guard, records=cache.records)
        header.write_text('int new;\n')
        next_cache = RecipeCache(nested, content_cache.hashes(nested, before), {}, saved)
        next_cache.memo('headers', lambda: ['include/shared.h'],
                        lambda found: [nested/n for n in found])
        self.assertEqual(next_cache.misses, 1)

    def test_review_and_optional_files_outside_inventory_are_bound(self):
        from gate_read_cache import observe
        (self.root/'reviews').mkdir()
        review = self.root/'reviews/review.json'; review.write_text('old review')
        optional = self.root/'reviews/optional.json'
        inputs = content_cache.hashes(self.root, ['src/a.c'])
        def producer():
            observe(optional)
            return review.read_text() + (optional.read_text() if optional.exists() else '')
        cache = RecipeCache(self.root, inputs, {})
        self.assertEqual(cache.memo('review', producer), 'old review')
        saved = dict(guard=cache.guard, records=cache.records)
        review.write_text('new review')
        cache = RecipeCache(self.root, inputs, {}, saved)
        self.assertEqual(cache.memo('review', producer), 'new review')
        self.assertEqual(cache.misses, 1)
        saved = dict(guard=cache.guard, records=cache.records)
        optional.write_text('new optional input')
        cache = RecipeCache(self.root, inputs, {}, saved)
        self.assertEqual(cache.memo('review', producer), 'new reviewnew optional input')
        self.assertEqual(cache.misses, 1)

    def test_undeclared_input_changed_after_record_is_rejected(self):
        (self.root/'reviews').mkdir()
        review = self.root/'reviews/input.json'; review.write_text('first')
        cache = RecipeCache(self.root, {}, {})
        cache.memo('review', lambda: review.read_text())
        self.assertTrue(cache.extra_unchanged())
        review.write_text('second')
        self.assertFalse(cache.extra_unchanged())

    def test_warm_fast_path_checks_undeclared_review_inputs(self):
        (self.root/'reviews').mkdir()
        review = self.root/'reviews/input.json'; review.write_text('first')
        original = self.produce
        def producer():
            original()
            value = B.checkpoint('review', lambda: review.read_text())
            B.put(self.state/'review.json', value)
        with patch.object(self, 'produce', side_effect=producer):
            self.generate(); self.calls.clear()
            st = review.stat(); review.write_text('second')
            os.utime(review, ns=(st.st_atime_ns, st.st_mtime_ns))
            self.generate()
            self.assertEqual(self.calls, [])
            self.assertEqual(json.loads((self.state/'review.json').read_text()), 'second')
            self.assert_full_equal()

    def test_cold_discovered_inputs_do_not_force_next_source_edit_full(self):
        (self.root/'vendor').mkdir()
        (self.root/'vendor/compiler').write_text('pinned compiler')
        original = self.produce
        def producer():
            original()
            B.put(self.state/'index.json', dict(inputs=['config/selection.json', 'vendor/compiler']))
        with patch.object(self, 'produce', side_effect=producer):
            self.generate(); self.calls.clear()
            self.write('src/a.c', '#include "shared.h"\nint changed;\n')
            self.generate()
            self.assertEqual(self.calls, ['a'])
            self.assert_full_equal()

    def test_new_header_during_generation_cannot_publish_receipt(self):
        self.generate()
        marker = (self.state/'configure.json').read_bytes()
        original = self.produce
        def producer():
            original()
            self.write('include/new_shadow.h', 'int late_header;\n')
        self.write('src/a.c', 'int changed;\n')
        with patch.object(self, 'produce', side_effect=producer):
            with self.assertRaisesRegex(ValueError, 'inventory changed during generation'):
                self.generate()
        self.assertEqual((self.state/'configure.json').read_bytes(), marker)

    def test_shared_recipe_codec_preserves_binding_types_and_image_order(self):
        value = dict(spec=dict(live=dict(base_names=['bank_a', 'bank_b'])),
                     plan=dict(rebind=dict(bindings={2:4, 100:8})),
                     artifacts={'build/.state/evidence/unit.txt':'bank_a\nbank_b\n'})
        images = dict(images=[['z', dict(units=[dict(rebind=dict(bindings={2:4,100:8}))])],
                              ['a', dict(units=[])]])
        cache = RecipeCache(self.root, {}, {})
        cache.records = {'row:a':dict(inputs={},value=value), 'row:b':dict(inputs={},value=value),
                         'images:layout':dict(inputs={},value=images)}
        path = self.state/'codec.gz'; path.write_bytes(cache.blob())
        decoded = load(path)
        self.assertEqual(decoded['records']['row:a']['value'], value)
        self.assertEqual(decoded['records']['row:b']['value'], value)
        self.assertEqual(decoded['records']['images:layout']['value'], images)
        self.assertEqual(json.dumps(decoded['records']['row:a']['value'], sort_keys=True),
                         json.dumps(value, sort_keys=True))


class InputSnapshotTests(unittest.TestCase):
    def test_reuses_only_within_invocation_and_rereads_same_mtime_edit(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td); p = root/'input'; p.write_bytes(b'old')
            snapshot = content_cache.Snapshot(root)
            import hashlib
            with patch.object(hashlib, 'file_digest', wraps=hashlib.file_digest) as reads:
                first = snapshot.hashes(['input'])
                self.assertEqual(snapshot.hashes(['input']), first)
                self.assertEqual(reads.call_count, 1)
                st = p.stat(); p.write_bytes(b'new')
                os.utime(p, ns=(st.st_atime_ns, st.st_mtime_ns))
                self.assertNotEqual(snapshot.hashes(['input']), first)
                self.assertEqual(reads.call_count, 2)
                content_cache.Snapshot(root).hashes(['input'])
                self.assertEqual(reads.call_count, 3)

    def test_input_changed_while_reading_is_rejected(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td); p = root/'input'; p.write_bytes(b'old')
            import hashlib
            original = hashlib.file_digest
            def racing_read(*args):
                value = original(*args); p.write_bytes(b'new'); return value
            with patch.object(hashlib, 'file_digest', side_effect=racing_read):
                with self.assertRaisesRegex(ValueError, 'changed while hashing'):
                    content_cache.Snapshot(root).hashes(['input'])


class ScopedBootstrapTests(unittest.TestCase):
    def test_source_read_set_contains_canonical_symlink_target(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            for d in ('src', 'config/overlays'):
                (root/d).mkdir(parents=True, exist_ok=True)
            (root/'src/review.c').write_text('int storage;')
            (root/'src/alias.c').symlink_to(root/'src/review.c')
            (root/'config/overlays/modules.json').write_text(json.dumps(dict(modules=[dict(review_inputs=['src/alias.c'])])))
            (root/'config/slus_modules.json').write_text('{"modules":[]}')
            with patch.object(B, 'ROOT', root):
                names = B.bootstrap_source_inputs()
            self.assertIn('src/alias.c', names)
            self.assertIn('src/review.c', names)

    def test_source_body_edits_reuse_views_but_authority_and_file_set_edits_do_not(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td); state = root/'build/.state'
            for d in ('src', 'config', 'build_slus/build', 'build/.state'):
                (root/d).mkdir(parents=True, exist_ok=True)
            ordinary = root/'src/a.c'; ordinary.write_text('int a;')
            sensitive = root/'src/review.c'; sensitive.write_text('int reviewed;')
            (root/'config/authority.json').write_text('{}')
            calls = []
            def views():
                calls.append(1)
                (root/'build_slus/build.ninja').write_text('constant recipes')
                (root/'build_slus/build/slus_006.14.ld').write_text('constant layout')
            with patch.object(B, 'ROOT', root), patch.object(B, 'STATE', state), \
                 patch.object(B, '_bootstrap', side_effect=views), \
                 patch.object(B, 'bootstrap_source_inputs', return_value=['src/review.c']), \
                 contextlib.redirect_stdout(io.StringIO()):
                B.bootstrap()
                ordinary.write_text('int changed;')
                B.bootstrap(); self.assertEqual(len(calls), 1)
                # A manifest-named source is read only by the module loader's validation, which configure
                # repeats with the source bound: its body edits leave the views as they are too.
                st = sensitive.stat(); sensitive.write_text('int changed_review;')
                os.utime(sensitive, ns=(st.st_atime_ns, st.st_mtime_ns))
                B.bootstrap(); self.assertEqual(len(calls), 1)
                (root/'config/authority.json').write_text('{"changed":true}')
                B.bootstrap(); self.assertEqual(len(calls), 2)
                (root/'src/new.h').write_text('int new;')
                B.bootstrap(); self.assertEqual(len(calls), 3)
                ordinary.write_text('int again;')
                (root/'build_slus/build.ninja').write_text('corrupt output')
                B.bootstrap(); self.assertEqual(len(calls), 4)

    def test_file_set_edits_below_projected_entries_reuse_views(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td); state = root/'build/.state'
            for d in ('src/town/event', 'include/town', 'config', 'ledger', 'build_slus/build', 'build/.state'):
                (root/d).mkdir(parents=True, exist_ok=True)
            (root/'src/town/event/a.c').write_text('int a;')
            (root/'src/town/f.c').write_text('int f;')
            (root/'include/town/x.h').write_text('int x;')
            (root/'ledger/tu_layout.jsonl').write_text(json.dumps(dict(old='src/town/old.c', new='src/town/event/moved.c')) + '\n')
            calls = []
            def views():
                calls.append(1)
                (root/'build_slus/build.ninja').write_text('constant recipes')
                (root/'build_slus/build/slus_006.14.ld').write_text('constant layout')
            with patch.object(B, 'ROOT', root), patch.object(B, 'STATE', state), \
                 patch.object(B, '_bootstrap', side_effect=views), \
                 patch.object(B, 'bootstrap_source_inputs', return_value=['src/town/event/review.c']), \
                 contextlib.redirect_stdout(io.StringIO()):
                B.bootstrap(); self.assertEqual(len(calls), 1)
                for edit in (lambda: (root/'src/town/event/new.c').write_text('int n;'),        # below a projected dir
                             lambda: (root/'src/town/event/new.c').rename(root/'src/town/event/renamed.c'),
                             lambda: (root/'include/town/y.h').write_text('int y;'),           # include/: one link
                             lambda: (root/'include/town/x.h').unlink(),
                             lambda: (root/'src/town/event/renamed.c').unlink()):
                    edit()
                    B.bootstrap(); self.assertEqual(len(calls), 1)
                expected = 1
                for edit in (lambda: (root/'src/town/g.c').write_text('int g;'),               # a projected entry
                             lambda: (root/'src/town/g.c').unlink(),
                             lambda: ((root/'src/town/fresh').mkdir(), (root/'src/town/fresh/a.c').write_text('')),
                             lambda: (root/'src/town/event/review.c').write_text('int r;'),    # a manifest source
                             lambda: (root/'src/town/event/moved.c').write_text('int m;')):    # a TU move target
                    edit()
                    B.bootstrap(); expected += 1; self.assertEqual(len(calls), expected)


class StructuralGuardTests(unittest.TestCase):
    """Source-derived fields of the link graph and layout_inline do not invalidate unrelated checkpoints."""
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        for d in ('src', 'config/link_graph', 'ledger'):
            (self.root/d).mkdir(parents=True, exist_ok=True)
        (self.root/'src/a.c').write_text('int a;\n')
        (self.root/'src/b.c').write_text('int b;\n')
        self.tus = dict(id='town/a', source='src/a.c', source_sha256='0'*64, recipe_witness=dict(cfg='x'))
        self.inline = dict(tu_old='src/old.c', tu_new='src/a.c', member='src/m.c', member_id='town/m',
                           manifest_key='k', order=0, offset=0, source_sha256='1'*64, bytes=3, inlined_bytes=3,
                           original_includes=[])
        self.write_tables()
        self.context = dict(schema=1, root=str(self.root))

    def write_tables(self):
        (self.root/'config/link_graph/tus.000.jsonl').write_text(json.dumps(self.tus) + '\n')
        (self.root/'ledger/layout_inline.jsonl').write_text(json.dumps(self.inline) + '\n')
        (self.root/'config/link_graph/graph.json').write_text(json.dumps(dict(
            tables=dict(tus=[dict(path='tus.000.jsonl', records=1, sha256=B.sha(
                (self.root/'config/link_graph/tus.000.jsonl').read_bytes()))]),
            inputs={'ledger/layout_inline.jsonl': B.sha((self.root/'ledger/layout_inline.jsonl').read_bytes())})))

    def run_cache(self, saved=None):
        names = ['src/a.c', 'src/b.c', 'config/link_graph/tus.000.jsonl', 'config/link_graph/graph.json',
                 'ledger/layout_inline.jsonl']
        cache = RecipeCache(self.root, content_cache.hashes(self.root, names), self.context, saved)
        graph = sorted(n for n in names if n.startswith('config/link_graph/'))
        values = dict(graph=cache.memo('graph', lambda: (self.root/'config/link_graph/tus.000.jsonl').read_text(),
                                       bind=graph),
                      a=cache.memo('a', lambda: (self.root/'src/a.c').read_text()),
                      b=cache.memo('b', lambda: (self.root/'src/b.c').read_text()))
        return cache, values, dict(guard=cache.guard, records=cache.records)

    def test_source_witness_edit_keeps_records_and_rebinds_graph(self):
        _, _, saved = self.run_cache()
        self.tus['source_sha256'] = '2'*64
        self.write_tables()
        cache, values, saved = self.run_cache(saved)
        self.assertEqual((cache.hits, cache.misses), (2, 1))
        self.assertIn('2'*64, values['graph'])
        self.tus['source'] = 'src/b.c'  # a row-TU rename: only the graph checkpoint (bound to the files) reruns
        self.write_tables()
        cache, values, saved = self.run_cache(saved)
        self.assertEqual((cache.hits, cache.misses), (2, 1))
        self.assertIn('src/b.c', values['graph'])
        self.tus['recipe_witness'] = dict(cfg='y')
        self.write_tables()
        cache, _, _ = self.run_cache(saved)
        self.assertEqual((cache.hits, cache.misses), (2, 1))

    def test_inline_extent_edit_rebinds_only_readers_of_its_tu(self):
        _, _, saved = self.run_cache()
        self.inline['offset'] = 1
        self.inline['original_includes'] = ['common.h']
        self.write_tables()
        cache, _, saved = self.run_cache(saved)
        # graph (its manifest's layout_inline digest changed) and the reader of src/a.c regenerate; the reader of
        # src/b.c is reused.
        self.assertEqual((cache.hits, cache.misses), (1, 2))
        self.assertIs(cache.records['b'], saved['records']['b'])
        self.inline['order'] = 1
        self.write_tables()
        cache, _, _ = self.run_cache(saved)
        self.assertEqual((cache.hits, cache.misses), (0, 3))

    def test_name_table_edit_rebinds_only_checkpoints_that_read_it(self):
        names = self.root/'config/names.tsv'; names.write_text('town\tfunc_1\tone\n')
        inputs = lambda: content_cache.hashes(self.root, ['src/a.c', 'config/names.tsv'])
        def run(saved=None):
            cache = RecipeCache(self.root, inputs(), self.context, saved)
            values = (cache.memo('reader', lambda: names.read_text()), cache.memo('a', lambda: (self.root/'src/a.c').read_text()))
            return cache, values, dict(guard=cache.guard, records=cache.records)
        _, _, saved = run()
        names.write_text('town\tfunc_1\tone\ntown\tfunc_2\ttwo\n')
        cache, values, _ = run(saved)
        self.assertEqual((cache.hits, cache.misses), (1, 1))
        self.assertIn('two', values[0])

    def test_unread_ledgers_are_not_inputs_and_may_not_be_opened(self):
        (self.root/'ledger/unions.jsonl').write_text('{}\n')
        (self.root/'ledger/rows.jsonl').write_text('')
        with patch.object(B, 'ROOT', self.root):
            names = B.configure_inputs()
            self.assertNotIn('ledger/unions.jsonl', names)
            self.assertIn('ledger/layout_inline.jsonl', names)
            with B.unread_inputs_enforced():
                with self.assertRaises(ValueError):
                    (self.root/'ledger/unions.jsonl').read_text()
                (self.root/'ledger/rows.jsonl').read_text()
            (self.root/'ledger/unions.jsonl').read_text()

    def test_only_configure_ledgers_are_inputs_and_others_may_not_be_opened(self):
        """A review ledger outside CONFIGURE_LEDGERS (here a clone or identity ledger) is not an input."""
        for name in ('ledger/clone_sources.jsonl', 'ledger/prototype_identities.jsonl', 'ledger/rows.jsonl',
                     'ledger/splits/town.jsonl', 'ledger/modules/overlay_k.json', 'ledger/cache/gate_history.jsonl'):
            (self.root/name).parent.mkdir(parents=True, exist_ok=True)
            (self.root/name).write_text('{}\n')
        with patch.object(B, 'ROOT', self.root):
            names = B.configure_inputs(['ledger/clone_sources.jsonl', 'ledger/splits/town.jsonl'])
            self.assertFalse({'ledger/clone_sources.jsonl', 'ledger/prototype_identities.jsonl',
                              'ledger/cache/gate_history.jsonl'} & names)
            self.assertLessEqual({'ledger/rows.jsonl', 'ledger/splits/town.jsonl', 'ledger/modules/overlay_k.json'},
                                 names)
            child = [sys.executable, '-c', 'import sys; open(sys.argv[1]).read()']
            with B.unread_inputs_enforced():
                for name in ('ledger/clone_sources.jsonl', 'ledger/prototype_identities.jsonl'):
                    with self.assertRaises(ValueError):
                        (self.root/name).read_text()
                    failed = subprocess.run(child + [str(self.root/name)], capture_output=True, text=True)
                    self.assertNotEqual(failed.returncode, 0, name)
                # a recorded listing opens a configure directory itself
                for name in ('ledger/splits', 'ledger/cache'):
                    with self.assertRaises(IsADirectoryError):
                        (self.root/name).read_bytes()
                    self.assertFalse(B.unread_ledger(name))
                self.assertTrue(B.unread_ledger('ledger/pin_runs'))
                for name in ('ledger/rows.jsonl', 'ledger/splits/town.jsonl', 'ledger/modules/overlay_k.json',
                             'ledger/cache/gate_history.jsonl'):
                    (self.root/name).read_text()
                    fine = subprocess.run(child + [str(self.root/name)], capture_output=True, text=True)
                    self.assertEqual(fine.returncode, 0, fine.stderr)

    def test_the_recipe_trades_are_refused_to_a_configure(self):
        """The trades are read by the ledger and lint tools; a build tool that opens them has to be listed first."""
        name = 'ledger/recipe_trades.jsonl'
        (self.root/'ledger').mkdir(exist_ok=True)
        (self.root/name).write_text('{}\n')
        child = [sys.executable, '-c', 'import sys; open(sys.argv[1]).read()', str(self.root/name)]
        with patch.object(B, 'ROOT', self.root):
            self.assertNotIn(name, B.configure_inputs([name]))
            with B.unread_inputs_enforced():
                with self.assertRaisesRegex(ValueError, 'CONFIGURE_LEDGERS'):
                    (self.root/name).read_text()
                failed = subprocess.run(child, capture_output=True, text=True)
            self.assertNotEqual(failed.returncode, 0)
            self.assertIn('CONFIGURE_LEDGERS', failed.stderr)

    def test_unread_ledgers_may_not_be_opened_by_python_subprocesses(self):
        (self.root/'ledger/unions.jsonl').write_text('{}\n')
        (self.root/'ledger/rows.jsonl').write_text('')
        child = [sys.executable, '-c', 'import sys; open(sys.argv[1]).read()']
        with patch.object(B, 'ROOT', self.root):
            with B.unread_inputs_enforced():
                failed = subprocess.run(child + [str(self.root/'ledger/unions.jsonl')], capture_output=True, text=True)
                self.assertNotEqual(failed.returncode, 0)
                self.assertIn('CONFIGURE_LEDGERS', failed.stderr)
                fine = subprocess.run(child + [str(self.root/'ledger/rows.jsonl')], capture_output=True, text=True)
                self.assertEqual(fine.returncode, 0, fine.stderr)
            self.assertNotIn('MKBUILD_UNREAD_ROOT', os.environ)
            after = subprocess.run(child + [str(self.root/'ledger/unions.jsonl')], capture_output=True, text=True)
            self.assertEqual(after.returncode, 0, after.stderr)

    def test_bootstrap_views_survive_source_derived_and_unread_edits(self):
        state = self.root/'build/.state'
        (self.root/'build_slus/build').mkdir(parents=True)
        (self.root/'ledger/unions.jsonl').write_text('{}\n')
        calls = []
        def views():
            calls.append(1)
            (self.root/'build_slus/build.ninja').write_text('constant recipes')
            (self.root/'build_slus/build/slus_006.14.ld').write_text('constant layout')
        with patch.object(B, 'ROOT', self.root), patch.object(B, 'STATE', state), \
             patch.object(B, '_bootstrap', side_effect=views), \
             patch.object(B, 'bootstrap_source_inputs', return_value=[]), \
             contextlib.redirect_stdout(io.StringIO()):
            B.bootstrap(); self.assertEqual(len(calls), 1)
            self.tus['source_sha256'] = '3'*64; self.inline['offset'] = 7; self.write_tables()
            (self.root/'ledger/unions.jsonl').write_text('{"changed": true}\n')
            B.bootstrap(); self.assertEqual(len(calls), 1)
            self.inline['tu_new'] = 'src/b.c'; self.write_tables()
            B.bootstrap(); self.assertEqual(len(calls), 2)
            # a TU source path follows the row layout (whose content bootstrap binds); the graph's own copy is not
            # read by bootstrap
            self.tus['source'] = 'src/b.c'; self.write_tables()
            B.bootstrap(); self.assertEqual(len(calls), 2)
            self.tus['recipe_witness'] = dict(cfg='z'); self.write_tables()
            B.bootstrap(); self.assertEqual(len(calls), 3)


class ViewLinkBindingTests(unittest.TestCase):
    """Derived per-entry view links leave the guard context; each record binds the ones it resolved through."""
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        for d in ('src/c/feat', 'build_ovl/layout_flat/c', 'build_ovl/overlays/c'):
            (self.root/d).mkdir(parents=True, exist_ok=True)
        (self.root/'src/c/feat/a.c').write_text('int a;\n')
        (self.root/'src/c/feat/b.c').write_text('int b;\n')
        self.flat = self.root/'build_ovl/layout_flat/c'
        for n in ('a', 'b'):
            (self.flat/(n+'.c')).symlink_to(self.root/'src/c/feat'/(n+'.c'))
        (self.flat/'feat').symlink_to(self.root/'src/c/feat')  # a directory entry of src/c/
        (self.root/'build_ovl/overlays/c/first_pass_matched').symlink_to(self.flat)  # relative view of the flat dir
        self.matched = self.root/'build_ovl/overlays/c/first_pass_matched'

    def cache(self, saved=None):
        return RecipeCache(self.root, {}, dict(schema=1, root=str(self.root)), saved)

    def saved(self, cache):
        return dict(guard=cache.guard, records=cache.records)

    def test_read_binds_the_link_not_the_flat_listing(self):
        first = self.cache()
        first.memo('row:a', lambda: (self.matched/'a.c').read_text())
        inputs = first.records['row:a']['inputs']
        self.assertEqual(inputs['build_ovl/layout_flat/c/a.c'], 'link:<root>/src/c/feat/a.c')
        self.assertIn('src/c/feat/a.c', inputs)
        self.assertIn('src/c/feat', inputs)  # the target's own directory listing
        self.assertNotIn('build_ovl/layout_flat/c', inputs)
        (self.flat/'new.c').symlink_to(self.root/'src/c/feat/a.c')  # a new flat entry: the record holds
        second = self.cache(self.saved(first))
        self.assertEqual(second.memo('row:a', lambda: self.fail('regenerated')), 'int a;\n')
        (self.root/'src/c/other').mkdir()
        (self.root/'src/c/other/a.c').write_text('int a;\n')  # same bytes, different file: still a move
        (self.flat/'a.c').unlink(); (self.flat/'a.c').symlink_to(self.root/'src/c/other/a.c')
        third = self.cache(self.saved(first))
        third.memo('row:a', lambda: (self.matched/'a.c').read_text())
        self.assertEqual((third.hits, third.misses), (0, 1))

    def test_read_through_a_flat_directory_entry_binds_that_link(self):
        first = self.cache()
        first.memo('row:b', lambda: (self.flat/'feat/b.c').read_text())
        self.assertEqual(first.records['row:b']['inputs']['build_ovl/layout_flat/c/feat'], 'link:<root>/src/c/feat')
        (self.flat/'feat').unlink(); (self.flat/'feat').symlink_to(self.root/'src/c')
        (self.root/'src/c/b.c').write_text('int b;\n')
        second = self.cache(self.saved(first))
        second.memo('row:b', lambda: (self.flat/'feat/b.c').read_text())
        self.assertEqual(second.misses, 1)

    def test_declared_dependencies_named_through_a_view_bind_its_links(self):
        first = self.cache()
        first.memo('closure:a', lambda: ['a.c'], lambda found: [self.matched/n for n in found])
        inputs = first.records['closure:a']['inputs']
        self.assertEqual(sorted(inputs), ['build_ovl/layout_flat/c/a.c', 'src/c/feat/a.c'])
        (self.flat/'a.c').unlink(); (self.flat/'a.c').symlink_to(self.root/'src/c/feat/b.c')
        second = self.cache(self.saved(first))
        second.memo('closure:a', lambda: ['a.c'], lambda found: [self.matched/n for n in found])
        self.assertEqual(second.misses, 1)

    def test_listing_the_flat_directory_keeps_its_listing(self):
        first = self.cache()
        first.memo('matches:c', lambda: sorted(os.listdir(self.matched)))
        self.assertIn('build_ovl/layout_flat/c', first.records['matches:c']['inputs'])
        (self.flat/'new.c').symlink_to(self.root/'src/c/feat/a.c')
        second = self.cache(self.saved(first))
        self.assertIn('new.c', second.memo('matches:c', lambda: sorted(os.listdir(self.matched))))
        self.assertEqual(second.misses, 1)

    def test_guard_context_leaves_out_derived_view_links(self):
        from tools.build.recipe_cache import guard_links, is_view_link
        links = {'build_ovl/layout_flat/c/a.c': '/r/src/c/a.c', 'build_slus/src/x.c': '/r/build_slus/layout_flat/slus/x.c',
                 'build_ovl/overlays/c/first_pass_matched': '/r/build_ovl/layout_flat/c', 'build_slus/src': '/r/x',
                 'build_ovl/src': '/r/src'}
        self.assertEqual(sorted(guard_links(links)), ['build_ovl/overlays/c/first_pass_matched', 'build_ovl/src',
                                                      'build_slus/src'])
        self.assertFalse(is_view_link('build_ovl/layout_flat/c'))
        self.assertEqual(RecipeCache.hash_at(self.root, 'build_ovl/layout_flat/c/a.c'), 'link:<root>/src/c/feat/a.c')
        self.assertIsNone(RecipeCache.hash_at(self.root, 'build_ovl/layout_flat/c/missing.c'))


class UnboundReadRefusalTests(unittest.TestCase):
    """A checkpoint that consumes a guard-excluded part of a structural input without its binding fails loudly."""
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        for d in ('src', 'config/link_graph', 'ledger'):
            (self.root/d).mkdir(parents=True, exist_ok=True)
        (self.root/'src/a.c').write_text('int a;\n')
        (self.root/'config/link_graph/graph.json').write_text('{}')
        (self.root/'config/names.tsv').write_text('dungeon\tfunc_1\tone\n')
        (self.root/'ledger/layout_inline.jsonl').write_text('')
        names = ['src/a.c', 'config/link_graph/graph.json', 'config/names.tsv', 'ledger/layout_inline.jsonl']
        self.cache = RecipeCache(self.root, content_cache.hashes(self.root, names), {})

    def test_link_graph_read_outside_its_bound_checkpoint_fails(self):
        graph = self.root/'config/link_graph/graph.json'
        self.assertEqual(self.cache.memo('graph', graph.read_text, bind=['config/link_graph/graph.json']), '{}')
        with self.assertRaisesRegex(ValueError, 'without binding it'):
            self.cache.memo('row:x', graph.read_text)

    def test_inline_fields_used_without_the_tu_fail(self):
        import gate_read_cache as R
        def reads_tu():
            R.uses('ledger/layout_inline.jsonl', self.root/'src/a.c')
            return (self.root/'src/a.c').read_text()
        self.assertEqual(self.cache.memo('row:a', reads_tu), 'int a;\n')
        self.assertIn('src/a.c', self.cache.records['row:a']['inputs'])
        with self.assertRaisesRegex(ValueError, 'without reading that TU'):
            self.cache.memo('row:b', lambda: R.uses('ledger/layout_inline.jsonl', self.root/'src/a.c'))

    def test_process_memo_consumers_bind_the_name_table(self):
        import overlay_native_allocations as Z
        Z._source_aliases.cache_clear()
        first = self.cache.memo('module:a', lambda: Z.source_symbol_pattern('func_1', self.root))
        second = self.cache.memo('module:b', lambda: Z.source_symbol_pattern('func_1', self.root))
        self.assertEqual(first, second)
        for key in ('module:a', 'module:b'):  # the second reader hit the process memo and still binds the table
            self.assertIn('config/names.tsv', self.cache.records[key]['inputs'])


@unittest.skipUnless(os.environ.get('AZURE_MAKE_SCOPED_EQUIVALENCE') == '1',
                     'opt-in production full-enumeration comparison')
class ProductionEqualityTests(unittest.TestCase):
    def test_current_projection_is_byte_identical_to_full_regeneration(self):
        root = Path(__file__).resolve().parents[2]
        env = dict(os.environ)
        # The opt-in test selector is not a production configuration input.
        # Passing it through would invalidate the scoped result before testing it.
        env.pop('AZURE_MAKE_SCOPED_EQUIVALENCE', None)
        subprocess.run(['python3', 'tools/build/mkbuild.py', 'generate'], cwd=root, env=env, check=True)
        marker = json.loads((root/'build/.state/configure.json').read_text())
        expected = {n: d for n, d in marker['outputs'].items()
                    if n != 'build/.state/configure-cache.json.gz'}
        subprocess.run(['python3', 'tools/build/mkbuild.py', 'generate', 'full'], cwd=root, env=env, check=True)
        after = json.loads((root/'build/.state/configure.json').read_text())
        actual = {n: d for n, d in after['outputs'].items()
                  if n != 'build/.state/configure-cache.json.gz'}
        self.assertEqual(expected, actual)
        self.assertEqual(expected, content_cache.hashes(root, expected))


if __name__ == '__main__':
    unittest.main()
