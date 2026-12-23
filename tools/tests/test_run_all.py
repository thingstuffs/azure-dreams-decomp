"""tools/tests/run_all.sh: which files it runs, how it reports each outcome and when it fails."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
PASSES = 'def test_a():\n    pass\n'
FAILS = 'def test_a():\n    assert 1 == 2\n'


@unittest.skipUnless((ROOT / '.venv/bin/python').is_file(), '.venv/ (made by tools/setup.sh) is not here')
class RunAll(unittest.TestCase):
    def run_all(self, files, known=()):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        root = Path(temp.name)
        files = {'tools/tests/test_good.py': PASSES, **files}
        files['tools/tests/known_failures.tsv'] = ''.join('\t'.join(k) + '\n' for k in known)
        for name, text in files.items():
            (root / name).parent.mkdir(parents=True, exist_ok=True)
            (root / name).write_text(text)
        shutil.copy(ROOT / 'tools/tests/run_all.sh', root / 'tools/tests/run_all.sh')
        (root / '.venv').symlink_to((ROOT / '.venv').resolve())
        subprocess.run(['git', 'init', '-q', '.'], cwd=root, check=True)
        subprocess.run(['git', 'add', 'tools'], cwd=root, check=True)
        r = subprocess.run(['bash', 'tools/tests/run_all.sh', '-j', '2'], cwd=root, capture_output=True, text=True)
        return r.returncode, r.stdout + r.stderr

    def test_all_pass(self):
        rc, out = self.run_all({})
        self.assertEqual(rc, 0, out)
        self.assertRegex(out, r'^1 files, 0 failed, 0 accepted')

    def test_a_failure_names_the_file_and_the_test(self):
        rc, out = self.run_all({'tools/x/test_bad.py': FAILS})
        self.assertEqual(rc, 1)
        self.assertIn('FAIL     tools/x/test_bad.py: 1 failed', out)
        self.assertIn('FAILED tools/x/test_bad.py::test_a', out)

    def test_known_failures_do_not_fail_the_run(self):
        rc, out = self.run_all({'tools/x/test_bad.py': FAILS, 'tools/x/test_none.py': 'X = 1\n'},
                               [('tools/x/test_bad.py', 'known', 'reason', 'owner'),
                                ('tools/x/test_none.py', 'no-tests', 'reason', 'owner')])
        self.assertEqual(rc, 0, out)
        self.assertIn('KNOWN    tools/x/test_bad.py: reason (owner)', out)
        self.assertIn('0 failed, 2 accepted', out)

    def test_a_file_without_tests_fails_unless_listed(self):
        rc, out = self.run_all({'tools/x/test_none.py': 'X = 1\n'})
        self.assertEqual(rc, 1)
        self.assertIn('test_none.py: holds no test', out)

    def test_stale_lines_are_reported(self):
        rc, out = self.run_all({}, [('tools/tests/test_good.py', 'known', 'reason', 'owner'),
                                    ('tools/gone.py', 'known', 'reason', 'owner')])
        self.assertEqual(rc, 0, out)
        self.assertIn('STALE    tools/tests/test_good.py', out)
        self.assertIn('STALE    tools/gone.py', out)

    def test_a_missing_input_is_reported_and_passes(self):
        rc, out = self.run_all({'tools/x/test_in.py': 'import unittest\nraise unittest.SkipTest("disc/ is not here")\n'})
        self.assertEqual(rc, 0, out)
        self.assertIn('ABSENT   disc/ is not here: tests skipped in 1 files', out)

    def test_a_test_that_writes_into_the_tree_fails_the_run(self):
        rc, out = self.run_all({'tools/x/test_w.py': 'def test_a():\n    open("tools/left.txt", "w").close()\n'})
        self.assertEqual(rc, 1)
        self.assertIn('CHANGED  ?? tools/left.txt', out)

    def test_vendored_assembler_tests_are_left_out(self):
        rc, out = self.run_all({'tools/maspsx/aspsx/test_v.py': FAILS})
        self.assertEqual(rc, 0, out)


if __name__ == '__main__':
    unittest.main()
