#!/usr/bin/env python3
import json
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import names_paths


def row(evidence, name='run'):
    return f'0x80010000\tfunc_80010000\t{name}\t{evidence}\n'


class NamesPaths(unittest.TestCase):
    def found(self, text):
        return [r[3] for r in names_paths.gone(text, {'src/a/b.c', 'include/a.h'}.__contains__)]

    def test_paths_that_exist(self):
        self.assertEqual(self.found(row('src/a/b.c:12: adds; include/a.h')), [])

    def test_a_path_that_is_gone_once(self):
        self.assertEqual(self.found(row('src/a/old.c:1 and src/a/old.c:9: adds')), ['src/a/old.c'])

    def test_comments_and_short_rows(self):
        self.assertEqual(self.found('# src/a/old.c\nsrc/a/old.c\tx\n'), [])

    def test_words_around_a_path(self):
        self.assertEqual(self.found(row('(src/a/old.c), "include/gone.h"; x/src/a/other.c')), ['src/a/old.c', 'include/gone.h'])


class LedgerNames(unittest.TestCase):
    def tree(self, **renamed):
        """the ledger rows of a tree in which one thing of each kind has its present name, or the old one given here"""
        name = dict(record='PresentBody', routine='run_now', datum='clip_rect', reader='run_now', gone='src/a.c') | renamed
        root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        for path, text in {
                'include/a.h': 'typedef struct PresentBody { s32 x; } PresentBody;\nextern RECT clip_rect;\n',
                'src/a.c': 'void run_now(void) {}\n',
                'config/names.tsv': '0x80010000\tfunc_80010000\trun_now\tsrc/a.c: runs (renamed from run_then)\n',
                'ledger/pad_records.tsv': f"record\tfile\treason\n{name['record']}\tinclude/a.h\tunused\n",
                'ledger/bridge_casts.jsonl': json.dumps({'function': name['routine'], 'file': name['gone']}) + '\n',
                'ledger/coverage_regions.jsonl': json.dumps({'symbol': name['datum'], 'header': 'include/a.h'}) + '\n{"category": "x"}\n',
                names_paths.SPRITES: json.dumps({'readers': {name['reader']: '00'}})}.items():
            (root/path).parent.mkdir(parents=True, exist_ok=True)
            (root/path).write_text(text)
        return [(r[0], r[2]) for r in names_paths.names_gone(root)]

    def test_present_names(self):
        self.assertEqual(self.tree(), [])

    def test_a_record_that_was_renamed(self):
        self.assertEqual(self.tree(record='EarlierBody'), [('ledger/pad_records.tsv', 'EarlierBody')])

    def test_a_routine_that_was_renamed(self):
        self.assertEqual(self.tree(routine='run_then'), [('ledger/bridge_casts.jsonl', 'run_then')])

    def test_a_datum_that_was_renamed(self):
        self.assertEqual(self.tree(datum='texture_rect'), [('ledger/coverage_regions.jsonl', 'texture_rect')])

    def test_a_reader_whose_name_stands_only_as_the_earlier_one(self):
        self.assertEqual(self.tree(reader='run_then'), [(names_paths.SPRITES, 'run_then')])

    def test_a_file_that_is_gone_is_not_asked(self):
        self.assertEqual(self.tree(routine='run_then', gone='src/old.c'), [])


if __name__ == '__main__':
    unittest.main()
