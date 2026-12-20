"""home_fold.py: which headers fold into their folder header, and the rendered fold (one includer re-pointed)."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'headers'))
sys.path.insert(0, str(Path(__file__).resolve().parent))
import home_fold  # noqa: E402
from test_home_sweep import Tree, header  # noqa: E402


class FoldTest(Tree):
    def base(self):
        self.write({
            'include/common.h': header('', 'COMMON_H'),
            'include/town/menu.h': header('#include "common.h"\nvoid open_menu(int);\n', 'TOWN_MENU_H'),
            'include/town/menu/tiny.h': header('/* Contracts owned by src/town/menu/func_80010000.c. */\n'
                                               '#include "common.h"\n\nvoid tiny(void);\nvoid open_menu(int);\n',
                                               'TINY_H'),
            'src/town/menu/menu.c': '#include "town/menu.h"\nvoid open_menu(int a) {}\nvoid tiny(void) {}\n',
            'src/dungeon/user.c': '#include "town/menu/tiny.h"\nvoid use(void) { tiny(); }\n',
        })

    def test_fold_one_includer_header(self):
        self.base()
        folds = home_fold.Folds(self.root)
        plan, why = folds.candidate('include/town/menu/tiny.h')
        self.assertEqual(why, '')
        self.assertEqual(plan['target'], 'include/town/menu.h')
        self.assertEqual(plan['append'], ['void tiny(void);'])
        texts = folds.render(plan)
        self.assertIn('void tiny(void);\n\n#endif', texts['include/town/menu.h'])
        self.assertIn('#include "town/menu.h"', texts['src/dungeon/user.c'])
        self.assertNotIn('tiny.h', texts['src/dungeon/user.c'])

    def test_fold_refusals(self):
        self.base()
        self.write({'src/dungeon/user2.c': '#include "town/menu/tiny.h"\n'})
        self.assertEqual(home_fold.Folds(self.root).candidate('include/town/menu/tiny.h')[1], '2 includers')
        (self.root / 'src/dungeon/user2.c').unlink()
        self.write({'include/town/menu/tiny.h': header('/* a real comment */\nvoid tiny(void);\n', 'TINY_H')})
        self.assertEqual(home_fold.Folds(self.root).candidate('include/town/menu/tiny.h')[1], 'carries a comment')
        self.write({'include/town/menu/tiny.h': header('typedef int T;\nvoid tiny(void);\n', 'TINY_H')})
        self.assertEqual(home_fold.Folds(self.root).candidate('include/town/menu/tiny.h')[1],
                         'carries something other than declarations')
        self.write({'include/town/menu/tiny.h': header('void tiny(int);\n', 'TINY_H'),
                    'include/town/menu.h': header('void tiny(void);\n', 'TOWN_MENU_H')})
        self.assertIn('declared differently', home_fold.Folds(self.root).candidate('include/town/menu/tiny.h')[1])


if __name__ == '__main__':
    unittest.main()
