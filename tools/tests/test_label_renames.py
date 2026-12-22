"""Tests of tools/lint/label_renames.py: BASE's listed union follows the rename of its own member, and nothing else does."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/lint'))
import debt_check as D  # noqa: E402
import label_renames as L  # noqa: E402

H = 'include/shared/r.h'
UNION = 'union { int value; Halves halves; unsigned char bytes[4]; void *address; struct Node *nodes[1]; } '
RECORD = 'typedef struct Halves { short low; short high; } Halves;\nstruct Node;\ntypedef struct Rec {\n%s} Rec;\n'
PLAIN = '    int first;\n    ' + UNION + 'unk_04;\n    int last;\n'


class Follow(unittest.TestCase):
    def run_case(self, after, before=PLAIN, extra=None, listed=('Rec.unk_04#1',)):
        with tempfile.TemporaryDirectory() as td:
            def git(*a):
                return subprocess.run(['git', '-C', td, '-c', 'user.name=t', '-c', 'user.email=t@invalid', *a], check=True, capture_output=True, text=True).stdout
            path = Path(td) / H
            path.parent.mkdir(parents=True)
            git('init', '-q')
            path.write_text(RECORD % before)
            git('add', '-A')
            git('commit', '-qm', 'base')
            base = git('rev-parse', 'HEAD').strip()
            path.write_text((RECORD % after) + (extra or ''))
            git('add', '-A')
            git('commit', '-qm', 'change', '--allow-empty')
            old = dict(schema_version=3, bad_label_sites=['%s::%s' % (H, s) for s in listed], by_class={'goto': 1})
            text = json.dumps(old)
            new, moved = L.follow(old, td, base)
            self.assertEqual(json.dumps(old), text)
            self.assertEqual({k: v for k, v in new.items() if k != 'bad_label_sites'}, {k: v for k, v in old.items() if k != 'bad_label_sites'})
            self.assertEqual(len(new['bad_label_sites']), len(listed))
            return [s.split('::')[1] for s in new['bad_label_sites']], len(moved)

    def refused(self, *a, **k):
        listed = list(k.get('listed', ('Rec.unk_04#1',)))
        self.assertEqual(self.run_case(*a, **k), (listed, 0))

    def test_the_rename_of_the_member(self):
        self.assertEqual(self.run_case(PLAIN.replace('unk_04', 'data')), (['Rec.data#1'], 1))

    def test_renamed_arms_and_neighbours_and_an_arm_less(self):
        after = PLAIN.replace('unk_04', 'data').replace('int first', 'int count').replace('int value', 'int height')
        self.assertEqual(self.run_case(after), (['Rec.data#1'], 1))
        self.assertEqual(self.run_case(after.replace('Halves halves; ', '')), (['Rec.data#1'], 1))

    def test_nothing_changed(self):
        self.refused(PLAIN)

    def test_a_second_union_in_the_record(self):
        self.refused(PLAIN + '    ' + UNION + 'data;\n')                                                     # the old one stands
        after = PLAIN.replace('unk_04', 'data').replace('int last;', UNION + 'other;')
        self.assertEqual(self.run_case(after), (['Rec.data#1'], 1))                                           # only the renamed one

    def test_another_offset(self):
        self.refused('    int first;\n    int last;\n    ' + UNION + 'data;\n')
        self.refused('    short first;\n    char pad[6];\n    ' + UNION + 'data;\n    int last;\n')

    def test_one_arm_more(self):
        self.refused(PLAIN.replace('unk_04', 'data').replace('int value;', 'int value; int height;'))         # a new reason too
        self.refused(PLAIN.replace('unk_04', 'data').replace('int value;', 'int value; short part;'))         # the same reasons

    def test_an_arm_of_another_type(self):
        for a, b in (('int value', 'unsigned int value'), ('bytes[4]', 'bytes[2]'), ('void *address', 'void *(*address)(int)'),
                     ('Halves halves', 'struct { short low; short high; } halves'), ('struct Node *nodes[1]', 'struct Node *nodes[2]')):
            self.refused(PLAIN.replace('unk_04', 'data').replace(a, b))

    def test_an_old_site_that_still_stands(self):
        self.refused(PLAIN.replace('unk_04', 'data').replace('int last;', UNION + 'unk_04;'))

    def test_a_new_reason(self):
        before = PLAIN.replace('int value;', 'int value; short *u;').replace('int value; short *u;', 'int value;')
        self.refused(before.replace('unk_04', 'data').replace('int value', 'int u'))                          # signed_u: the arm types are the same

    def test_another_record(self):
        self.refused('    int first;\n    int gone;\n    int last;\n', extra='typedef struct Rec2 { int first; ' + UNION + 'data; } Rec2;\n')

    def test_an_unlisted_union(self):
        self.refused(PLAIN.replace('unk_04', 'data'), listed=())

    def test_a_name_that_was_taken(self):
        self.refused('    int first;\n    ' + UNION + 'data;\n    int last;\n',
                     before='    int first;\n    ' + UNION + 'unk_04;\n    ' + UNION + 'data;\n')

    def test_no_layout_no_rename(self):
        real, L.offset = L.offset, lambda *a: None
        try:
            self.refused(PLAIN.replace('unk_04', 'data'))
        finally:
            L.offset = real

    def test_the_names_are_those_of_the_debt_check(self):
        for rel in ('include/shared/entity.h',):
            text = (ROOT / rel).read_text(errors='replace')
            sites = {r['site'].split('::', 1)[1] for r in D.union_sites(rel, text)[1]}
            self.assertTrue(sites)
            self.assertEqual({i for i, u in L.unions(rel, text).items() if u['reasons']}, sites)


if __name__ == '__main__':
    unittest.main()
