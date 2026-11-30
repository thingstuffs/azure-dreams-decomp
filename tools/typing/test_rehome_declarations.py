from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
from rehome_declarations import model, prototype_moves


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


if __name__ == '__main__':
    unittest.main()
