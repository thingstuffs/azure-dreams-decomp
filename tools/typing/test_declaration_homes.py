import hashlib
import json
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
from declaration_homes import Sweep, projected_data_prefixes
from refresh_layout_inline import line_map


class DeclarationHomesTest(unittest.TestCase):
    def sweep(self, kind, files, leads=None, connect=False, publish=(), relocate=(), homes=(),
              complete_arrays=False, check_compat_imports=False, shared_data_types=False):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            for name, text in files.items():
                path = root / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(text)
            sweep = Sweep(root, kind, leads or {}, connect, publish, homes=homes, complete_arrays=complete_arrays,
                          check_compat_imports=check_compat_imports, shared_data_types=shared_data_types)
            if kind == 'data' and relocate:
                sweep.relocate_data(relocate)
            else:
                sweep.collect({row['symbol'] for row in relocate})
                sweep.relocate_records(relocate)
            return sweep.render(), sweep.open

    def test_removes_only_the_declaration_after_the_include(self):
        files = {
            'include/feature.h': 'int lookup(int index);\n',
            'src/feature/lookup.c': '#include "feature.h"\nint lookup(int index) { return index; }\n',
            'src/a.c': '#include "feature.h"\nextern int lookup(int);\n',
            'src/b.c': 'extern int lookup(int);\n#include "feature.h"\n',
        }
        changed, holds = self.sweep('prototypes', files)
        self.assertEqual(changed, {'src/a.c': '#include "feature.h"\n'})
        self.assertIn(('lookup', 'src/b.c', 'home not visible at declaration'), holds)

    def test_relocates_a_reviewed_extern_family_with_a_fixed_extent(self):
        home = 'include/audio/addresses.h'
        old = 'include/legacy.h'
        source = 'src/mode.c'
        files = {
            home: '#ifndef ADDRESSES_H\n#define ADDRESSES_H\nextern int current;\n#endif\n',
            old: '#ifndef LEGACY_H\n#define LEGACY_H\nextern int addresses[4];\n#endif\n',
            source: '#include "audio/addresses.h"\nextern int addresses[];\n'
                    'int read(int i) { return addresses[i]; }\n',
        }
        plan = [dict(symbol='addresses', file=path, home=home, declaration=text) for path, text in
                ((old, 'extern int addresses[4];'), (source, 'extern int addresses[];'))]
        changed, holds = self.sweep('data', files, relocate=plan, complete_arrays=True)
        self.assertEqual(holds, [])
        self.assertIn('extern int addresses[4];\n', changed[home])
        self.assertNotIn('extern int addresses', changed[source])
        self.assertIn('#include "audio/addresses.h"', changed[old])
        self.assertEqual(self.sweep('data', {**files, **changed}, relocate=plan, complete_arrays=True), ({}, []))

        incomplete = [{**row, 'publish': 'extern int addresses[];'} for row in plan]
        changed, holds = self.sweep('data', files, relocate=incomplete, complete_arrays=True)
        self.assertEqual(holds, [])
        self.assertIn('extern int addresses[];\n', changed[home])
        self.assertEqual(self.sweep('data', {**files, **changed}, relocate=incomplete, complete_arrays=True), ({}, []))

        files[old] = files[old].replace('[4]', '[5]')
        changed, holds = self.sweep('data', files, relocate=plan, complete_arrays=True)
        self.assertEqual(changed, {})
        self.assertIn(('addresses', old, 'extern anchors changed since review'), holds)

    def test_relocation_includes_the_reviewed_type_header_in_the_home(self):
        home = 'include/feature.h'
        source = 'src/feature/user.c'
        files = {
            home: '#ifndef FEATURE_H\n#define FEATURE_H\nextern int count;\n#endif\n',
            'include/shared/entry.h': '#ifndef ENTRY_H\n#define ENTRY_H\ntypedef struct Entry { int v; } Entry;\n#endif\n',
            source: '#include "shared/entry.h"\n#include "feature.h"\nextern Entry entries[0x10];\n'
                    'int read(int i) { return entries[i].v; }\n',
        }
        plan = [dict(symbol='entries', file=source, home=home, declaration='extern Entry entries[0x10];',
                     dependency='include/shared/entry.h')]
        changed, holds = self.sweep('data', files, relocate=plan)
        self.assertEqual(holds, [])
        self.assertEqual(changed[home], '#ifndef FEATURE_H\n#define FEATURE_H\nextern int count;\n'
                                        '#include "shared/entry.h"\nextern Entry entries[0x10];\n\n#endif\n')
        self.assertNotIn('extern Entry', changed[source])
        self.assertEqual(self.sweep('data', {**files, **changed}, relocate=plan), ({}, []))

        without = [{**row, 'dependency': ''} for row in plan]
        changed, holds = self.sweep('data', files, relocate=without)
        self.assertEqual(changed, {})
        self.assertIn(('entries', source, 'extern type or declaration is unavailable in the selected header'), holds)

    def test_relocation_refuses_a_type_header_that_clashes_with_a_consumer(self):
        home = 'include/feature.h'
        files = {
            home: '#ifndef FEATURE_H\n#define FEATURE_H\nextern int count;\n#endif\n',
            'include/shared/entry.h': '#ifndef ENTRY_H\n#define ENTRY_H\ntypedef struct Entry { int v; } Entry;\n#endif\n',
            'src/feature/user.c': '#include "shared/entry.h"\n#include "feature.h"\nextern Entry entries[];\n',
            'src/feature/other.c': '#include "feature.h"\ntypedef struct Entry { short v; } Entry;\n',
        }
        plan = [dict(symbol='entries', file='src/feature/user.c', home=home, declaration='extern Entry entries[];',
                     dependency='include/shared/entry.h')]
        changed, holds = self.sweep('data', files, relocate=plan)
        self.assertEqual(changed, {})
        self.assertIn(('entries', 'src/feature/user.c',
                       'reviewed type header would introduce a conflicting binding'), holds)

    def test_redundant_prototypes_remove_copies_without_creating_include_edges(self):
        files = {
            'include/feature.h': 'int lookup(int index);\n',
            'include/legacy.h': 'extern int lookup(int);\n',
            'src/feature/lookup.c': '#include "feature.h"\nint lookup(int index) { return index; }\n',
            'src/unused.c': '#include "legacy.h"\nextern int lookup(int);\n',
            'src/read.c': 'extern int lookup(int);\n#include "feature.h"\n'
                          'int read(void) { return lookup(0); }\n',
        }
        changed, holds = self.sweep('prototype-redundant', files)
        self.assertEqual(holds, [])
        self.assertEqual(changed, {
            'include/legacy.h': '',
            'src/read.c': '#include "feature.h"\nint read(void) { return lookup(0); }\n',
            'src/unused.c': '#include "legacy.h"\n',
        })

    def test_redundant_prototypes_keep_copies_for_uncovered_references(self):
        files = {
            'include/feature.h': 'int lookup(int index);\n',
            'include/legacy.h': 'extern int lookup(int);\n',
            'src/feature/lookup.c': '#include "feature.h"\nint lookup(int index) { return index; }\n',
        }
        for user in (
            '#include "legacy.h"\nint (*callback)(int) = lookup;\n',
            '#include "legacy.h"\n#define old_lookup lookup\n',
            '#include "legacy.h"\nint read(void) { return lookup(0); }\n#include "feature.h"\n',
        ):
            with self.subTest(user=user):
                changed, holds = self.sweep('prototype-redundant', {**files, 'src/read.c': user})
                self.assertEqual(changed, {})
                self.assertIn(('lookup', 'src/read.c', 'reference lacks the retained prototype'), holds)

    def test_redundant_prototypes_check_each_projected_member(self):
        first = '#include "feature.h"\nint first(void) { return lookup(0); }\n'
        second = 'extern int lookup(int);\nint second(void) { return lookup(1); }\n'
        merged = 'src/merged.c'
        files = {
            'include/feature.h': 'int lookup(int index);\n',
            'src/feature/lookup.c': '#include "feature.h"\nint lookup(int index) { return index; }\n',
            merged: first + second,
            'ledger/layout_inline.jsonl': '\n'.join(json.dumps({
                'tu_new': merged, 'offset': offset, 'inlined_bytes': len(member),
            }) for offset, member in ((0, first), (len(first), second))),
        }
        changed, holds = self.sweep('prototype-redundant', files)
        self.assertEqual(changed, {})
        self.assertIn(('lookup', merged, 'reference lacks the retained prototype'), holds)

    def test_visible_prototype_copies_keep_protected_and_uncovered_declarations(self):
        first = '#include "feature.h"\nextern int lookup(int);\nint first(void) { return lookup(0); }\n'
        second = 'extern int lookup(int);\nint second(void) { return lookup(1); }\n'
        merged = 'src/merged.c'
        files = {
            'include/feature.h': 'int lookup(int index);\n',
            'include/legacy.h': '#include "feature.h"\nint lookup(int);\n',
            'src/feature/lookup.c': '#include "feature.h"\nint lookup(int x) { return x; }\n',
            'src/protected.c': '#include "feature.h"\nextern int lookup(int);\n',
            'src/other.c': '#include "feature.h"\nextern int lookup();\n',
            merged: first + second,
            'ledger/layout_inline.jsonl': '\n'.join(json.dumps({
                'tu_new': merged, 'offset': offset, 'inlined_bytes': len(member),
            }) for offset, member in ((0, first), (len(first), second))),
            'ledger/prototype_floors.jsonl': json.dumps({
                'name': 'lookup', 'blocking': [{'path': 'src/protected.c'}],
            }),
        }
        changed, holds = self.sweep('prototype-visible-copies', files)
        self.assertEqual(changed, {
            'include/legacy.h': '#include "feature.h"\n',
            merged: first.replace('extern int lookup(int);\n', '') + second,
        })
        self.assertIn(('lookup', merged, 'retained prototype is not already visible'), holds)
        self.assertIn(('lookup', 'src/protected.c', 'declaration has a protected anchor'), holds)
        self.assertIn(('lookup', 'src/other.c', 'prototype differs from the retained declaration'), holds)

    def test_redundant_prototypes_connect_existing_users_to_owner(self):
        files = {
            'include/feature.h': '#ifndef FEATURE_H\n#define FEATURE_H\nint lookup(int);\n#endif\n',
            'include/legacy.h': 'int lookup(int);\n',
            'src/feature/lookup.c': 'extern int lookup(int);\nint lookup(int x) { return x; }\n',
            'src/read.c': '#include "legacy.h"\nint (*callback)(int) = lookup;\n',
        }
        changed, holds = self.sweep('prototype-redundant', files, connect=True)
        self.assertEqual(holds, [])
        self.assertEqual(changed, {
            'include/legacy.h': '',
            'src/feature/lookup.c': '#include "feature.h"\n\nint lookup(int x) { return x; }\n',
            'src/read.c': '#include "legacy.h"\n#include "feature.h"\n\nint (*callback)(int) = lookup;\n',
        })

    def test_redundant_prototype_connections_keep_implicit_calls_unchanged(self):
        files = {
            'include/feature.h': '#ifndef FEATURE_H\n#define FEATURE_H\n'
                                 'int lookup(int);\nint unrelated(short);\n#endif\n',
            'include/legacy.h': 'int lookup(int);\n',
            'src/feature/lookup.c': '#include "feature.h"\nint lookup(int x) { return x; }\n',
            'src/read.c': '#include "legacy.h"\nint read(void) { return lookup(unrelated(0)); }\n',
        }
        changed, holds = self.sweep('prototype-redundant', files, connect=True)
        self.assertEqual(changed, {})
        self.assertIn(('lookup', 'src/read.c', 'owning header cannot be introduced safely'), holds)

    def test_redundant_prototype_connections_require_a_copy_in_the_projected_member(self):
        first = 'extern int lookup(int);\nint first(void) { return lookup(0); }\n'
        second = 'int second(void) { return lookup(1); }\n'
        merged = 'src/merged.c'
        files = {
            'include/feature.h': '#ifndef FEATURE_H\n#define FEATURE_H\nint lookup(int);\n#endif\n',
            'src/feature/lookup.c': '#include "feature.h"\nint lookup(int x) { return x; }\n',
            merged: first + second,
            'ledger/layout_inline.jsonl': '\n'.join(json.dumps({
                'tu_new': merged, 'offset': offset, 'inlined_bytes': len(member),
            }) for offset, member in ((0, first), (len(first), second))),
        }
        changed, holds = self.sweep('prototype-redundant', files, connect=True)
        self.assertEqual(changed, {})
        self.assertIn(('lookup', merged, 'reference has no visible equivalent declaration'), holds)

        second = 'extern int lookup(int);\n' + second
        files[merged] = first + second
        files['ledger/layout_inline.jsonl'] = '\n'.join(json.dumps({
            'tu_new': merged, 'offset': offset, 'inlined_bytes': len(member),
        }) for offset, member in ((0, first), (len(first), second)))
        changed, holds = self.sweep('prototype-redundant', files, connect=True)
        self.assertEqual(holds, [])
        self.assertEqual(changed, {merged: '#include "feature.h"\n\n'
                                         'int first(void) { return lookup(0); }\n'
                                         'int second(void) { return lookup(1); }\n'})

    def test_promotes_empty_parameter_list_to_explicit_void(self):
        files = {
            'include/feature.h': 'int value();\n',
            'src/feature/value.c': 'int value(void) { return 0; }\n',
        }
        changed, _ = self.sweep('prototype-unprototyped', files)
        self.assertEqual(changed, {'include/feature.h': 'int value(void);\n'})

    def test_promotion_keeps_calls_with_extra_arguments_through_aliases(self):
        files = {
            'include/feature.h': 'int value();\n#define old_value value\n',
            'src/feature/value.c': 'int value(int x) { return x; }\n',
            'src/read.c': '#include "feature.h"\nint read(void) { return old_value(1, 2); }\n',
        }
        changed, holds = self.sweep('prototype-unprototyped', files)
        self.assertEqual(changed, {})
        self.assertEqual(holds, [('value', 'src/read.c', 'call at line 2 supplies 2 arguments for 1 parameters')])

    def test_promotion_preserves_a_site_without_the_definition_typedef(self):
        files = {
            'src/feature/value.c': 'typedef unsigned short Index;\nint value(Index x) { return x; }\n',
            'src/read.c': 'extern int value();\nint read(void) { return value(1); }\n',
        }
        changed, holds = self.sweep('prototype-unprototyped', files)
        self.assertEqual(changed, {})
        self.assertIn(('value', 'src/read.c', 'types unavailable at declaration: Index'), holds)

    def test_promotion_does_not_depend_on_a_later_typedef(self):
        files = {
            'src/feature/value.c': 'typedef unsigned short Index;\nint value(Index x) { return x; }\n',
            'src/read.c': 'extern int value();\ntypedef unsigned short Index;\n',
        }
        changed, holds = self.sweep('prototype-unprototyped', files)
        self.assertEqual(changed, {})
        self.assertIn(('value', 'src/read.c', 'types unavailable at declaration: Index'), holds)

    def test_promotion_leaves_a_recorded_blocking_spelling(self):
        files = {
            'include/feature.h': 'int value();\n',
            'src/feature/value.c': 'int value(int x) { return x; }\n',
            'ledger/prototype_floors.jsonl': '{"name":"value","status":"refused","blocking":[{"path":"include/feature.h"}]}\n',
        }
        changed, holds = self.sweep('prototype-unprototyped', files)
        self.assertEqual(changed, {})
        self.assertIn(('value', 'include/feature.h', 'declaration is cited by an open prototype floor'), holds)

    def test_retains_conditional_and_annotated_declarations(self):
        files = {
            'include/feature.h': '#ifndef FEATURE_H\n#define FEATURE_H\nint lookup(void);\n#endif\n',
            'src/a.c': '#include "feature.h"\n#if FLAG\nextern int lookup(void);\n#endif\n',
            'src/b.c': '#include "feature.h"\nextern int lookup(void); /* comment */\n',
            'src/c.c': '#if FLAG\n#include "feature.h"\n#endif\nextern int lookup(void);\n',
        }
        changed, holds = self.sweep('prototypes', files)
        self.assertEqual(changed, {})
        self.assertEqual(len(holds), 3)

    def test_records_require_the_same_body(self):
        files = {
            'include/feature.h': 'typedef struct Value { int index; } Value;\n',
            'src/a.c': '#include "feature.h"\ntypedef struct Value { int index; } Value;\n',
            'include/other.h': 'typedef struct Value { short index; } Value;\n',
        }
        changed, holds = self.sweep('records', files)
        self.assertEqual(changed, {})
        self.assertEqual(len(holds), 1)

    def test_data_keeps_array_extent(self):
        files = {
            'include/feature.h': 'extern int entries[2];\n',
            'src/a.c': '#include "feature.h"\nextern int entries[4];\n',
        }
        changed, holds = self.sweep('data', files)
        self.assertEqual(changed, {})
        self.assertEqual(len(holds), 1)

    def test_data_publishes_hex_array_extents_verbatim(self):
        home = 'include/client/data.h'
        user = 'src/client/use.c'
        files = {
            'include/common.h': 'typedef int Number;\n',
            home: '#ifndef CLIENT_DATA_H\n#define CLIENT_DATA_H\n#include "common.h"\n#endif\n',
            user: '#include "client/data.h"\nextern Number entries[0x20][0Xf];\n',
        }
        changed, holds = self.sweep('data', files, connect=True)
        self.assertEqual(holds, [])
        self.assertIn('extern Number entries[0x20][0Xf];\n', changed[home])
        self.assertEqual(changed[user], '#include "client/data.h"\n')
        files[user] = files[user].replace('0x20', 'LOCAL_LIMIT')
        changed, holds = self.sweep('data', files, connect=True)
        self.assertEqual(changed, {})
        self.assertEqual(holds, [('entries', user, 'extern array extent is not a literal')])

    def test_data_moves_an_extern_with_a_shared_type_already_visible(self):
        files = {
            'include/common.h': 'typedef int Number;\n',
            'include/entry.h': '#include "common.h"\ntypedef struct Entry { Number value; } Entry;\n',
            'include/client/data.h': '#ifndef CLIENT_DATA_H\n#define CLIENT_DATA_H\n'
                                     '#include "entry.h"\n#endif\n',
            'src/client/use.c': '#include "client/data.h"\nextern const Entry *current;\n',
        }
        changed, holds = self.sweep('data', files, connect=True, shared_data_types=True)
        self.assertEqual(holds, [])
        self.assertIn('extern const Entry *current;\n', changed['include/client/data.h'])
        self.assertEqual(changed['src/client/use.c'], '#include "client/data.h"\n')

    def test_data_requires_the_same_visible_type_at_every_site(self):
        files = {
            'include/common.h': 'typedef int Number;\n',
            'include/entry.h': '#include "common.h"\ntypedef struct Entry { Number value; } Entry;\n',
            'include/client/data.h': '#ifndef CLIENT_DATA_H\n#define CLIENT_DATA_H\n'
                                     '#include "entry.h"\n#endif\n',
            'src/client/use.c': '#include "entry.h"\nextern Entry *current;\n',
        }
        for path, text in {
            'src/client/use.c': 'extern Entry *current;\n#include "entry.h"\n',
            'include/client/data.h': '#ifndef CLIENT_DATA_H\n#define CLIENT_DATA_H\n'
                                     '#include "common.h"\n#endif\n',
            'src/client/other.c': 'typedef unsigned Entry;\nextern Entry *current;\n',
            'include/client/other.h': '#define Entry int\n',
        }.items():
            with self.subTest(path=path):
                changed, holds = self.sweep('data', {**files, path: text}, connect=True, shared_data_types=True)
                self.assertEqual(changed, {})
                self.assertEqual(len(holds), 1)

    def test_data_include_leaves_unrelated_calls_unprototyped(self):
        files = {
            'include/feature.h': '#ifndef FEATURE_H\n#define FEATURE_H\n'
                                 'extern int entries[4];\nint use(int index);\n#endif\n',
            'src/client.c': 'extern int entries[4];\nint client(void) { return use(1, 2); }\n',
        }
        changed, holds = self.sweep('data', files, connect=True)
        self.assertEqual(changed, {})
        self.assertIn(('entries', 'src/client.c', 'home not visible at declaration'), holds)

    def test_data_home_filter_preserves_other_headers(self):
        files = {
            'include/primary.h': 'extern int first;\n',
            'include/secondary.h': 'extern int second;\n',
            'src/client.c': '#include "primary.h"\n#include "secondary.h"\n'
                            'extern int first;\nextern int second;\n',
        }
        changed, _ = self.sweep('data', files, homes=('include/primary.h',))
        self.assertEqual(changed, {
            'src/client.c': '#include "primary.h"\n#include "secondary.h"\nextern int second;\n',
        })

    def test_lead_include_is_inserted_once_and_before_both_declarations(self):
        files = {
            'include/feature.h': '#ifndef FEATURE_H\n#define FEATURE_H\nint first(void);\nint second(void);\n#endif\n',
            'include/old.h': 'int first(void);\nint second(void);\n',
        }
        leads = {name: ('include/feature.h', {'include/old.h'}) for name in ('first', 'second')}
        changed, holds = self.sweep('prototypes', files, leads)
        self.assertEqual(changed, {'include/old.h': '#include "feature.h"\n'})
        self.assertEqual(holds, [])

    def test_include_conflict_in_a_downstream_consumer(self):
        files = {
            'include/feature.h': '#ifndef FEATURE_H\n#define FEATURE_H\n'
                                 'int read_value(void);\nint shared(void);\n#endif\n',
            'include/legacy.h': 'int read_value(void);\n',
            'src/feature/read.c': '#include "feature.h"\nint read_value(void) { return 1; }\n',
            'src/client.c': '#include "legacy.h"\nshort shared(void);\n',
        }
        changed, holds = self.sweep('prototypes', files, connect=True)
        self.assertEqual(changed, {})
        self.assertIn(('read_value', 'include/legacy.h', 'home not visible at declaration'), holds)

    def test_fixed_width_spelling_of_an_object_is_not_a_conflict(self):
        files = {
            'include/common.h': '#ifndef COMMON_H\n#define COMMON_H\ntypedef int s32;\n#endif\n',
            'include/feature.h': '#ifndef FEATURE_H\n#define FEATURE_H\n#include "common.h"\n'
                                 'int read_value(void);\nextern s32 counter;\n#endif\n',
            'include/legacy.h': 'int read_value(void);\n',
            'src/feature/read.c': '#include "feature.h"\nint read_value(void) { return 1; }\n',
            'src/client.c': '#include "legacy.h"\nextern int counter;\n',
        }
        changed, holds = self.sweep('prototypes', files, connect=True)
        self.assertEqual(holds, [])
        self.assertEqual(changed, {'include/legacy.h': '#include "feature.h"\n'})
        files['src/client.c'] = '#include "legacy.h"\nextern short counter;\n'
        changed, holds = self.sweep('prototypes', files, connect=True)
        self.assertEqual(changed, {})
        self.assertIn(('read_value', 'include/legacy.h', 'home not visible at declaration'), holds)

    def test_definition_can_include_existing_prototype(self):
        files = {
            'include/feature.h': '#ifndef FEATURE_H\n#define FEATURE_H\nint read_value(int);\n#endif\n',
            'src/feature/read.c': 'int read_value(int x) { return x; }\n',
        }
        changed, holds = self.sweep('prototype-visibility', files)
        self.assertEqual(changed, {
            'src/feature/read.c': '#include "feature.h"\n\nint read_value(int x) { return x; }\n',
        })
        self.assertEqual(holds, [])

    def test_publish_prototype_in_an_existing_folder_header(self):
        files = {
            'include/feature.h': '#ifndef FEATURE_H\n#define FEATURE_H\n#endif\n',
            'src/feature/read.c': '#include "feature.h"\nint read_value(int x) { return x; }\n',
        }
        changed, holds = self.sweep('prototype-visibility', files, publish=('read_value',))
        self.assertEqual(changed, {
            'include/feature.h': '#ifndef FEATURE_H\n#define FEATURE_H\nint read_value(int x);\n\n#endif\n',
        })
        self.assertEqual(holds, [])

    def test_publish_prototype_in_reviewed_home_with_a_shared_type(self):
        source = 'src/dungeon/menu/choice.c'
        home = 'include/dungeon/menu_choices.h'
        files = {
            home: '#ifndef CHOICES_H\n#define CHOICES_H\n'
                  'typedef struct Choice { int state; } Choice;\n#endif\n',
            source: '#include "dungeon/menu_choices.h"\nvoid animate(Choice *choice) { }\n',
        }
        leads = {'animate': (home, {source})}
        changed, holds = self.sweep('prototype-visibility', files, leads=leads, publish=('animate',))
        self.assertEqual(set(changed), {home})
        self.assertIn('void animate(Choice *choice);\n', changed[home])
        self.assertEqual(holds, [])
        files['src/other.c'] = 'typedef struct { short state; } Choice;\n'
        changed, holds = self.sweep('prototype-visibility', files, leads=leads, publish=('animate',))
        self.assertEqual(changed, {})
        self.assertEqual(holds, [('animate', source, 'owning header or declaration types are unavailable')])

    def test_definition_does_not_see_includes_from_a_projected_sibling(self):
        first = '#include "feature.h"\nint first(void) { return 1; }\n'
        second = 'int lookup(void) { return 2; }\n'
        source = 'src/feature/merged.c'
        files = {
            'include/feature.h': '#ifndef FEATURE_H\n#define FEATURE_H\nint lookup(void);\n#endif\n',
            source: first + second,
            'ledger/layout_inline.jsonl': '\n'.join(json.dumps({
                'tu_new': source, 'offset': offset, 'inlined_bytes': len(member),
            }) for offset, member in ((0, first), (len(first), second))),
        }
        changed, holds = self.sweep('prototype-visibility', files)
        self.assertEqual(changed, {source: '#include "feature.h"\n\n' + first + second})
        self.assertEqual(holds, [])

    def test_prototype_import_remains_in_prefix_after_member_refresh(self):
        prefix = '#include "base.h"\n'
        first = '#include "feature.h"\nint first(void) { return 1; }\n'
        second = 'int lookup(void) { return 2; }\n'
        source = 'src/feature/merged.c'
        original = prefix + first + second
        files = {
            'include/base.h': '',
            'include/feature.h': '#ifndef FEATURE_H\n#define FEATURE_H\nint lookup(void);\n#endif\n',
            source: original,
            'ledger/layout_inline.jsonl': '\n'.join(json.dumps({
                'tu_new': source, 'offset': offset, 'inlined_bytes': len(member),
            }) for offset, member in ((len(prefix), first), (len(prefix + first), second))),
        }
        changed, holds = self.sweep('prototype-visibility', files)
        revised = changed[source].encode()
        first_start = line_map(original.encode(), revised)(len(prefix))
        self.assertIn(b'#include "feature.h"\n', revised[:first_start])
        self.assertEqual(holds, [])

    def test_publish_data_preserves_name_and_extent(self):
        files = {
            'include/common.h': '#ifndef COMMON_H\n#define COMMON_H\n#endif\n',
            'include/town/data.h': '#ifndef TOWN_DATA_H\n#define TOWN_DATA_H\n#include "common.h"\n#endif\n',
            'src/town/client.c': '#include "town/data.h"\nextern int town_values[4];\n',
        }
        changed, holds = self.sweep('data', files, connect=True)
        self.assertEqual(changed, {
            'include/town/data.h': '#ifndef TOWN_DATA_H\n#define TOWN_DATA_H\n#include "common.h"\n'
                                   'extern int town_values[4];\n\n#endif\n',
            'src/town/client.c': '#include "town/data.h"\n',
        })
        self.assertEqual(holds, [])

    def test_complete_array_home_preserves_the_existing_bound(self):
        header = 'include/data.h'
        source = 'src/client.c'
        include = '#include "data.h"\n'
        files = {header: 'extern int values[4];\n', source: include + 'extern int values[];\n'}
        changed, holds = self.sweep('data', files, connect=True, complete_arrays=True)
        self.assertEqual(changed, {source: include})
        self.assertEqual(holds, [])
        files['src/other.c'] = 'extern int values[8];\n'
        changed, holds = self.sweep('data', files, connect=True, complete_arrays=True)
        self.assertEqual(changed, {})
        self.assertEqual(holds[0][0], 'values')

    def test_data_keeps_a_native_import_witness(self):
        files = {
            'include/data.h': 'extern const u8 message[32];\nextern const u8 label[32];\n',
            'src/client.c': '#include "data.h"\nextern const u8 message[32];\nextern const u8 label[32];\n',
            'config/overlays/modules.json': json.dumps({'modules': [{'owned_data': [
                {'kind': 'imported_retail_text', 'source_symbol': 'message'},
            ]}]}),
            'ledger/coverage_regions.jsonl': json.dumps({'category': 'imported_retail_text', 'symbol': 'label'}),
        }
        changed, holds = self.sweep('data', files, connect=True)
        self.assertEqual(changed, {})
        self.assertEqual({name for name, _, detail in holds if 'pinned' in detail}, {'message', 'label'})

    def test_data_avoids_exposing_a_second_compatibility_typedef(self):
        files = {
            'include/data.h': '#ifndef DATA_H\n#define DATA_H\n#include "m2c_compat.h"\nextern int value;\n#endif\n',
            'include/feature.h': '#ifndef FEATURE_H\n#define FEATURE_H\nextern int value;\n#endif\n',
            'src/client.c': '#include "feature.h"\ntypedef int M2C_UNK;\n',
        }
        leads = {'value': ('include/data.h', {'include/feature.h'})}
        changed, holds = self.sweep('data', files, leads=leads, connect=True, check_compat_imports=True)
        self.assertEqual(changed, {})
        self.assertIn(('value', 'include/feature.h', 'home not visible at declaration'), holds)

    def test_data_keeps_an_include_in_each_projected_member(self):
        member = 'extern int entries[4];\n'
        first = '#include "data.h"\n' + member
        source = 'src/client.c'
        rows = [dict(tu_new=source, offset=0, inlined_bytes=len(first)),
                dict(tu_new=source, offset=len(first), inlined_bytes=len(member))]
        files = {
            'include/data.h': '#ifndef DATA_H\n#define DATA_H\nextern int entries[4];\n#endif\n',
            source: first + member,
            'ledger/layout_inline.jsonl': ''.join(json.dumps(row) + '\n' for row in rows),
        }
        changed, holds = self.sweep('data', files, connect=True)
        self.assertEqual(changed, {source: '#include "data.h"\n#include "data.h"\n'})
        self.assertEqual(holds, [])

    def test_data_reuses_the_prefix_includes_of_projected_members(self):
        prefix = '#include "data.h"\n'
        member = 'extern int entries[4];\n'
        source = 'src/client.c'
        rows = [dict(tu_new=source, offset=offset, inlined_bytes=len(member))
                for offset in (len(prefix), len(prefix + member))]
        files = {
            'include/data.h': '#ifndef DATA_H\n#define DATA_H\nextern int entries[4];\n#endif\n',
            source: prefix + member + member,
            'ledger/layout_inline.jsonl': ''.join(json.dumps(row) + '\n' for row in rows),
        }
        changed, holds = self.sweep('data', files, connect=True)
        self.assertEqual(changed, {source: prefix})
        self.assertEqual(holds, [])

    def test_projected_prefix_relocates_only_the_reviewed_member(self):
        source = 'src/client.c'
        home = 'include/data.h'
        prefix = '#include "feature.h"\n'
        include = '#include "data.h"\n'
        members = [include + 'int first;\n', include + 'int second;\n']
        assignment = [dict(file=source, member='second', home=home)]
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            for name in (source, home, 'ledger/layout_inline.jsonl'):
                (root / name).parent.mkdir(parents=True, exist_ok=True)
            (root / home).touch()
            for member_includes in ([['data.h'], ['data.h']], [['data.h'], []]):
                offset = len(prefix)
                rows = []
                for member_id, piece, includes in zip(('first', 'second'), members, member_includes):
                    rows.append(dict(tu_new=source, member_id=member_id, offset=offset,
                                     inlined_bytes=len(piece), bytes=len(piece), original_includes=includes,
                                     source_sha256=hashlib.sha256(piece.encode()).hexdigest()))
                    offset += len(piece)
                ledger = root / 'ledger/layout_inline.jsonl'
                ledger.write_text(''.join(json.dumps(row) + '\n' for row in rows))
                (root / source).write_text(prefix + ''.join(members))
                if member_includes[-1]:
                    changed, moves = projected_data_prefixes(root, assignment)
                    self.assertEqual(changed, {source: include + prefix + members[0] + 'int second;\n'})
                    self.assertEqual(len(moves), 1)
                    prefix = include + prefix
                    members[1] = 'int second;\n'
                else:
                    self.assertEqual(projected_data_prefixes(root, assignment), ({}, []))
                    (root / source).write_text(prefix + members[0] + 'int stale;\n')
                    with self.assertRaisesRegex(ValueError, 'stale member extents'):
                        projected_data_prefixes(root, assignment)

    def test_data_publication_preserves_separate_projected_includes(self):
        member = 'extern int entries[4];\n'
        source = 'src/town/client.c'
        rows = [dict(tu_new=source, offset=offset, inlined_bytes=len(member))
                for offset in (0, len(member))]
        files = {
            'include/common.h': '#ifndef COMMON_H\n#define COMMON_H\n#endif\n',
            'include/town/data.h': '#ifndef DATA_H\n#define DATA_H\n#include "common.h"\n#endif\n',
            source: member + member,
            'ledger/layout_inline.jsonl': ''.join(json.dumps(row) + '\n' for row in rows),
        }
        changed, holds = self.sweep('data', files, connect=True)
        self.assertEqual(changed[source], '#include "town/data.h"\n#include "town/data.h"\n')
        self.assertEqual(holds, [])

    def test_record_relocation_preserves_dependency_order_and_comment(self):
        files = {
            'include/feature.h': '#ifndef FEATURE_H\n#define FEATURE_H\n#endif\n',
            'include/legacy.h': '#include "feature.h"\n/* Head of the chain. */\n'
                                'typedef struct Head { int value; } Head;\n'
                                'typedef struct Tail { Head *head; } Tail;\n',
        }
        moves = [dict(symbol=name, file='include/legacy.h', home='include/feature.h', dependency='')
                 for name in ('Head', 'Tail')]
        changed, holds = self.sweep('records', files, relocate=moves)
        self.assertEqual(changed, {
            'include/feature.h': '#ifndef FEATURE_H\n#define FEATURE_H\n/* Head of the chain. */\n'
                                 'typedef struct Head { int value; } Head;\n'
                                 'typedef struct Tail { Head *head; } Tail;\n\n#endif\n',
            'include/legacy.h': '#include "feature.h"\n',
        })
        self.assertEqual(holds, [])

    def test_record_home_lead_must_cover_every_copy(self):
        home = 'include/owner.h'
        first = 'src/owner/first.c'
        second = 'src/other/second.c'
        prefix = '#include "owner.h"\n'
        body = 'typedef struct Entry { int value; } Entry;\n'
        files = {home: '#ifndef OWNER_H\n#define OWNER_H\n#endif\n',
                 first: prefix + body, second: prefix + body}
        changed, _ = self.sweep('records', files, leads={'Entry': (home, {first})}, connect=True)
        self.assertEqual(changed, {})
        changed, holds = self.sweep('records', files, leads={'Entry': (home, {first, second})}, connect=True)
        self.assertEqual(changed, {
            home: '#ifndef OWNER_H\n#define OWNER_H\n' + body + '\n#endif\n',
            first: prefix, second: prefix,
        })
        self.assertEqual(holds, [])

    def test_record_retirement_refuses_a_use_in_another_file(self):
        source = 'src/first.c'
        body = 'typedef struct EntryTag { int value; } Entry;\n'
        files = {source: body, 'src/second.c': body}
        assignments = [dict(symbol='Entry', file=source, home='', dependency='')]
        changed, holds = self.sweep('records', files, relocate=assignments)
        self.assertEqual(changed, {path: '' for path in files})
        self.assertEqual(holds, [])
        files['src/user.c'] = 'struct EntryTag *entries;\n'
        with self.assertRaisesRegex(ValueError, 'still referenced'):
            self.sweep('records', files, relocate=assignments)


if __name__ == '__main__':
    unittest.main()
