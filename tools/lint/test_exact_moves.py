"""exact_moves: the one definition of an exact file move (LL8), and BASE's debt allowances following it.

    python3 -m unittest tools.lint.test_exact_moves
"""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import exact_moves as E  # noqa: E402

STUB = 'void f(void) {\n}\n'


def git(root, *args):
    env = dict(os.environ, GIT_AUTHOR_NAME='t', GIT_AUTHOR_EMAIL='t@invalid',
               GIT_COMMITTER_NAME='t', GIT_COMMITTER_EMAIL='t@invalid')
    return subprocess.run(['git', *args], cwd=root, env=env, check=True, capture_output=True, text=True).stdout


class Repo(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        git(self.root, 'init', '-q')
        self.write({'src/town/func_80001000.c': 'int a(void) { return 1; }\n', 'src/town/func_80001004.c': STUB,
                    'src/town/func_80001008.c': STUB, 'src/town/keep.c': 'int k;\n', 'src/town/other.c': 'int o;\n'})
        self.base = self.commit()

    def write(self, files):
        for rel, text in files.items():
            p = self.root / rel
            if text is None:
                p.unlink()
                continue
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text(text)

    def mv(self, old, new):
        (self.root / new).parent.mkdir(parents=True, exist_ok=True)
        git(self.root, 'mv', old, new)

    def commit(self):
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'c')
        return git(self.root, 'rev-parse', 'HEAD').strip()

    def table(self, *rows):
        return {E.TABLE: 'old_path\tnew_path\n' + ''.join('%s\t%s\n' % r for r in rows)}


class TableTests(unittest.TestCase):
    def test_pairing_must_be_one_to_one(self):
        for text, why in (('old_path\tnew_path\nsrc/a/x.c\tsrc/a/y.c\nsrc/a/x.c\tsrc/a/z.c\n', 'twice'),
                          ('old_path\tnew_path\nsrc/a/x.c\tsrc/a/y.c\nsrc/a/w.c\tsrc/a/y.c\n', 'twice'),
                          ('old_path\tnew_path\nsrc/a/w.c\tsrc/a/x.c\nsrc/a/x.c\tsrc/a/y.c\nsrc/a/y.c\tsrc/a/x2.c\nsrc/a/x2.c\tsrc/a/w.c\n', 'circle'),
                          ('old_path\tnew_path\nsrc/a/x.c\tsrc/a/y.c\nsrc/a/y.c\tsrc/a/x.c\n', 'circle: src/a/x.c -> src/a/y.c -> src/a/x.c'),
                          ('old_path\tnew_path\nsrc/a/x.c\t../y.c\n', 'unsafe'),
                          ('old_path\tnew_path\nsrc/a/x.c\tsrc/a/x.c\n', 'identical'),
                          ('from\tto\nsrc/a/x.c\tsrc/a/y.c\n', 'header lacks')):
            with self.assertRaisesRegex(E.MoveTableError, why):
                E.read_table(text)
        self.assertEqual(len(E.read_table('old_path\tnew_path\nsrc/a/x.c\tsrc/a/y.c\nsrc/a/y.c\tsrc/a/z.c\n')), 2)       # it moved twice
        self.assertEqual(E.read_table('# c\nold_path\tnew_path\n\nsrc/a/x.c\tsrc/a/y.c\n'), [('src/a/x.c', 'src/a/y.c')])


