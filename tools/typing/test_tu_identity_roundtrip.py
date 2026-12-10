"""tu_identity roundtrip: the working tree goes back to REV for the snapshot and comes back byte- and mode-equal."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tools/typing')]
import tu_identity as T  # noqa: E402


def git(root, *argv):
    env = dict(os.environ, GIT_AUTHOR_NAME='t', GIT_AUTHOR_EMAIL='t@invalid',
               GIT_COMMITTER_NAME='t', GIT_COMMITTER_EMAIL='t@invalid')
    return subprocess.run(['git', *argv], cwd=root, env=env, check=True, capture_output=True, text=True).stdout.strip()


def tree_hash(root):
    """sha256 over the sorted (mode bits, path, content sha1) lines of src/ and include/, the way the remote proof's
    tree hash names a tree (its mode term is st_mode & 0o777)."""
    lines = []
    for top in ('src', 'include'):
        for path in sorted((Path(root) / top).rglob('*')):
            if path.is_file():
                lines.append('%o %s %s' % (path.stat().st_mode & 0o777, path.relative_to(root).as_posix(),
                                           hashlib.sha1(path.read_bytes()).hexdigest()))
    return hashlib.sha256('\n'.join(sorted(lines)).encode()).hexdigest()


class RoundtripTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = root = Path(self.tmp.name)
        old = os.umask(0o022)                     # the tree is checked out 0644, as a working root is
        try:
            for rel, text in {'src/a.c': 'int a;\n', 'src/b.c': 'int b;\n', 'src/d.c': 'int d;\n',
                              'include/h.h': 'extern int a;\n'}.items():
                (root / rel).parent.mkdir(parents=True, exist_ok=True)
                (root / rel).write_text(text)
            git(root, 'init', '-q')
            git(root, 'add', '-A')
            git(root, 'commit', '-qm', 'base')
            self.base = git(root, 'rev-parse', 'HEAD')
            (root / 'src/a.c').write_text('int a2;\n')
            (root / 'src/c.c').write_text('int c;\n')
            (root / 'src/d.c').unlink()
            git(root, 'add', '-A')
            git(root, 'commit', '-qm', 'batch')
            (root / 'include/h.h').write_text('extern int a2;\n')        # not committed yet
        finally:
            os.umask(old)
        self.umask = os.umask(0o002)              # the shell: git apply writes 0664
        self.addCleanup(os.umask, self.umask)

    def test_a_plain_git_apply_roundtrip_moves_the_tree_hash(self):
        # the fault: a revert-snapshot-reapply in a working root with git apply changed the mode bits
        before = tree_hash(self.root)
        patch = self.root.parent / (self.root.name + '.patch')
        self.addCleanup(patch.unlink, missing_ok=True)
        patch.write_text(subprocess.run(['git', 'diff', '--full-index', '--binary', self.base], cwd=self.root,
                                        capture_output=True, text=True, check=True).stdout)
        git(self.root, 'apply', '-R', str(patch))
        git(self.root, 'apply', str(patch))
        self.assertNotEqual(tree_hash(self.root), before)

    def test_the_roundtrip_shows_rev_and_restores_content_and_modes(self):
        before = tree_hash(self.root)
        patch = self.root.parent / (self.root.name + '.rt.patch')
        self.addCleanup(patch.unlink, missing_ok=True)
        with T.at_revision(self.root, self.base, patch) as changed:
            self.assertEqual(sorted(changed), ['include/h.h', 'src/a.c', 'src/c.c', 'src/d.c'])
            self.assertEqual((self.root / 'src/a.c').read_text(), 'int a;\n')
            self.assertEqual((self.root / 'include/h.h').read_text(), 'extern int a;\n')
            self.assertFalse((self.root / 'src/c.c').exists())
            self.assertEqual((self.root / 'src/d.c').read_text(), 'int d;\n')
        self.assertEqual(tree_hash(self.root), before)
        self.assertFalse((self.root / 'src/d.c').exists())
        self.assertEqual((self.root / 'include/h.h').read_text(), 'extern int a2;\n')

    def test_a_failure_inside_still_restores(self):
        before = tree_hash(self.root)
        patch = self.root.parent / (self.root.name + '.rt.patch')
        self.addCleanup(patch.unlink, missing_ok=True)
        with self.assertRaises(RuntimeError):
            with T.at_revision(self.root, self.base, patch):
                raise RuntimeError('snapshot failed')
        self.assertEqual(tree_hash(self.root), before)

    def test_an_untracked_source_is_refused_before_anything_is_touched(self):
        (self.root / 'src/new.c').write_text('int n;\n')
        before = tree_hash(self.root)
        with self.assertRaises(SystemExit) as caught:
            with T.at_revision(self.root, self.base, self.root.parent / (self.root.name + '.x.patch')):
                self.fail('the block must not run')
        self.assertIn('untracked files under src/include (first src/new.c)', str(caught.exception))
        self.assertEqual(tree_hash(self.root), before)

    def test_a_failed_reapply_names_the_restore_command(self):
        patch = self.root.parent / (self.root.name + '.rt.patch')
        self.addCleanup(patch.unlink, missing_ok=True)
        with self.assertRaises(SystemExit) as caught:
            with T.at_revision(self.root, self.base, patch):
                (self.root / 'src/a.c').write_text('int other;\n')     # the forward patch no longer applies
        self.assertIn('the tree stays at %s for src/ and include/; restore it with `git apply --binary %s`'
                      % (self.base, patch.resolve()), str(caught.exception))

    def test_the_command_line_needs_a_base(self):
        with self.assertRaises(SystemExit):
            T.main(['roundtrip', '--root', str(self.root), '--receipt', str(self.root.parent / 'r.jsonl')])


if __name__ == '__main__':
    unittest.main()
