#!/usr/bin/env python3
"""compile_memo: a capture answered from the store equals one compiled afresh, and only what changed runs again."""
import os
from pathlib import Path
import shutil
import sqlite3
import sys
import tempfile
import unittest
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent)]
import compile_memo as M  # noqa: E402
import tu_identity as T  # noqa: E402

REAL = HERE.parents[1]
FILES = {
    'include/base.h': '#ifndef BASE_H\n#define BASE_H\nstruct Base { int a; int b; };\n#endif\n',
    'include/labels.inc': '.macro label name\n\\name:\n.endm\n',
    'src/one/a.c': '#include "base.h"\n__asm__(".include \\"include/labels.inc\\"\\n");\n'
                   'extern int other();\nint first(struct Base *p) { return p->b + other(p->a); }\n',
    'src/one/b.c': 'int second(int x) { switch (x) { case 1: return 5; case 2: return 9; case 3: return 2; '
                   'case 4: return 7; case 5: return 1; } return x * 3; }\n',
    'config/names.tsv': 'town\tfunc_80010000\tfirst\n',
    'config/noreturn_syms.town.txt': '', 'config/sibcall_syms.town.txt': '',
    'config/noreturn_syms.txt': '', 'config/sibcall_syms.txt': '',
}
RECIPE = {'kind': 'row', 'container': 'town', 'cell': '2.7.2', 'flags': ['-G0'], 'asflags': [], 'row_id': 'x'}


@unittest.skipUnless((REAL/'toolchain/compilers/gcc-2.7.2/gcc').exists() and shutil.which('mipsel-linux-gnu-as')
                     and (REAL/'.venv/bin/python').exists(), 'needs the compilers')
