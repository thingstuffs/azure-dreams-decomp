"""Tests for tools/lint/clone_maps.py and for the step of ledger_rekey.py that runs it."""
import contextlib
import io
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import clone_maps as M  # noqa: E402
import clone_sources as C  # noqa: E402
import ledger_rekey as K  # noqa: E402

DONOR = 'void f(void) { g_a = 1; g_b = g_a; }'
COPY = 'void h(void) { k_a = 1; k_b = k_a; }'
FAMILY = [{'donor': '0x1', 'row': 'r', 'copies': [{'address': '0x2', 'row': 'r', 'map': {'g_a': 'k_a', 'g_b': 'k_b'}}]}]


def side(donor, copy, table=None):
    texts = {'0x1': (donor, 'f'), '0x2': (copy, 'h')}

    def get(address, _row):
        text, name = texts[address]
        return C.definition_tokens(text, name), name, None
    get.table = table or {}
    return get


def text_of(families):
    return ''.join(json.dumps(f) + '\n' for f in families)


class Follow(unittest.TestCase):
    def follow(self, after, table=None, now=None):
        return M.follow(FAMILY, text_of(now or FAMILY), side(DONOR, COPY), side(*after, table))

    def map_of(self, text):
        return json.loads(text)['copies'][0]['map']

    def test_nothing_renamed_leaves_the_text_alone(self):
        self.assertEqual(self.follow((DONOR, COPY)), (text_of(FAMILY), [], []))

    def test_a_renamed_symbol_of_the_donor_takes_its_pair_along(self):
        text, done, refused = self.follow((DONOR.replace('g_a', 'score'), COPY))
        self.assertEqual((self.map_of(text), len(done), refused), ({'g_b': 'k_b', 'score': 'k_a'}, 1, []))

    def test_a_renamed_symbol_of_the_copy(self):
        text, _, refused = self.follow((DONOR, COPY.replace('k_b', 'total')))
        self.assertEqual((self.map_of(text), refused), ({'g_a': 'k_a', 'g_b': 'total'}, []))

    def test_another_symbol_at_one_use_is_no_rename(self):
        text, done, refused = self.follow((DONOR.replace('g_b = g_a', 'g_b = g_c'), COPY))
        self.assertEqual((text, done), (text_of(FAMILY), []))
        self.assertIn('not a rename', refused[0])

    def test_a_symbol_that_was_not_the_pair_is_refused(self):
        before = [dict(FAMILY[0], copies=[dict(FAMILY[0]['copies'][0], map={'g_b': 'k_b'})])]
        after = side(DONOR.replace('g_a', 'score'), COPY)
        _, done, refused = M.follow(before, text_of(before), side(DONOR, COPY), after)
        self.assertEqual(done, [])
        self.assertIn('were not a pair before', refused[0])

    def test_one_symbol_for_two_is_refused(self):
        _, done, refused = self.follow((DONOR.replace('g_a', 'one').replace('g_b', 'one'), COPY))
        self.assertEqual((done, len(refused)), ([], 1))

    def test_another_number_of_tokens_is_refused(self):
        _, done, refused = self.follow((DONOR.replace('= 1', '= 1 + 1'), COPY))
        self.assertEqual(done, [])
        self.assertIn('number of tokens', refused[0])

    def test_a_routine_that_is_gone_is_refused(self):
        def gone(address, row):
            raise LookupError('0x2: no row')
        gone.table = {}
        _, done, refused = M.follow(FAMILY, text_of(FAMILY), side(DONOR, COPY), gone)
        self.assertEqual((done, len(refused)), ([], 1))


class RekeyStep(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        for name in ('src', 'include', 'ledger', 'config'):
            (self.root / name).mkdir()
        self.ledger = self.root / 'ledger/clone_sources.jsonl'
        self.ledger.write_text('old\n')
        self.symbols = self.root / 'symbols.tsv'
        self.symbols.write_text('id\told_name\tnew_name\tscope_files\tmode\nR1\tg_a\tscore\t\tspelling_func\n')

    def rekey(self, answer, *options):
        said = io.StringIO()
        with patch.object(M, 'step', return_value=answer) as step, contextlib.redirect_stdout(said), \
                contextlib.redirect_stderr(said):
            code = K.main(['--root', str(self.root), '--symbols', str(self.symbols), *options])
        return code, said.getvalue(), step.call_count

    def test_the_maps_are_written_with_the_other_ledgers(self):
        code, _, _ = self.rekey(('new\n', ['0x2: g_a -> k_a'], []), '--base', 'HEAD', '--only', 'clones', '--write')
        self.assertEqual((code, self.ledger.read_text()), (0, 'new\n'))

    def test_check_reports_and_writes_nothing(self):
        code, said, _ = self.rekey(('new\n', ['0x2: g_a -> k_a'], []), '--base', 'HEAD', '--only', 'clones', '--check')
        self.assertEqual((code, self.ledger.read_text()), (1, 'old\n'))
        self.assertIn('ledger/clone_sources.jsonl', said)

    def test_a_refusal_writes_nothing(self):
        code, _, _ = self.rekey(('new\n', ['x'], ['0x3: why']), '--base', 'HEAD', '--only', 'clones', '--write')
        self.assertEqual((code, self.ledger.read_text()), (2, 'old\n'))

    def test_without_a_base_it_says_that_the_maps_were_not_looked_at(self):
        code, said, calls = self.rekey((None, [], []), '--only', 'fields', '--write')
        self.assertEqual((code, calls), (0, 0))
        self.assertIn('clones: not looked at', said)

    def test_a_tree_without_the_ledger(self):
        self.ledger.unlink()
        self.assertEqual(M.step(self.root, 'HEAD'), (None, [], []))


if __name__ == '__main__':
    unittest.main()
