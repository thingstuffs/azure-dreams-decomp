#!/usr/bin/env python3
"""Tests of tools/lint/callback_names.py: which calls of a table are seen, and that a row follows its renamed routine only."""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import bound_names as B  # noqa: E402
import callback_names as C  # noqa: E402

HEAD = 'monster\tindex\tname\tcount\treason'


class Calls(unittest.TestCase):
    def seen(self, text):
        return [m['table'] for m in C.called_tables(text)]

    def test_direct_call(self):
        self.assertEqual(self.seen('    handlers[actor->action_id](actor, position);\n}\n'), ['handlers'])

    def test_call_through_a_cast(self):
        self.assertEqual(self.seen('    ((Handler *)handlers)[actor->action_id](actor);\n}\n'), ['handlers'])

    def test_call_through_a_variable(self):
        self.assertEqual(self.seen('    action = handlers[actor->action_id];\n    action(actor);\n}\n'), ['handlers'])
        self.assertEqual(self.seen('    Handler action = (Handler)handlers[actor->action_id];\n    (*action)(actor);\n}\n'), ['handlers'])

    def test_an_entry_that_is_not_called_is_no_table_of_callbacks(self):
        self.assertEqual(self.seen('    frames = frame_counts[actor->action_id];\n    draw(frames);\n}\n'), [])

    def test_a_call_in_the_next_routine_does_not_count(self):
        self.assertEqual(self.seen('    action = handlers[actor->action_id];\n}\n\nvoid f(void) {\n    action(actor);\n}\n'), [])


class Renames(unittest.TestCase):
    def verdict(self, before, after, row_before, row_after, names_before='0x80010000\tf\told_name\n', names_after='0x80010000\tf\tnew_name\n'):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d); (root/'src').mkdir(); (root/'include').mkdir(); (root/'config').mkdir(); (root/'config/names.tsv').write_text(names_before); git = ['git', '-C', d, '-c', 'user.name=t', '-c', 'user.email=t@t', '-c', 'core.hooksPath=/dev/null']
            (root/'src/a.c').write_text(before); (root/'known.tsv').write_text('%s\n%s\n' % (HEAD, row_before))
            for c in (['init', '-q'], ['add', '-A'], ['commit', '-qm', 'a']): subprocess.run(git + c, check=True)
            (root/'src/a.c').write_text(after); (root/'config/names.tsv').write_text(names_after); (root/'known.tsv').write_text('%s\n%s\n' % (HEAD, row_after)); c = row_after.split('\t')
            return B.verdict(root, [(tuple(c[:3]), 'line')], 'known.tsv', 3, HEAD, 'HEAD', False, False, 2)[0]

    def test_the_row_follows_a_renamed_routine(self):
        self.assertEqual(self.verdict('void old_name(void) {}\n', 'void new_name(void) {}\n', 'metal\t0x16\told_name\t1\tr', 'metal\t0x16\tnew_name\t1\tr'), 0)

    def test_another_routine_that_stood_there_does_not_take_the_row(self):
        self.assertEqual(self.verdict('void old_name(void) {}\nvoid other(void) {}\n', 'void other(void) {}\n', 'metal\t0x16\told_name\t1\tr', 'metal\t0x16\tother\t1\tr'), 1)

    def test_the_old_routine_must_be_gone(self):
        self.assertEqual(self.verdict('void old_name(void) {}\n', 'void old_name(void) {}\nvoid new_name(void) {}\n', 'metal\t0x16\told_name\t1\tr', 'metal\t0x16\tnew_name\t1\tr'), 1)

    def test_one_put_right_and_another_made_wrong_is_new(self):
        self.assertEqual(self.verdict('void old_name(void) {}\nvoid good(void) {}\n', 'void right(void) {}\nvoid new_name(void) {}\n', 'metal\t0x16\told_name\t1\tr', 'metal\t0x16\tnew_name\t1\tr',
                                      '0x80010000\tf\told_name\n0x80020000\tg\tgood\n', '0x80010000\tf\tright\n0x80020000\tg\tnew_name\n'), 1)

    def test_a_row_of_another_index_is_new(self):
        self.assertEqual(self.verdict('void old_name(void) {}\n', 'void new_name(void) {}\n', 'metal\t0x16\told_name\t1\tr', 'metal\t0x12\tnew_name\t1\tr'), 1)


if __name__ == '__main__':
    unittest.main()
