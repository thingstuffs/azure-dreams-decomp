"""tools/gen_src_index.py: the header line of an index whose rows all have their files in other folders."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import gen_src_index as G  # noqa: E402


class ElsewhereNote(unittest.TestCase):
    def test_all_rows_elsewhere_names_each_folder_once(self):
        note = G.elsewhere_note('main', ['../frontend/card/a.c', '../frontend/libcard/state/b.c', '../town/menu/c.c'])
        self.assertEqual(note, 'No C lives in src/main/: every row below has its file in another folder '
                               '(src/frontend/, src/town/), linked relative to this index.')

    def test_one_row_in_own_folder_means_no_note(self):
        self.assertIsNone(G.elsewhere_note('slus', ['code.c', '../engine/scene/x.c']))
        self.assertIsNone(G.elsewhere_note('town', ['scene/a.c', '../dungeon/b.c']))

    def test_empty_index_has_no_note(self):
        self.assertIsNone(G.elsewhere_note('main', []))


class FolderNote(unittest.TestCase):
    def test_slus_note_describes_the_address_named_files(self):
        note = G.folder_note('slus')
        self.assertIn('`w_<address>.c`', note)
        self.assertIn('`w_<address>_owned.c`', note)
        self.assertNotRegex(note, r'8[0-9A-Fa-f]{7}')

    def test_other_folders_have_no_note(self):
        self.assertIsNone(G.folder_note('town'))
        self.assertIsNone(G.folder_note('main'))


if __name__ == '__main__':
    unittest.main()
