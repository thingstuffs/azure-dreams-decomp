from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
from rehome_data import data_moves, finish_headers, model, prune_bucket_includes, record_moves


class DataHomesReviewTest(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)

    def write(self, name, text):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)

    def header(self, name, declarations):
        guard = name.removesuffix('.h').replace('/', '_').upper() + '_H'
        self.write('include/' + name, f'#ifndef {guard}\n#define {guard}\n{declarations}#endif\n')

    def apply(self, changes):
        for path, text in changes.render():
            self.write(path, text)

    def test_moves_type_faithfully_and_replays(self):
        self.header('bucket.h', 'extern short entries[4];\n')
        self.write('src/feature/read.c', '#include "bucket.h"\nshort read(void) { return entries[0]; }\n')
        row = {'symbol': 'entries', 'file': 'include/bucket.h', 'home': 'include/feature.h',
               'user': 'src/feature/read.c', 'declaration': 'extern short entries[4];'}
        changes, held = data_moves(model.Corpus(self.root), [row], [row['home']])
        self.assertFalse(held)
        finish_headers(changes, [row['home']])
        self.apply(changes)
        self.assertIn('extern short entries[4];', (self.root / row['home']).read_text())
        repeated, held = data_moves(model.Corpus(self.root), [row], [row['home']])
        self.assertFalse(held)
        self.assertFalse(dict(repeated.render()))

    def test_keeps_an_extern_when_new_source_shares_it(self):
        self.header('bucket.h', 'extern int source;\n')
        self.header('feature.h', '')
        for name in ('read', 'other'):
            self.write('src/' + name + '.c', f'int {name}(void) {{ return source; }}\n')
        row = {'symbol': 'source', 'file': 'include/bucket.h', 'home': 'include/feature.h',
               'user': 'src/read.c', 'declaration': 'extern int source;'}
        changes, held = data_moves(model.Corpus(self.root), [row])
        self.assertEqual(len(held), 1)
        self.assertFalse(dict(changes.render()))

    def test_prunes_or_replaces_only_an_unneeded_bucket(self):
        self.header('feature_type.h', 'typedef struct FeatureType { int value; } FeatureType;\n')
        self.header('bucket.h', '#include "feature_type.h"\nextern int sample;\n')
        src = 'src/read.c'
        row = {'file': src, 'home': 'include/bucket.h'}
        self.write(src, '#include "bucket.h"\nint read(FeatureType *item) { return item->value; }\n')
        changes, held = prune_bucket_includes(model.Corpus(self.root), [row])
        self.assertFalse(held)
        self.assertTrue(dict(changes.render())[src].startswith('#include "feature_type.h"'))
        self.write(src, '#include "bucket.h"\nint read(void) { return sample; }\n')
        changes, held = prune_bucket_includes(model.Corpus(self.root), [row])
        self.assertEqual(len(held), 1)
        self.assertFalse(dict(changes.render()))

    def test_prune_puts_common_types_before_the_compatibility_header(self):
        self.header('common.h', 'typedef int Scalar;\n')
        self.header('m2c_compat.h', 'typedef Scalar LegacyWord;\n')
        self.header('feature.h', '#include "common.h"\ntypedef Scalar FeatureWord;\n')
        self.header('bucket.h', '#include "common.h"\n#include "m2c_compat.h"\n#include "feature.h"\n')
        src = 'src/read.c'
        self.write(src, '#include "bucket.h"\nLegacyWord read(FeatureWord value) { return value; }\n')
        changes, held = prune_bucket_includes(model.Corpus(self.root), [{'file': src, 'home': 'include/bucket.h'}])
        self.assertFalse(held)
        lines = dict(changes.render())[src].splitlines()
        self.assertLess(lines.index('#include "common.h"'), lines.index('#include "m2c_compat.h"'))

    def test_keeps_an_include_when_other_provider_is_conditional(self):
        self.header('bucket.h', 'extern int source;\n')
        self.header('other.h', '#ifdef MODE\nextern int source;\n#endif\n')
        self.write('src/read.c', '#include "other.h"\n#include "bucket.h"\nint read(void) { return source; }\n')
        changes, held = prune_bucket_includes(model.Corpus(self.root), [{'file': 'src/read.c', 'home': 'include/bucket.h'}])
        self.assertEqual(len(held), 1)
        self.assertFalse(dict(changes.render()))

    def test_moves_a_record_to_its_feature(self):
        old, new = 'include/old.h', 'include/feature.h'
        declaration = 'typedef struct { int value; } View;'
        self.header('old.h', declaration + '\n')
        self.write('src/town/read.c', '#include "old.h"\nint read(View *view) { return view->value; }\n')
        row = {'symbol': 'View', 'file': old, 'home': new,
               'declaration': declaration, 'source prefix': 'src/town/'}
        changes = record_moves(model.Corpus(self.root), [row], [new])
        self.apply(changes)
        self.assertIn(declaration, (self.root / new).read_text())
        self.assertNotIn(declaration, (self.root / old).read_text())
        repeated = record_moves(model.Corpus(self.root), [row], [new])
        self.assertFalse(dict(repeated.render()))

    def test_moves_record_and_extern_while_preserving_installer_visibility(self):
        old, new = 'include/installer.h', 'include/cache.h'
        body = 'typedef struct Entry { int value; } Entry;'
        export = 'extern Entry cache[];'
        self.header('installer.h', f'{body}\n{export}\nextern int context;\n')
        self.write('src/town/install.c', '#include "installer.h"\nEntry *first(void) { return cache; }\n')
        row = {'symbol': 'Entry', 'file': old, 'home': new,
               'declaration': body, 'source prefix': 'src/town/', 'extern': export}

        def apply():
            return record_moves(model.Corpus(self.root), [row], [new])

        changed = dict(apply().render())
        self.assertNotIn('src/town/install.c', changed)
        self.assertIn('#include "cache.h"\nextern int context;', changed[old])
        self.assertIn(f'{body}\n\n{export}', changed[new])
        self.apply(apply())
        self.assertEqual(dict(apply().render()), {})

    def test_moves_a_record_without_changing_an_unrelated_tag_forward(self):
        old, new = 'include/old.h', 'include/feature.h'
        declaration = 'typedef struct View { int value; } View;'
        self.header('old.h', declaration + '\n')
        self.header('opaque.h', 'struct View;\n')
        self.write('src/town/read.c', '#include "old.h"\nint read(View *view) { return view->value; }\n')
        row = {'symbol': 'View', 'file': old, 'home': new,
               'declaration': declaration, 'source prefix': 'src/town/'}
        changed = dict(record_moves(model.Corpus(self.root), [row], [new]).render())
        self.assertIn(declaration, changed[new])
        self.assertNotIn('include/opaque.h', changed)
        self.header('opaque.h', 'struct View;\nstruct View *record(void);\n')
        with self.assertRaisesRegex(ValueError, 'new source or header user'):
            record_moves(model.Corpus(self.root), [row], [new])


if __name__ == '__main__':
    unittest.main()
