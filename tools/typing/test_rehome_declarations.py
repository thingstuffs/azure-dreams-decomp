from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
from rehome_declarations import (Sweep, feature_externs, feature_prototypes, local_extern_copies, model,
                                 prototype_moves, record_splits, resident_import_prototypes, split_externs)


class ReviewedPrototypeHomesTest(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        self.assignment = {'symbol': 'lookup', 'file': 'include/bridge.h', 'home': 'include/feature.h'}
        self.write('include/feature.h', 'int lookup(int index);\n')
        self.write('include/bridge.h', 'extern int lookup(int);\n')
        self.write('src/read.c', '#include "bridge.h"\nint read(void) { return lookup(1); }\n')
        self.write('src/keep.c', '#include "bridge.h"\nint keep(void) { return 1; }\n')

    def write(self, name, contents):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(contents)

    def apply(self):
        return dict(prototype_moves(model.Corpus(self.root), [self.assignment]).render())

    def test_routes_only_affected_callers_to_the_owner(self):
        changes = self.apply()
        self.assertEqual(changes['include/bridge.h'], '')
        self.assertEqual(changes['src/read.c'].splitlines()[0], '#include "feature.h"')
        self.assertNotIn('src/keep.c', changes)
        for path, content in changes.items():
            self.write(path, content)
        self.assertEqual(self.apply(), {})

    def test_keeps_multiline_owner_visible_after_removing_the_copy(self):
        self.write('include/feature.h', 'int lookup(\n    int index\n);\n')
        changed = self.apply()
        self.assertEqual(changed['include/bridge.h'], '')
        self.assertIn('#include "feature.h"', changed['src/read.c'])
        self.assertNotIn('include/feature.h', changed)

    def test_refuses_to_remove_a_different_contract(self):
        self.write('include/bridge.h', 'int lookup(short);\n')
        with self.assertRaisesRegex(ValueError, 'prototype contract differs'):
            self.apply()

    def test_reviewed_guard_can_follow_unconditional_includes(self):
        prefix = '#include "common.h"\n#ifndef BRIDGE_H\n#define BRIDGE_H\n'
        self.write('include/common.h', '')
        self.write('include/bridge.h', prefix + 'extern int lookup(int);\n#endif\n')
        changed = self.apply()
        self.assertEqual(changed['include/bridge.h'], prefix + '#endif\n')
        self.assertTrue(changed['src/read.c'].startswith('#include "feature.h"\n'))
        self.write('include/bridge.h', prefix + '#ifdef OPTIONAL\nextern int lookup(int);\n#endif\n#endif\n')
        with self.assertRaisesRegex(ValueError, 'unsupported declaration anchor'):
            self.apply()

    def test_feature_prototypes_connect_more_than_one_definition(self):
        self.write('include/bridge.h', '#ifndef BRIDGE_H\n#define BRIDGE_H\n'
                                      'int lookup(int);\n\n\nint select_slot(int);\n#endif\n')
        self.write('src/lookup.c', 'int lookup(int x) { return x; }\n')
        self.write('src/select.c', 'int select_slot(int x) { return x; }\n')
        rows = [{'symbol': name, 'file': 'include/bridge.h'} for name in ('lookup', 'select_slot')]
        home = 'include/slots.h'
        changes = feature_prototypes(model.Corpus(self.root), rows, home,
                                     ['src/lookup.c', 'src/select.c'], [])
        changed = dict(changes.render())
        self.assertEqual(changed['include/bridge.h'], '#ifndef BRIDGE_H\n#define BRIDGE_H\n'
                                                     '#include "slots.h"\n#endif\n')
        self.assertIn('int lookup(int);\nint select_slot(int);', changed[home])
        for path in ('src/lookup.c', 'src/select.c'):
            self.assertTrue(changed[path].startswith('#include "slots.h"\n'))

    def test_resident_import_consolidates_only_reviewed_visible_copies(self):
        home = 'include/sdk/events.h'
        source_paths = ['src/first.c', 'src/second.c']
        contract = 'extern int close_slot(int slot);'
        self.write('config/slus_006.14.symbols.txt', 'close_slot = 0x80010000; // type:func\n')
        self.write(home, '#ifndef SDK_EVENTS_H\n#define SDK_EVENTS_H\n\n#endif\n')
        for path in source_paths:
            self.write(path, f'#include "sdk/events.h"\n{contract}\n')
        rows = [dict(symbol='close_slot', home=home, file=path, declaration=contract) for path in source_paths]

        def apply():
            return dict(resident_import_prototypes(Sweep(self.root, 'prototype-redundant', {}), rows).render())

        self.write(source_paths[1], contract + '\n')
        with self.assertRaisesRegex(ValueError, 'SDK declaration is unavailable'):
            apply()
        rows[1]['connect'] = 'yes'
        self.assertEqual(apply()[source_paths[1]], '#include "sdk/events.h"\n')
        self.write(source_paths[1], '#include "sdk/events.h"\nextern int close_slot(short slot);\n')
        with self.assertRaisesRegex(ValueError, 'equivalent complete import declarations'):
            apply()
        self.write(source_paths[1], f'#include "sdk/events.h"\n{contract}\n')
        changed = apply()
        self.assertIn('int close_slot(int slot);', changed[home])
        for path in source_paths:
            self.assertEqual(changed[path], '#include "sdk/events.h"\n')
        for path, content in changed.items():
            self.write(path, content)
        self.assertEqual(apply(), {})

    def test_removes_an_exact_local_extern_through_the_owning_header(self):
        home = 'include/cache/entries.h'
        path = 'src/cache/total.c'
        contract = 'extern CacheEntry cache_entries[];'
        self.write(home, '#ifndef CACHE_ENTRIES_H\n#define CACHE_ENTRIES_H\n'
                         'typedef struct { int size; } CacheEntry;\n' + contract + '\n#endif\n')
        self.write('src/other_cache.c', 'extern unsigned cache_entries[];\n')
        self.write('include/cache/install.h', '#include "cache/entries.h"\n')
        prefix = '#include "cache/install.h"\n'
        reader = 'int total(void) { return cache_entries[0].size; }\n'
        row = dict(symbol='cache_entries', home=home, file=path, declaration=contract)

        def apply():
            return dict(local_extern_copies(Sweep(self.root, 'data', {}), [row]).render())

        self.write(path, prefix + contract + '\n' + reader)
        self.assertEqual(apply(), {path: prefix + reader})
        self.write(path, prefix + reader)
        self.assertEqual(apply(), {})

        self.write(path, prefix + 'extern CacheEntry cache_entries[1];\n' + reader)
        with self.assertRaisesRegex(ValueError, 'declaration changed'):
            apply()
        self.write(path, contract + '\n' + prefix + reader)
        with self.assertRaisesRegex(ValueError, 'unavailable at a reference'):
            apply()

    def test_splits_only_the_reviewed_compound_extern(self):
        path = 'src/read.c'
        declaration = 'extern const int *first, second[4];'
        self.write(path, declaration + '\nint read(void) { return *first + second[0]; }\n')
        rows = [{'symbol': 'first', 'file': path, 'declaration': declaration}]
        changed = dict(split_externs(model.Corpus(self.root), rows).render())
        self.assertEqual(changed[path].splitlines()[:2], ['extern const int * first;', 'extern const int second[4];'])
        self.write(path, changed[path])
        self.assertEqual(dict(split_externs(model.Corpus(self.root), rows).render()), {})
        self.write(path, 'extern const int *first, second[5];\n')
        with self.assertRaisesRegex(ValueError, 'compound extern anchor changed'):
            split_externs(model.Corpus(self.root), rows)

    def test_extracts_exact_externs_and_keeps_old_headers_connected(self):
        self.write('include/common.h', 'typedef unsigned short u16;\n')
        old = ['include/a.h', 'include/b.h']
        home = 'include/video/pack_state.h'
        for path in old:
            self.write(path, '#include "common.h"\nextern u16 cursor;\nextern u16 generation;\n')
        rows = [dict(symbol=name, file=path, home=home, declaration=f'extern u16 {name};')
                for path in old for name in ('cursor', 'generation')]
        changes = feature_externs(Sweep(self.root, 'data', {}), rows)
        rendered = dict(changes.render())
        self.assertIn('extern u16 cursor;\nextern u16 generation;', rendered[home])
        for path in old:
            self.assertEqual(rendered[path], '#include "common.h"\n#include "video/pack_state.h"\n')
        for path, content in rendered.items():
            self.write(path, content)
        self.assertEqual(dict(feature_externs(Sweep(self.root, 'data', {}), rows).render()), {})

    def test_complete_array_home_replaces_two_source_copies_from_one_prefix(self):
        self.write('include/common.h', 'typedef int s32;\n')
        legacy, home, reader = 'include/a.h', 'include/entity/experience_data.h', 'src/levels.c'
        complete, incomplete = 'extern s32 thresholds[20];', 'extern s32 thresholds[];'
        self.write(legacy, f'#include "common.h"\n{complete}\n')
        self.write(reader, f'#include "common.h"\n{incomplete}\nint limit(void) {{ return thresholds[1]; }}\n'
                           f'{incomplete}\nint next_limit(void) {{ return thresholds[2]; }}\n')
        rows = [dict(symbol='thresholds', file=path, home=home, declaration=declaration)
                for path, declaration in ((legacy, complete), (reader, incomplete), (reader, incomplete))]
        with self.assertRaisesRegex(ValueError, 'extent or record body differs'):
            feature_externs(Sweep(self.root, 'data', {}), rows)

        def apply():
            return dict(feature_externs(Sweep(self.root, 'data', {}, complete_arrays=True), rows).render())

        changed = apply()
        self.assertIn(complete, changed[home])
        self.assertNotIn(incomplete, changed[reader])
        self.assertEqual(changed[reader].count('#include "entity/experience_data.h"'), 1)
        self.assertIn('#include "entity/experience_data.h"\nint limit', changed[reader])
        for path, content in changed.items():
            self.write(path, content)
        self.assertEqual(apply(), {})


    def test_routes_callers_after_removing_several_equivalent_header_copies(self):
        bridge = 'include/bridge.h'
        self.write(bridge, 'extern int lookup(int first);\nint lookup(s32 second);\n')
        self.write('src/macro.c', '#include "bridge.h"\n#define LOOKUP(x) lookup(x)\n')
        changes = self.apply()
        self.assertEqual(changes[bridge], '')
        self.assertTrue(changes['src/read.c'].startswith('#include "feature.h"\n'))
        self.assertTrue(changes['src/macro.c'].startswith('#include "feature.h"\n'))
        self.assertNotIn('src/keep.c', changes)
        self.write(bridge, 'extern int lookup(int first);\nint lookup(short second);\n')
        with self.assertRaisesRegex(ValueError, 'prototype contract differs'):
            self.apply()


class ReviewedRecordHomesTest(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        self.write('include/save.h', '#ifndef SAVE_H\n#define SAVE_H\n#endif\n')
        self.write('include/reset.h', '#ifndef RESET_H\n#define RESET_H\n#endif\n')
        self.write('include/reader.h', 'struct Copy *read_reset(void);\n')
        save = 'typedef struct Copy { char data[4]; } __attribute__((packed)) Copy;'
        reset = 'typedef struct Copy { int word; } __attribute__((packed)) Copy;'
        for feature, body in (('save', save), ('reset', reset)):
            self.write(f'src/{feature}.c', f'#include "{feature}.h"\n{body}\nCopy value;\n')
        self.rows = [
            dict(symbol='Copy', file='src/save.c', home='include/save.h', name='SaveCopy', definition=save),
            dict(symbol='Copy', file='src/reset.c', home='include/reset.h', name='ResetCopy', definition=reset),
            dict(symbol='Copy', file='include/reader.h', home='include/reset.h', name='ResetCopy', definition=''),
        ]

    def write(self, name, content):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content)

    def apply(self):
        return dict(record_splits(Sweep(self.root, 'records', {}), self.rows).render())

    def test_separates_packed_layouts_and_replays_tag_references(self):
        changed = self.apply()
        self.assertIn('struct SaveCopy { char data[4]; } __attribute__((packed)) SaveCopy;', changed['include/save.h'])
        self.assertIn('struct ResetCopy { int word; } __attribute__((packed)) ResetCopy;', changed['include/reset.h'])
        self.assertEqual(changed['include/reader.h'], 'struct ResetCopy *read_reset(void);\n')
        self.assertEqual(changed['src/save.c'], '#include "save.h"\nSaveCopy value;\n')
        for path, content in changed.items():
            self.write(path, content)
        self.assertEqual(self.apply(), {})

    def test_holds_an_unreviewed_use(self):
        self.write('src/consumer.c', 'Copy *pointer;\n')
        with self.assertRaisesRegex(ValueError, 'unreviewed reference to Copy'):
            self.apply()

    def test_rename_in_place_keeps_the_definition_before_its_local_and_source_uses(self):
        header, reader = 'include/route.h', 'src/route.c'
        definition = 'typedef struct Route { int offset; } Route;'
        self.write(header, f'#ifndef ROUTE_H\n#define ROUTE_H\n{definition}\nvoid take(Route *route);\n#endif\n')
        self.write(reader, '#include "route.h"\nvoid take(Route *route) { Route local = *route; }\n')
        rows = [
            dict(symbol='Route', file=header, home=header, name='OffsetRoute', definition=definition),
            dict(symbol='Route', file=reader, home=header, name='OffsetRoute', definition='', use='typedef'),
        ]

        def apply():
            return dict(record_splits(Sweep(self.root, 'records', {}), rows).render())

        changed = apply()
        self.assertIn('} OffsetRoute;\nvoid take(OffsetRoute *route);', changed[header])
        self.assertIn('void take(OffsetRoute *route) { OffsetRoute local', changed[reader])
        for path, content in changed.items():
            self.write(path, content)
        self.assertEqual(apply(), {})

    def test_packed_layout_can_use_a_header_seen_only_by_its_source(self):
        home = 'include/save/defaults.h'
        rows = [{**row, 'home': home} if row['name'] == 'SaveCopy' else row for row in self.rows]
        changes = record_splits(Sweep(self.root, 'records', {}), rows, [home])
        rendered = dict(changes.render())
        self.assertIn('struct SaveCopy { char data[4]; } __attribute__((packed)) SaveCopy;', rendered[home])
        self.assertTrue(rendered['src/save.c'].startswith('#include "save/defaults.h"\n'))
        self.assertNotIn('include/save.h', rendered)
        for path, content in rendered.items():
            self.write(path, content)
        self.assertEqual(dict(record_splits(Sweep(self.root, 'records', {}), rows, [home]).render()), {})




if __name__ == '__main__':
    unittest.main()
