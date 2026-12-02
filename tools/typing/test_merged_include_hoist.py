"""merged_include_hoist: an include added at a merged TU's first extent boundary moves into the leading block.

    python3 -m unittest tools.typing.test_merged_include_hoist
"""
from pathlib import Path
import sys
import unittest

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import merged_include_hoist as H  # noqa: E402

BASE = '''#include "common.h"
#include "dungeon/troll.h"

void first(void) {
    probe(1);
}

extern s16 probe();
void second(void) {
    probe(2);
}
'''
LEAD_END = BASE.index('void first')

NEW = '''#include "common.h"
#include "dungeon/troll.h"
#include "dungeon/level.h"

void first(void) {
    probe(1);
}

void second(void) {
    probe(2);
}
'''


class HoistTest(unittest.TestCase):
    def test_moves_into_leading_block(self):
        text, moved, problem = H.hoist(BASE, NEW, LEAD_END)
        self.assertIsNone(problem)
        self.assertEqual(moved, ['#include "dungeon/level.h"'])
        self.assertTrue(text.startswith('#include "common.h"\n#include "dungeon/level.h"\n#include "dungeon/troll.h"\n'))
        self.assertEqual(text.count('#include'), 3)
        self.assertEqual(len(text), len(NEW))

    def test_already_inside(self):
        new = NEW.replace('#include "dungeon/troll.h"\n#include "dungeon/level.h"\n',
                          '#include "dungeon/level.h"\n#include "dungeon/troll.h"\n')
        text, moved, problem = H.hoist(BASE, new, LEAD_END)
        self.assertEqual((text, moved, problem), (new, [], None))

    def test_no_added_include(self):
        self.assertEqual(H.hoist(BASE, BASE, LEAD_END), (BASE, [], None))

    def test_no_leading_include(self):
        base = 'void first(void) {}\n'
        new = '#include "a.h"\nvoid first(void) {}\n'
        self.assertEqual(H.hoist(base, new, 0)[2], 'no_leading_include')

    def test_leading_ends(self):
        ledger = '{"tu_new": "a.c", "offset": 50}\n{"tu_new": "a.c", "offset": 20}\n{"tu_new": "b.c", "offset": 7}\n'
        self.assertEqual(H.leading_ends(ledger), {'a.c': 20, 'b.c': 7})


if __name__ == '__main__':
    unittest.main()