class MoveSetTests(Repo):
    def test_exact_move_is_in_p(self):
        self.mv('src/town/func_80001000.c', 'src/town/scene/a.c')
        self.write(self.table(('src/town/func_80001000.c', 'src/town/scene/a.c')))
        self.commit()
        self.assertEqual(E.exact_moves(self.root, self.base), {'src/town/func_80001000.c': 'src/town/scene/a.c'})
        self.assertEqual(E.map_back(E.exact_moves(self.root, self.base)), {'src/town/scene/a.c': 'src/town/func_80001000.c'})
        self.assertEqual(E.added_rows(self.root, self.base), [('src/town/func_80001000.c', 'src/town/scene/a.c')])

    def test_move_with_an_edit_is_not(self):
        self.mv('src/town/func_80001000.c', 'src/town/scene/a.c')
        self.write({'src/town/scene/a.c': 'int a(void) { return 2; }\n'})
        self.write(self.table(('src/town/func_80001000.c', 'src/town/scene/a.c')))
        self.commit()
        moves, refused = E.explain(self.root, self.base)
        self.assertEqual(moves, {})
        self.assertEqual(refused, [('src/town/func_80001000.c', 'src/town/scene/a.c', 'the bytes differ')])

    def test_equal_bytes_without_a_table_row_are_not(self):
        self.mv('src/town/func_80001000.c', 'src/town/scene/a.c')
        self.commit()
        self.assertEqual(E.exact_moves(self.root, self.base), {})

    def test_the_table_pairs_files_of_equal_bytes(self):
        # two identical stubs: blob equality alone could not pair them; the reviewed table does
        self.mv('src/town/func_80001004.c', 'src/town/scene/first_stub.c')
        self.mv('src/town/func_80001008.c', 'src/town/scene/second_stub.c')
        self.write(self.table(('src/town/func_80001004.c', 'src/town/scene/first_stub.c'),
                              ('src/town/func_80001008.c', 'src/town/scene/second_stub.c')))
        self.commit()
        self.assertEqual(E.exact_moves(self.root, self.base), {'src/town/func_80001004.c': 'src/town/scene/first_stub.c',
                                                               'src/town/func_80001008.c': 'src/town/scene/second_stub.c'})

    def test_existing_paths_kept_or_reused_are_not_moves(self):
        # a swap of two existing paths, and a move whose old path holds a new file: neither side is a whole delete/add
        self.write({'src/town/keep.c': 'int o;\n', 'src/town/other.c': 'int k;\n'})
        self.mv('src/town/func_80001000.c', 'src/town/scene/a.c')
        self.write({'src/town/func_80001000.c': 'int b;\n'})
        self.write(self.table(('src/town/keep.c', 'src/town/other.c'), ('src/town/func_80001000.c', 'src/town/scene/a.c')))
        self.commit()
        moves, refused = E.explain(self.root, self.base)
        self.assertEqual(moves, {})
        self.assertEqual(sorted(r[2] for r in refused), ['BASE..HEAD does not delete src/town/func_80001000.c',
                                                         'BASE..HEAD does not delete src/town/keep.c'])

    A, B, C = 'src/town/func_80001000.c', 'src/town/scene/a.c', 'src/town/scene/set_a.c'

    def moved_twice(self, edit=None):
        """(the commit between the two moves)"""
        self.mv(self.A, self.B); self.write(self.table((self.A, self.B)))
        between = self.commit()
        self.mv(self.B, self.C); self.write(self.table((self.A, self.B), (self.B, self.C)))
        self.write(edit or {})
        self.commit()
        return between

    def strict(self, base):
        return subprocess.run([sys.executable, str(HERE / 'exact_moves.py'), base, '--root', str(self.root), '--strict'], capture_output=True, text=True)

    def test_a_file_that_moved_twice(self):
        between = self.moved_twice()
        self.assertEqual(E.explain(self.root, self.base), ({self.A: self.C}, []))
        self.assertEqual(E.exact_moves(self.root, between), {self.B: self.C})
        self.assertEqual(E.exact_moves(self.root, self.base, between), {self.A: self.B})
        self.assertEqual(E.added_rows(self.root, between), [(self.B, self.C)])
        for base in (self.base, between):
            self.assertEqual(self.strict(base).returncode, 0, self.strict(base).stderr)

    def test_a_middle_path_that_stands_again_is_no_way(self):
        between = self.moved_twice({self.B: 'int new;\n'})
        self.assertEqual(E.exact_moves(self.root, self.base), {})
        self.assertEqual(E.exact_moves(self.root, between), {})
        for base in (self.base, between):
            self.assertEqual(self.strict(base).returncode, 1)

    def test_a_file_that_moved_twice_with_an_edit(self):
        between = self.moved_twice({self.C: 'int a(void) { return 2; }\n'})
        self.assertEqual(E.exact_moves(self.root, self.base), {})
        self.assertEqual(E.explain(self.root, self.base)[1][0], (self.A, self.B, 'the bytes differ'))
        self.assertEqual(E.explain(self.root, between)[1], [(self.A, self.B, 'BASE..HEAD does not delete ' + self.A), (self.B, self.C, 'the bytes differ')])

    def test_a_first_path_that_stands_again_is_no_move(self):
        self.moved_twice({self.A: 'int new;\n'})
        self.assertEqual(E.exact_moves(self.root, self.base), {})

    def test_the_debt_goes_from_the_first_path_to_the_last(self):
        self.moved_twice()
        after, moved = E.rekey_debt_baseline(baseline(src__town__func_80001000=2), E.exact_moves(self.root, self.base))
        self.assertEqual((moved, list(after['by_file']['src/town/scene'])), ([self.A], ['set_a.c']))

    def test_a_mode_change_is_not(self):
        self.mv('src/town/func_80001000.c', 'src/town/scene/a.c')
        os.chmod(self.root / 'src/town/scene/a.c', 0o755)
        self.write(self.table(('src/town/func_80001000.c', 'src/town/scene/a.c')))
        self.commit()
        self.assertEqual(E.explain(self.root, self.base)[1][0][2], 'the file mode differs')

    def test_strict_cli(self):
        self.mv('src/town/func_80001000.c', 'src/town/scene/a.c')
        self.mv('src/town/func_80001004.c', 'src/town/scene/b.c')
        self.write({'src/town/scene/b.c': STUB + '/* edit */\n'})
        self.write(self.table(('src/town/func_80001000.c', 'src/town/scene/a.c'), ('src/town/func_80001004.c', 'src/town/scene/b.c')))
        self.commit()
        run = lambda *a: subprocess.run([sys.executable, str(HERE / 'exact_moves.py'), self.base, '--root', str(self.root), *a],
                                        capture_output=True, text=True)
        loose, strict = run('--json'), run('--strict')
        self.assertEqual(loose.returncode, 0)
        self.assertEqual(json.loads(loose.stdout), {'src/town/func_80001000.c': 'src/town/scene/a.c'})
        self.assertEqual(strict.returncode, 1)
        self.assertIn('not a move: src/town/func_80001004.c -> src/town/scene/b.c: the bytes differ', strict.stderr)


