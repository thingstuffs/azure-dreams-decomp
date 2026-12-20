"""rtq.py without a runtime table: argument parsing, where the table is looked for, the forms of
`kind` (an unsupported one is refused before any table is opened) and the plain message when no table exists."""
import contextlib
import io
import os
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

TOOLS = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS / 'typing'))
import rtq  # noqa: E402


class Parsing(unittest.TestCase):
    def test_defaults_and_options(self):
        a = rtq.parser().parse_args(['callers', 'update_actor'])
        self.assertEqual((a.words, a.campaign, a.limit, a.json, a.db, a.root, a.codemap),
                         (['callers', 'update_actor'], 'both', 12, False, None, '.', None))
        a = rtq.parser().parse_args(['ran', 'f', '--campaign', 'fresh', '--limit', '3', '--json', '--db', 'x.sqlite'])
        self.assertEqual((a.campaign, a.limit, a.json, a.db), ('fresh', 3, True, 'x.sqlite'))
        with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit):
            rtq.parser().parse_args(['ran', 'f', '--campaign', 'other'])

    def test_a_first_word_that_is_no_command_is_a_summary(self):
        self.assertEqual(rtq.split_command(['slot', 'draw_menu']), ('slot', ['draw_menu']))
        self.assertEqual(rtq.split_command(['draw_menu']), ('summary', ['draw_menu']))
        self.assertEqual(rtq.split_command(['0x80012345']), ('summary', ['0x80012345']))

    def test_kind_forms(self):
        self.assertEqual(rtq.kind_form('src/town/a.c:120'), ('line', 'src/town/a.c', 120))
        self.assertEqual(rtq.kind_form('rk23'), ('kind', 'rk23'))
        self.assertEqual(rtq.kind_form('GAME_STATE.item_list'), ('member', 'GAME_STATE', 'item_list'))
        self.assertEqual(rtq.kind_form('actor->body'), ('member', 'actor', 'body'))
        self.assertIsNone(rtq.kind_form('draw_menu'))
        self.assertIsNone(rtq.kind_form('holder.'))


class NoTable(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = tmp.name
        patcher = mock.patch.dict(os.environ)
        patcher.start()
        self.addCleanup(patcher.stop)
        os.environ.pop('RTQ_DB', None)

    def test_table_candidates_in_order(self):
        os.environ['RTQ_DB'] = '/elsewhere/rt.sqlite'
        self.assertEqual(rtq.db_candidates('given.sqlite', self.root),
                         [Path('given.sqlite'), Path('/elsewhere/rt.sqlite'),
                          Path(self.root) / 'work' / 'runtime' / 'rt274.sqlite'])
        os.environ.pop('RTQ_DB')
        self.assertEqual(rtq.db_candidates(None, self.root), [Path(self.root) / 'work' / 'runtime' / 'rt274.sqlite'])

    def test_unsupported_kind_form_is_refused_before_any_table(self):
        with mock.patch.object(rtq, 'open_db', side_effect=AssertionError('opened a table')):
            with self.assertRaises(SystemExit) as e:
                rtq.main(['kind', 'draw_menu', '--root', self.root])
        self.assertEqual(str(e.exception.code), 'rtq: kind takes src/f.c:LINE, rkN or HOLDER.MEMBER')

    def test_missing_argument(self):
        with self.assertRaises(SystemExit) as e:
            rtq.main(['callers', '--root', self.root])
        self.assertEqual(str(e.exception.code), 'rtq: callers needs an argument')

    def test_no_table_says_so(self):
        with self.assertRaises(SystemExit) as e:
            rtq.main(['ran', 'draw_menu', '--root', self.root])
        self.assertEqual(str(e.exception.code), 'rtq: no runtime table found (pass --db or set RTQ_DB)')


if __name__ == '__main__':
    unittest.main()