class MemoTest(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        self.addCleanup(self.dir.cleanup)
        self.root = self.checkout('root')
        env = mock.patch.dict(os.environ, {'AZURE_COMPILE_MEMO': self.dir.name + '/memo', 'AZURE_COMPILE_MEMO_AUDIT': '0'})
        env.start()
        self.addCleanup(env.stop)
        while M.steered(os.environ):            # the caller's own import path would switch the store off
            del os.environ[M.steered(os.environ)]

    def checkout(self, name):
        root = Path(self.dir.name).resolve()/name
        for rel, text in FILES.items():
            self.write(rel, text, root)
        for link in ('tools', 'toolchain', '.venv'):
            (root/link).symlink_to(REAL/link)
        return root

    def write(self, rel, text, root=None):
        path = (root or self.root)/rel
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)

    def ask(self, root=None, units=('src/one/a.c', 'src/one/b.c')):
        """The records through the store, checked against plain captures; self.did counts the steps."""
        root = root or self.root
        tasks = [(str(root), u, RECIPE, True) for u in units]
        self.notes = []
        got = M.captures(root, T._capture, tasks, 2, log=self.notes.append)
        self.assertEqual(got, [T._capture(t) for t in tasks])
        steps = next((n for n in self.notes if n.startswith('steps: ')), 'steps: ;')
        self.did = {k: int(n) for k, n in (x.rsplit(' ', 1) for x in steps[7:].split(';')[0].split(', ') if x)}
        return got

    def test_second_run_compiles_nothing(self):
        first = self.ask()
        self.assertNotIn('error', first[0])
        self.assertEqual(self.did.get('gcc run'), 2)
        self.assertEqual(self.ask(), first)
        self.assertEqual(self.did, {'gcc kept': 2, 'ccproc kept': 2, 'maspsx kept': 4})

    def test_cold_and_warm_processes_agree(self):
        warm = self.ask()
        self.assertEqual(self.did.get('warm'), 6)
        with mock.patch.dict(os.environ, {'AZURE_COMPILE_WARM': '0', 'AZURE_COMPILE_MEMO': self.dir.name + '/other'}):
            self.assertEqual(self.ask(), warm)
            self.assertNotIn('warm', self.did)

    def test_another_checkout_shares_the_entries(self):
        first = self.ask()
        self.assertEqual(self.ask(self.checkout('second')), first)
        self.assertEqual(self.did, {'gcc kept': 2, 'ccproc kept': 2, 'maspsx kept': 4})

    def test_header_edit_without_effect_runs_only_gcc(self):
        first = self.ask()
        self.write('include/base.h', FILES['include/base.h'].replace('int b;', 'int b; int c;'))
        self.assertEqual(self.ask(), first)
        self.assertEqual(self.did, {'gcc kept': 1, 'gcc run': 1, 'ccproc kept': 2, 'maspsx kept': 4})

    def test_header_edit_with_effect(self):
        first = self.ask()
        self.write('include/base.h', FILES['include/base.h'].replace('int a;', 'short a;'))
        self.assertNotEqual(self.ask()[0], first[0])

    def test_new_header_that_answers_first(self):
        first = self.ask()
        self.write('src/one/base.h', 'struct Base { int b; int a; };\n')
        self.assertNotEqual(self.ask()[0]['raw_sha256'], first[0]['raw_sha256'])

    def test_name_table(self):
        first = self.ask()
        self.write('config/names.tsv', FILES['config/names.tsv'] + 'town\tfunc_80010004\tunused\n')
        self.assertEqual(self.ask(), first)
        self.assertEqual(self.did['ccproc kept'], 2)
        self.write('config/names.tsv', FILES['config/names.tsv'] + 'town\tfunc_80010004\tother\n')
        self.assertNotEqual(self.ask()[0], first[0])

    def test_evidence_table_and_assembler_include(self):
        self.ask()
        self.write('config/noreturn_syms.town.txt', 'other\n')
        self.ask()
        self.assertEqual(self.did.get('maspsx kept', 0), 0)
        self.write('include/labels.inc', FILES['include/labels.inc'] + '.macro more\n.endm\n')
        self.ask()
        self.assertEqual(self.did['maspsx kept'], 2)

    def test_unusual_include_is_not_kept(self):
        self.write('src/one/a.c', FILES['src/one/a.c'].replace('.include', '.if 1\\n .include').replace('inc\\"\\n', 'inc\\"\\n.endif\\n'))
        self.write('include/labels.inc', '.macro take name\n.include "\\name"\n.endm\n')
        self.ask()
        self.ask()
        self.assertEqual(self.did.get('maspsx not kept'), 2)

    def test_failed_compile_is_not_kept(self):
        self.write('src/one/b.c', 'int second( { }\n')
        for _ in range(2):
            self.assertIn('error', self.ask()[1])
            self.assertEqual(self.did.get('gcc run', 0) >= 1, True)

    def test_time_macro_is_not_kept(self):
        self.write('include/base.h', FILES['include/base.h'] + '#define WHEN __TIME__\n')
        self.ask()
        self.ask()
        self.assertEqual(self.did.get('gcc not kept'), 1)

    def test_steering_variable_turns_it_off(self):
        self.ask()
        with mock.patch.dict(os.environ, {'MASPSX_GP_LIMIT_FROM_CC1': '1'}):
            self.ask()
            self.assertFalse([k for k in self.did if k.endswith('kept')])

    def damage(self, change):
        db = sqlite3.connect(self.dir.name + '/memo/steps.sqlite')
        rows = db.execute('SELECT key, sha, body FROM steps').fetchall()
        for key, digest, body in rows:
            db.execute('UPDATE steps SET sha=?, body=? WHERE key=?', (*change(key, digest, body), key))
        db.commit()
        db.close()
        return len(rows)

    def test_damaged_rows_are_misses(self):
        self.ask()
        self.damage(lambda key, digest, body: (digest, body[:-3]))
        self.ask()
        self.assertEqual(self.did.get('gcc run'), 2)

    def test_wrong_rows_are_found_by_the_check(self):
        self.ask()
        other = M.zlib.compress(b'wrong')
        self.damage(lambda key, digest, body: (M.sha(key.encode() + b'wrong'), other))
        with mock.patch.dict(os.environ, {'AZURE_COMPILE_MEMO_AUDIT': '2'}):
            self.ask()                                 # the answers are still the fresh ones
        self.assertTrue(any('WRONG' in n for n in self.notes))
        db = sqlite3.connect(self.dir.name + '/memo/steps.sqlite')
        self.assertEqual(db.execute('SELECT count(*) FROM steps').fetchone()[0], 0)
        db.close()

    def test_nothing_is_kept_when_a_file_changes_during_the_run(self):
        real = T._capture
        path = self.root/'include/base.h'

        def edits(task):
            path.write_text(path.read_text() + '\n')
            return real(task)
        tasks = [(str(self.root), 'src/one/a.c', RECIPE, True)]
        notes = []
        with mock.patch.object(T, '_capture', edits):
            M._capture_for_test = edits
            M.captures(self.root, _edits, tasks, 1, log=notes.append)
        self.assertTrue(any('nothing kept' in n for n in notes), notes)


def _edits(task):
    return M._capture_for_test(task)


if __name__ == '__main__':
    unittest.main()
