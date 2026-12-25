"""Tests of figures.py on a small invented repository."""
from pathlib import Path
import tempfile
import unittest

import figures

STATUS = '''| **Matched** | 12 functions and data rows, 3,400 bytes, in 5 containers |
| **Readability** | L3 87.8% of bytes (levels below) |
| `slus` (SLUS_006.14) | 100 | 70 | 70.0% | 0 | 0 | 30 | 0 | 0 | 0 |
| **total** | 900 | 860 | 95.6% | 0 | 0 | 40 | 0 | 0 | 0 |
| `dungeon/menu_cache` | 28 | 58 | 0 | 1 | 1 | 1 |
'''
MARK = '<!-- generated:%s -->\n<!-- /generated -->\n'


class Figures(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        self.write('STATUS.md', STATUS)
        self.account(8, 50)
        self.account(10, 41)
        self.write('src/town/a.c', 'int open_shop(void) { return 1; }\nint func_80010000(void) { return 2; }\n')
        self.write('README.md', '# Game\n\n' + MARK % 'status')
        self.write('docs/guide/README.md', '# Guide\n\n' + MARK % 'remaining-work' + '\nText.\n\n' + MARK % 'source-census')

    def write(self, name, text):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)

    def account(self, number, together):
        rows = ''.join(f'| {name} | 99 | {together if name == "together" else 7} |\n' for name in figures.MEASURES)
        self.write(f'docs/landings/accuracy_{number}.md', '| measure | before | after |\n|---|---:|---:|\n' + rows)

    def test_old_then_written_then_current(self):
        self.assertEqual(len(figures.run(self.root)[0]), 3)
        self.assertNotIn('3,400', (self.root / 'README.md').read_text())
        self.assertEqual(figures.run(self.root, write=True)[1], [])
        self.assertIn('12, together 3,400 bytes', (self.root / 'README.md').read_text())
        guide = (self.root / 'docs/guide/README.md').read_text()
        self.assertIn('As of landing 10, from [its account](../../docs/landings/accuracy_10.md)', guide)
        self.assertIn('| Together | **41** |', guide)
        self.assertIn('2 function definitions, of which 1 (50.0%) are named', guide)
        self.assertIn('\nText.\n', guide)
        self.assertEqual(figures.run(self.root), ([], []))

    def test_a_new_landing_makes_the_blocks_old_but_is_no_error(self):
        figures.run(self.root, write=True)
        self.account(11, 30)
        old, errors = figures.run(self.root)
        self.assertEqual((len(old), errors), (3, []))
        self.assertEqual(figures.main(['--root', str(self.root)]), 0)

    def test_a_report_does_not_count_the_source(self):
        figures.run(self.root, write=True)
        count, figures.BLOCKS['source-census'] = figures.BLOCKS['source-census'], None      # a call would raise
        self.addCleanup(figures.BLOCKS.__setitem__, 'source-census', count)
        self.assertEqual(figures.run(self.root), ([], []))
        self.account(11, 30)
        self.assertIn('docs/guide/README.md: source-census', figures.run(self.root)[0])

    def test_missing_figure_unknown_block_and_open_block_are_errors(self):
        self.write('STATUS.md', 'nothing\n')
        self.write('docs/A.md', MARK % 'weather')
        self.write('docs/B.md', '<!-- generated:status -->\nno end\n')
        errors = figures.run(self.root, write=True)[1]
        self.assertEqual(len(errors), 3)
        self.assertEqual((self.root / 'README.md').read_text(), '# Game\n\n' + MARK % 'status')
        self.assertEqual(figures.main(['--root', str(self.root)]), 1)


if __name__ == '__main__':
    unittest.main()
