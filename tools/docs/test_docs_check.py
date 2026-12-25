"""Tests of docs_check.py on small invented repositories."""
from pathlib import Path
import subprocess
import tempfile
import unittest

import docs_check


class Repository(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.TemporaryDirectory()
        self.root = Path(self.folder.name)
        self.git('init', '-q')
        self.git('config', 'user.email', 'a@example.com')
        self.git('config', 'user.name', 'A')
        self.write('.gitignore', '/build/\n')
        self.write('Makefile', '.PHONY: check\ncheck:\n\ttrue\nconfigure: x\n')
        self.write('src/town/shop.c', '/* Shop. */\nvoid open_town_shop(void)\n{\n}\n' + '\n' * 60 + 'void close_town_shop(void)\n{\n}\n')
        self.write('include/shop.h', 'typedef struct { int stock; } ShopRecord;\n')
        self.write('tools/helper.py', 'EXTRA = "--extra"\n')
        self.write('tools/run.py', "import helper\nparser.add_argument('--jobs')\nOUT = 'result_table.tsv'\n")
        self.write('config/names.tsv', '0x80010000\tfunc_80010000\topen_town_shop\twas called old_shop_entry_name\n')
        self.write('README.md', '# Game\n\nWhat it is.\n\n[guide](docs/guide.md)\n')
        self.write('docs/guide.md', '# Guide\n\nWhere to read.\n')

    def tearDown(self):
        self.folder.cleanup()

    def git(self, *args):
        subprocess.run(['git', '-C', str(self.root), *args], check=True, capture_output=True)

    def write(self, name, text):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding='utf-8')

    def found(self, text=None, **options):
        if text is not None:
            self.write('docs/guide.md', '# Guide\n\n' + text + '\n')
        self.git('add', '-A')
        return [(f.kind, f.token) for f in docs_check.run(self.root, **options)[1]]

    def test_clean(self):
        self.assertEqual(self.found(), [])

    def test_link(self):
        self.assertEqual(self.found('[a](gone.md) [b](../README.md#game) [c](../README.md#none)'),
                         [('link', 'gone.md'), ('link', '../README.md#none')])

    def test_link_to_untracked_file(self):
        self.write('build/out.txt', 'x\n')
        self.assertEqual(self.found('[a](../build/out.txt)'), [('link', '../build/out.txt')])

    def test_path(self):
        self.assertEqual(self.found('`src/town/shop.c`, `src/town/gone.c`, `src/*/shop.c`, `src/x*/shop.c`, `build/check.json`, '
                                    '`src/<folder>/x.c`, `town/shop.c`, `src/town/`'),
                         [('path', 'src/town/gone.c'), ('path', 'src/x*/shop.c')])

    def test_cited_line(self):
        self.assertEqual(self.found('`src/town/shop.c:2` and `src/town/shop.c:2-900`'), [('path', 'src/town/shop.c:2-900')])

    def test_names(self):
        self.assertEqual(self.found('`open_town_shop()`, `old_shop_entry_name`, `ShopRecord`, `GoneRecord`, `func_80010000`, '
                                    '`func_80010004`, `player_level`, `gone_call()`'),
                         [('name', 'old_shop_entry_name'), ('name', 'GoneRecord'), ('name', 'func_80010004'), ('name', 'gone_call')])

    def test_an_old_name_with_its_new_one(self):
        self.assertEqual(self.found('`open_town_shop_old` (now `open_town_shop`), `close_shop_door_old`, now `close_town_shop`'), [])
        self.assertEqual(self.found('`open_town_shop_old` is gone. It is now `open_town_shop`'), [('name', 'open_town_shop_old')])

    def test_a_value_of_a_ledger_row(self):
        self.write('ledger/casts.jsonl', '{"site": "old_cast_site_name", "retirement_kind": "conceptual_no_cast"}\n')
        self.assertEqual(self.found('`conceptual_no_cast` and `old_cast_site_name`'), [('name', 'old_cast_site_name')])

    def test_a_generator_that_still_writes_a_page_that_is_gone(self):
        self.write('tools/status.py', "NEXT = '[modules](docs/GONE.md) [guide](docs/guide.md)'\n")
        self.write('STATUS.md', '# Status\n\n[modules](docs/GONE.md) [guide](docs/guide.md)\n')
        self.git('add', '-A')
        _, found, notes = docs_check.run(self.root)
        self.assertEqual([(f.kind, f.page, f.token) for f in found], [('link', 'tools/status.py', 'docs/GONE.md')])
        self.assertEqual(notes, [])

    def test_a_generated_page_older_than_its_repaired_generator_is_a_note(self):
        self.write('tools/status.py', "NEXT = '[guide](docs/guide.md)'\n")
        self.write('STATUS.md', '# Status\n\n[modules](docs/GONE.md)\n')
        self.git('add', '-A')
        _, found, notes = docs_check.run(self.root)
        self.assertEqual(found, [])
        self.assertEqual([(f.kind, f.page, f.token) for f in notes], [('old', 'STATUS.md', 'docs/GONE.md')])

    def test_source_is_read_only_for_names_that_headers_and_tools_do_not_hold(self):
        self.write('src/town/other.c', 'int far_away_counter;\n')
        self.git('add', '-A')
        seen, read = [], docs_check.Path.read_bytes
        docs_check.Path.read_bytes = lambda path: seen.append(path.name) or read(path)
        self.addCleanup(setattr, docs_check.Path, 'read_bytes', read)
        tree = docs_check.Tree(self.root)
        self.assertEqual(docs_check.known(tree, {'ShopRecord', 'open_town_shop'}), {'ShopRecord', 'open_town_shop'})
        self.assertNotIn('other.c', seen)
        self.assertEqual(docs_check.known(tree, {'far_away_counter', 'no_such_counter'}), {'far_away_counter'})
        self.assertIn('other.c', seen)

    def test_output_a_tool_names(self):
        self.assertEqual(self.found('writes `result_table.tsv` and `other_table.tsv`'), [('name', 'other_table.tsv')])

    def test_command(self):
        text = ('```sh\npython3 tools/run.py --jobs 2 --extra --gone\npython3 tools/none.py\nnice -n 10 make check\n'
                'make nothing\nmake -j4\npython3 tools/run.py \\\n    --lost\n```\nand `python3 tools/run.py --bad`')
        self.assertEqual(self.found(text), [('command', 'tools/run.py --gone'), ('command', 'tools/none.py'),
                                            ('command', 'make nothing'), ('command', 'tools/run.py --lost'),
                                            ('command', 'tools/run.py --bad')])

    def test_label(self):
        self.assertEqual(self.found('[`open_town_shop`, `gone_town_shop`](../src/town/shop.c) '
                                    '[`close_town_shop`](../src/town/shop.c#L2) [`open_town_shop`](../src/town/shop.c#L4)'),
                         [('label', 'gone_town_shop'), ('label', 'close_town_shop'), ('name', 'gone_town_shop')])

    def test_orphan(self):
        self.write('docs/alone.md', '# Alone\n\nNobody links here.\n')
        self.assertEqual(self.found(), [('orphan', 'docs/alone.md')])

    def test_dated_records_are_not_read(self):
        self.write('docs/history/old.md', '`src/gone.c`\n')
        self.assertEqual(self.found(), [])

    def test_allow_list(self):
        self.assertEqual(self.found('`src/town/gone.c`', allow=[('docs/*', 'src/town/gone.c', 'why')]), [])
        self.assertEqual(self.found('text', allow=[('docs/*', 'src/town/gone.c', 'why')])[0][0], 'allow')

    def test_policy(self):
        self.write('docs/guide.md', '# Guide\n\nIt has 1,234 bytes and 57 files.\n\n<!-- generated:counts -->\n99 files\n'
                                    '<!-- /generated -->\n')
        self.git('add', '-A')
        notes = docs_check.run(self.root, with_policy=True)[2]
        self.assertEqual([(n.kind, n.token) for n in notes], [('count', '1,234'), ('count', '57')])

    def test_module_and_direct_command(self):
        self.assertEqual(self.found('```sh\npython3 -m unittest tools.run tools.gone\ntools/run.py --none\ntools/run.py --jobs 1\n```'),
                         [('command', 'tools.gone'), ('command', 'tools/run.py --none')])

    def test_two_names_at_one_address(self):
        self.write('config/names.tsv', '0x80010000\tfunc_80010000\topen_town_shop\tx\n'
                                       '0x80010000\tfunc_80010000\tdraw_dungeon_map_tile\tanother image\n')
        self.assertEqual(self.found('`draw_dungeon_map_tile` and `draw_dungeon_map_cell`'), [('name', 'draw_dungeon_map_cell')])

    def test_since(self):
        self.found('[`open_town_shop`](../src/town/shop.c) in `src/town/shop.c` runs `open_town_shop`, not `player_level`')
        self.git('commit', '-q', '-m', 'a')
        self.git('mv', 'src/town/shop.c', 'src/town/store.c')
        self.write('src/town/store.c', (self.root / 'src/town/store.c').read_text().replace('open_town_shop', 'enter_store'))
        self.write('config/names.tsv', '0x80010000\tfunc_80010000\tenter_store\tx\n')
        self.git('add', '-A')
        self.git('commit', '-q', '-m', 'b')
        reasons = [(f.kind, f.reason.split('; ')[-1]) for f in docs_check.run(self.root, since='HEAD^')[1]]
        self.assertEqual(reasons, [('link', 'now src/town/store.c'), ('path', 'now src/town/store.c'), ('name', 'now enter_store')])


if __name__ == '__main__':
    unittest.main()