def baseline(**files):
    row = lambda n: [10, {'<global>': [10, n]}]
    by_file = {}
    for rel, n in files.items():
        d, name = rel.replace('__', '/').rsplit('/', 1)
        by_file.setdefault(d, {})[name + '.c'] = row(n)
    return {'by_class': {'local_externs': sum(files.values())}, 'by_file': by_file, 'classes': ['local_externs'],
            'bad_label_sites': ['include/x.h::S.f#1'], 'schema_version': 3}


class DebtRekeyTests(unittest.TestCase):
    MOVES = {'src/town/func_80001000.c': 'src/town/scene/a.c'}

    def test_rows_follow_the_moves_only(self):
        before = baseline(src__town__func_80001000=2, src__town__keep=1)
        after, moved = E.rekey_debt_baseline(before, dict(self.MOVES, **{'src/town/no_row.c': 'src/town/scene/n.c'}))
        self.assertEqual(moved, ['src/town/func_80001000.c'])
        self.assertEqual(after['by_file'], {'src/town': {'keep.c': [10, {'<global>': [10, 1]}]},
                                            'src/town/scene': {'a.c': [10, {'<global>': [10, 2]}]}})
        self.assertEqual({k: v for k, v in after.items() if k != 'by_file'}, {k: v for k, v in before.items() if k != 'by_file'})
        self.assertEqual(E.check_debt_rekey(before, after, self.MOVES), [])

    def test_an_emptied_folder_goes(self):
        before = baseline(src__town__func_80001000=2, src__dungeon__x=1)
        after, _ = E.rekey_debt_baseline(before, self.MOVES)
        self.assertEqual(sorted(after['by_file']), ['src/dungeon', 'src/town/scene'])

    def test_an_occupied_destination_refuses(self):
        before = baseline(src__town__func_80001000=2, src__town__keep=1)
        with self.assertRaisesRegex(E.DebtRekeyError, 'destination src/town/keep.c already has a debt row'):
            E.rekey_debt_baseline(before, {'src/town/func_80001000.c': 'src/town/keep.c'})

    def test_check_names_every_other_change(self):
        before = baseline(src__town__func_80001000=2, src__town__keep=1)
        after, _ = E.rekey_debt_baseline(before, self.MOVES)
        grown = json.loads(json.dumps(after))
        grown['by_file']['src/town/scene']['a.c'] = [10, {'<global>': [10, 3]}]
        self.assertTrue(any('row changed' in p for p in E.check_debt_rekey(before, grown, self.MOVES)))
        other = json.loads(json.dumps(after))
        other['by_class']['local_externs'] += 1
        self.assertIn('by_class changed', E.check_debt_rekey(before, other, self.MOVES))
        unmoved = json.loads(json.dumps(before))
        self.assertTrue(E.check_debt_rekey(before, unmoved, self.MOVES))
        extra = json.loads(json.dumps(after))
        extra['by_file']['src/town']['keep.c'] = [10, {'<global>': [10, 4]}]
        self.assertTrue(any('did not move changed' in p for p in E.check_debt_rekey(before, extra, self.MOVES)))


if __name__ == '__main__':
    unittest.main()
