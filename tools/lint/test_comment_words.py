"""comment_words.py: what counts as a listing or tool word, and which comments are new."""
import io, os, subprocess, sys, tempfile, unittest
from contextlib import redirect_stdout
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import comment_words as W

BAD = ['keep the lw before the sll', 'addiu $sp, $sp, -0x20', 'uses %lo(table) twice', 'left in $a0', 's2=tile, s4=tile * 16',
       'fills the delay slot', 'the absolute operand selects it', 'at DUNGEON +0x190EAD0', 'run python3 tools/x.py --write',
       'see ledger/names.jsonl', 'in /ho' 'me/me/x', 'another order (B20-298a)', 'bytes-20261221-m4', 'decision 74', 'MATCH: keep the store',
       'MECHANISM: x', 'Pin: y', 'one row per census', 'this translation unit', 'dungeon/func_80024000', 'sched1 region',
       'gcc keeps it', 'small gp-relative load', 'a relocation differs', 'inferred-strong', 'Original-file evidence: x', '-G 8']
GOOD = ['Adds the offset by hand; indexing the table does not match.', 'BYTES: without the loop that runs once, the compiler puts these statements in another order.',
        'Moves the actor and returns zero.', 'move the camera, or stop', 'the relocation task moves an object', 'a 24-byte stride', '0x80024000',
        'Functions defined in src/dungeon/func_81284460.c.', 'each row\'s colour', 'v0..v3 in, v15 out', 'reads the row and the column', 'F1-3 is the third floor',
        '2026-12-22', 'sub-tile offset', 'b = the blue part', 'opcode 0x4C', 'Set or clear bit 0x20000000', 'add or subtract', 'raw input']


class Words(unittest.TestCase):
    def test_bad(self):
        for t in BAD:
            self.assertTrue(W.hits(t), t)

    def test_good(self):
        for t in GOOD:
            self.assertEqual(W.hits(t), [], t)

    def test_flat_and_strings(self):
        text = 'char *s = "/* lw */";\n/* one\n * two\n */\nint a; // three\n'
        self.assertEqual(W.comments(text), [(2, 'one two'), (5, 'three')])


class Patch(unittest.TestCase):
    def test_only_added(self):
        p = ('diff --git a/src/a.c b/src/a.c\n--- a/src/a.c\n+++ b/src/a.c\n@@ -1,3 +1,4 @@\n /* keeps the lw here */\n'
             '-/* old jal */\n+/* fills the delay slot */\n+/* plain words */\n int a;\n'
             '@@ -20,2 +21,3 @@\n  * tail of a comment\n+ * that names $a0\n  */\n')
        got = W.check_patch(p)
        self.assertEqual([(f, t) for f, _, t, _ in got], [('src/a.c', 'fills the delay slot'), ('src/a.c', 'tail of a comment that names $a0')])

    def test_moved_comment_is_not_new(self):
        p = ('--- a/src/a.c\n+++ b/src/a.c\n@@ -1,1 +1,0 @@\n-/* old jal */\n--- a/src/b.c\n+++ b/src/b.c\n@@ -1,0 +1,1 @@\n+/* old jal */\n')
        self.assertEqual(W.check_patch(p), [])


class Tree(unittest.TestCase):
    def test_base(self):
        with tempfile.TemporaryDirectory() as d:
            r = Path(d)
            (r/'src').mkdir()
            (r/'src/a.c').write_text('/* the lw stays */\nint a;\n')
            g = lambda *a: subprocess.run(['git', '-C', d, '-c', 'user.name=t', '-c', 'user.email=t@invalid', *a], check=True, capture_output=True)
            g('init', '-q'); g('add', '-A'); g('commit', '-qm', 'x')
            run = lambda *a: self.run_main('--root', d, *a)
            self.assertEqual(run('--base', 'HEAD')[0], 0)
            self.assertEqual(run('--strict')[0], 1)
            (r/'src/b.c').write_text('/* the lw stays */\n/* a new jal */\nint b;\n')
            code, text = run('--base', 'HEAD')
            self.assertEqual(code, 1)
            self.assertIn('NEW src/b.c:2', text)
            self.assertNotIn('NEW src/b.c:1', text)

    def run_main(self, *a):
        out = io.StringIO()
        with redirect_stdout(out):
            code = W.main(list(a))
        return code, out.getvalue()


if __name__ == '__main__':
    unittest.main()
