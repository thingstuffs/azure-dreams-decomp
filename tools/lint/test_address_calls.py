"""Tests of address_calls.py on a small tree of their own."""
import contextlib, io, os, subprocess, sys, tempfile, unittest
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import address_calls as A


class Tree(unittest.TestCase):
    """set_bit stands at 0x80090100; a caller names it, and a header declares what the caller uses"""
    def setUp(self):
        t = tempfile.TemporaryDirectory(); self.addCleanup(t.cleanup); self.R = Path(t.name)
        self.put('config/names.tsv', '0x80090100\tfunc_80090100\tset_bit\tx\n0x80090200\tD_80090200\tbits\tx\n')
        self.put('include/bits.h', 'void set_bit(int bit);\n'); self.put('src/a.c', '#include "bits.h"\nvoid go(void) {\n    set_bit(1);\n}\n')
        self.git('init', '-q'); self.commit()

    def put(self, p, t): (self.R/p).parent.mkdir(parents=True, exist_ok=True); (self.R/p).write_text(t)
    def git(self, *a): subprocess.run(['git', '-C', str(self.R), '-c', 'user.name=t', '-c', 'user.email=t@t', *a], check=True, capture_output=True)
    def commit(self): self.git('add', '-A'); self.git('commit', '-qm', 'x')
    def known(self, *rows): self.put(A.KNOWN, '# list\n' + A.HEAD + '\n' + ''.join('\t'.join(r) + '\n' for r in rows))
    def now(self, uses, declared='include/more.h:1'): return 'func_80090300', 'unnamed', uses, declared, 'two routines'
    def go(self, *a):
        o = io.StringIO()
        with contextlib.redirect_stdout(o), contextlib.redirect_stderr(o): rc = A.main(['--root', str(self.R), *a])
        return rc, o.getvalue()
    def listed(self):
        """func_80090300 has no name, one prototype and one call, and the list says so"""
        self.put('include/more.h', 'void func_80090300(void);\n'); self.put('src/a.c', 'void go(void) {\n    func_80090300();\n}\n')
        self.known(self.ROW); self.commit(); self.assertEqual(self.go()[0], 0)
    ROW = ('func_80090300', 'unnamed', 'src/a.c:1', 'include/more.h:1', 'two routines')

    def test_a_named_call_passes(self): self.assertEqual(self.go()[0], 0)

    def test_a_routine_that_has_a_name_is_not_called_by_its_address(self):
        for text in ('void go(void) {\n    func_80090100(1);\n}\n', 'void (*p)(int) = func_80090100;\n', '#define GO() func_80090100(1)\n', 'int go(void) {\n    return func_80090100(1);\n}\n'):
            with self.subTest(text=text): self.put('src/a.c', text); rc, out = self.go(); self.assertEqual(rc, 1); self.assertIn('func_80090100 has the name set_bit', out)

    def test_a_second_prototype_of_a_routine_is_refused(self):
        for text in ('void func_80090100(short);\n', 'extern int func_80090100(\n    int a, void (*call)(int));\n', 'struct S *func_80090100(void);\n'):
            with self.subTest(text=text): self.put('include/more.h', text); rc, out = self.go(); self.assertEqual(rc, 1); self.assertIn('prototype of func_80090100 that nothing uses: the routine is set_bit', out)

    def test_a_prototype_without_a_use_is_refused(self):
        for text in ('void func_80090300(void);\n', 'extern unsigned char func_80090300[];\n'):
            with self.subTest(text=text): self.put('include/more.h', text); rc, out = self.go(); self.assertEqual(rc, 1); self.assertIn('prototype of func_80090300 that nothing uses', out)

    def test_an_address_without_a_name_needs_a_reason(self):
        self.listed(); s, kind, uses, declared, reason = self.ROW
        self.known(); rc, out = self.go(); self.assertEqual(rc, 1); self.assertIn('func_80090300 has no name', out)
        for row in ((s, kind, uses, declared, ''), (s, 'named', uses, declared, 'x'), (s, 'unused', uses, declared, 'x'), (s, kind, reason), (s, kind, uses + ' ' + declared, reason), (s, kind, '', declared, reason), (s, kind, '-', '-', reason),
                    (s, kind, 'src/a.c', declared, reason), (s, kind, 'src/a.c:0', declared, reason), (s, kind, uses + ' ' + uses, declared, reason), (s, kind, declared, uses, reason), (s, kind, uses, '-', reason)):
            with self.subTest(row=row): self.known(row); self.assertEqual(self.go()[0], 1)
        self.known(self.ROW, self.ROW); rc, out = self.go(); self.assertEqual(rc, 1); self.assertIn('stands twice', out)

    def test_a_further_use_of_a_listed_symbol_is_refused(self):
        for path, text in (('src/b.c', 'void also(void) {\n    func_80090300();\n}\n'), ('include/bits.h', 'void set_bit(int bit);\nvoid func_80090300(int);\n'),
                           ('src/a.c', 'void go(void) {\n    func_80090300();\n    func_80090300();\n}\n')):
            for base in ((), ('--base', 'HEAD')):
                with self.subTest(path=path, base=base): self.setUp(); self.listed(); self.put(path, text); rc, out = self.go(*base); self.assertEqual(rc, 1); self.assertIn('the list allows', out)

    def test_a_use_in_exchange_for_another_is_refused_with_base(self):
        self.listed(); self.put('src/b.c', 'void also(void) {\n    func_80090300();\n}\n'); self.put('src/a.c', 'void go(void) {\n}\n'); self.known(self.now('src/b.c:1'))
        self.assertEqual(self.go()[0], 0); rc, out = self.go('--base', 'HEAD'); self.assertEqual(rc, 1); self.assertIn('1 uses in src/b.c and had 0', out)

    def test_a_count_and_its_allowance_do_not_rise_together(self):
        for path, text, row in (('src/a.c', 'void go(void) {\n    func_80090300();\n    func_80090300();\n}\n', self.now('src/a.c:2')), ('include/more.h', 'void func_80090300(void);\nvoid func_80090300(int);\n', self.now('src/a.c:1', 'include/more.h:2'))):
            with self.subTest(path=path):
                self.setUp(); self.listed(); self.put(path, text); self.known(row); self.assertEqual(self.go()[0], 0)
                rc, out = self.go('--base', 'HEAD'); self.assertEqual(rc, 1); self.assertIn('in %s and had 1, the list only gets shorter' % path, out)

    def test_a_prototype_in_place_of_a_call_is_refused(self):
        self.put('src/a.c', 'void go(void) {\n    func_80090300();\n    func_80090300();\n}\n'); self.known(self.now('src/a.c:2', '-')); self.commit(); self.assertEqual(self.go()[0], 0)
        self.put('src/a.c', 'void func_80090300(void);\nvoid go(void) {\n    func_80090300();\n}\n'); rc, out = self.go(); self.assertEqual(rc, 1); self.assertIn('has 1 declarations here and the list allows 0', out)
        self.known(self.now('src/a.c:1', 'src/a.c:1')); self.assertEqual(self.go()[0], 0); rc, out = self.go('--base', 'HEAD'); self.assertEqual(rc, 1); self.assertIn('has 1 declarations in src/a.c and had 0', out)

    def rename(self, **files):
        """Commits the files, called what the names say (x_y stands for src/x/y.c), and gives the commit before them"""
        base = subprocess.run(['git', '-C', str(self.R), 'rev-parse', 'HEAD'], capture_output=True, text=True).stdout.strip()
        for f in (self.R/'src').glob('*.c'): f.unlink()
        for name, text in files.items(): self.put('src/%s.c' % name.replace('_', '/'), text)
        self.commit(); return base

    def test_a_file_that_git_shows_as_renamed_keeps_its_uses(self):
        text = '/* the first of the two callers */\nvoid go(void) {\n    int n = 1;\n    func_80090300();\n    n++;\n}\n'
        self.listed(); self.put('src/a.c', text); self.commit(); base = self.rename(new_a=text); self.known(self.now('src/new/a.c:1'))
        rc, out = self.go('--base', base); self.assertEqual(rc, 0, out); self.assertIn('stands in src/new/a.c, which was src/a.c', out)
        self.put('src/new/a.c', text.replace('n++', 'func_80090300()')); self.commit(); self.known(self.now('src/new/a.c:2')); rc, out = self.go('--base', base); self.assertEqual(rc, 1); self.assertIn('has 2 uses in src/new/a.c and had 1', out)

    def test_another_file_with_the_same_count_is_no_move(self):
        self.listed(); self.put('src/a.c', '/* the first caller */\nvoid go(void) {\n    func_80090300();\n}\n'); self.commit()
        base = self.rename(b='int table[] = {1, 2, 3, 4, 5, 6, 7, 8};\nint other(int a, int b) {\n    if (a > b) {\n        return table[a];\n    }\n    return (int)func_80090300;\n}\n'); self.known(self.now('src/b.c:1'))
        self.assertEqual(self.go()[0], 0); rc, out = self.go('--base', base); self.assertEqual(rc, 1); self.assertIn('1 uses in src/b.c and had 0', out)

    def test_two_moved_files_keep_their_own_counts(self):
        one, two = '/* one call */\nint first(int a) {\n    return func_80090300(a);\n}\n', 'void second(void) {\n    int i;\n    for (i = 0; i < 4; i++) {\n        func_80090300(i);\n        func_80090300(-i);\n    }\n}\n'
        self.listed(); self.put('src/a.c', two); self.put('src/b.c', one); self.known(self.now('src/a.c:2 src/b.c:1')); self.commit(); self.assertEqual(self.go()[0], 0)
        base = self.rename(d=two, c=one); self.known(self.now('src/c.c:1 src/d.c:2')); rc, out = self.go('--base', base); self.assertEqual(rc, 0, out)

    def test_another_class_or_reason_is_shown(self):
        self.listed(); self.known(self.ROW[:4] + ('x',)); rc, out = self.go('--base', 'HEAD'); self.assertEqual(rc, 0); self.assertIn('has another reason, read it: x (was: two routines)', out)
        self.put('config/names.tsv', '0X80090300\tfunc_80090300\tclear_bit\tx\n'); self.assertEqual(self.go()[0], 1)
        self.known(('func_80090300', 'named', *self.ROW[2:])); rc, out = self.go('--base', 'HEAD'); self.assertEqual(rc, 0); self.assertIn('has another class, read it: named (was: unnamed)', out)

    def test_a_base_that_cannot_be_read_decides_nothing(self):
        self.listed()
        for rev in ('norevision', 'HEAD:src/a.c'):
            with self.subTest(rev=rev): rc, out = self.go('--base', rev); self.assertEqual(rc, 2, out); self.assertIn('nothing was decided', out)
        path = os.environ['PATH']; os.environ['PATH'] = str(self.R)
        try: self.assertEqual(self.go('--base', 'HEAD')[0], 2)
        finally: os.environ['PATH'] = path
        (self.R/'.git').rename(self.R/'git'); self.assertEqual(self.go('--base', 'HEAD')[0], 2)

    def test_nothing_is_written_when_the_base_cannot_be_read(self):
        self.listed(); self.put('include/more.h', ''); before = (self.R/A.KNOWN).read_text()
        self.assertEqual(self.go('--write-known', '--base', 'invalidrevision')[0], 2); self.assertEqual((self.R/A.KNOWN).read_text(), before)
        self.assertEqual(self.go('--write-known', '--base', 'HEAD')[0], 0); self.assertNotEqual((self.R/A.KNOWN).read_text(), before)

    def test_a_folder_that_is_a_link_decides_nothing(self):
        for top in ('src/deep', 'src'):
            with self.subTest(top=top):
                self.setUp(); self.listed(); self.put('src/deep/b.c', 'int b;\n'); (self.R/top).rename(self.R/'hidden'); (self.R/top).symlink_to(self.R/'hidden'); before = (self.R/A.KNOWN).read_text()
                for more in ((), ('--write-known', '--base', 'HEAD')): rc, out = self.go(*more); self.assertEqual(rc, 2, out); self.assertIn('is a link to a folder', out); self.assertEqual((self.R/A.KNOWN).read_text(), before)

    def test_a_list_that_cannot_be_read_decides_nothing(self):
        def folder(p): p.unlink(); p.mkdir()
        for what, change in (('folder', folder), ('not UTF-8', lambda p: p.write_bytes(p.read_bytes() + b'# \xff\xfe\n')), ('link to nothing', lambda p: (p.unlink(), p.symlink_to('nothing')))):
            for more in ((), ('--write-known',), ('--base', 'HEAD')):
                with self.subTest(what=what, more=more): self.setUp(); self.listed(); change(self.R/A.KNOWN); rc, out = self.go(*more); self.assertEqual(rc, 2, out); self.assertIn('nothing was decided', out)

    def test_a_base_without_a_list_is_said(self):
        base = subprocess.run(['git', '-C', str(self.R), 'rev-parse', 'HEAD'], capture_output=True, text=True).stdout.strip()
        self.listed(); rc, out = self.go('--base', base); self.assertEqual(rc, 0); self.assertIn('has no list: every row has to be read', out)

    def test_a_faulty_list_at_base_decides_nothing(self):
        self.listed(); self.known(('func_80090300', 'unnamed', 'x')); self.commit(); self.known(self.ROW); self.assertEqual(self.go('--base', 'HEAD')[0], 2)

    def unreadable(self):
        """Nothing is decided, and the list stays as it is"""
        before = (self.R/A.KNOWN).read_text()
        for more in ((), ('--write-known',)): rc, out = self.go(*more); self.assertEqual(rc, 2, out); self.assertEqual((self.R/A.KNOWN).read_text(), before)

    def test_what_cannot_be_read_decides_nothing(self):
        def closed(p): (self.R/p).chmod(0); self.addCleanup((self.R/p).chmod, 0o755)
        def empty(p):
            for f in (self.R/p).iterdir(): f.unlink()
        for what, change in (('no names', lambda: self.put('config/names.tsv', '')), ('no name rows', lambda: self.put('config/names.tsv', '# x\n')), ('a row of names.tsv', lambda: self.put('config/names.tsv', '80090300\tfunc_80090300\tx\ty\n')),
                             ('names away', lambda: (self.R/'config/names.tsv').unlink()), ('empty src', lambda: empty('src')), ('empty include', lambda: empty('include')),
                             ('no include', lambda: (self.R/'include').rename(self.R/'headers')), ('closed folder', lambda: (self.put('src/deep/b.c', ''), closed('src/deep'))), ('closed file', lambda: closed('include/more.h'))):
            if what.startswith('closed') and os.geteuid() == 0: continue
            with self.subTest(what=what): self.setUp(); self.listed(); change(); self.unreadable()

    def test_a_faulty_list_is_not_rewritten(self):
        self.listed(); self.known(('func_80090300', 'unnamed', 'x')); self.unreadable_list = (self.R/A.KNOWN).read_text()
        self.assertEqual(self.go('--write-known')[0], 2); self.assertEqual((self.R/A.KNOWN).read_text(), self.unreadable_list)

    def test_continued_lines_characters_and_pasted_names(self):
        for text, line in (('void go(void) {\n    func_8009\\\n0100(1);\n}\n', 2), ('#define A \\\n    1\nvoid go(void) {\n    func_80090100(1);\n}\n', 4), ("void go(void) {\n    int c = '\"';\n    func_80090100(c);\n    c = '\"';\n}\n", 3),
                           ("void go(void) {\n    int c = '\"'; func_80090100(c); c = '\"';\n}\n", 2), ("void go(void) {\n    int c = '\\'';\n    func_80090100('\\'');\n}\n", 3)):
            with self.subTest(text=text): self.put('src/a.c', text); rc, out = self.go(); self.assertEqual(rc, 1); self.assertIn('src/a.c:%d: func_80090100 has the name set_bit' % line, out)
        self.put('src/a.c', '// a comment that goes on \\\nfunc_80090100(1);\n'); self.assertEqual(self.go()[0], 0)
        for text, rc in (('func_ ## x', 1), ('func_##x', 1), ('func_8009 ## x', 1), ('x ## func_', 1), ('x ## func_80090100', 1), ('func_helper_ ## x', 0), ('x ## func_helper', 0), ('func_effect ## x', 0), ('x ## _func_ ## y', 0)):
            with self.subTest(text=text): self.put('src/a.c', '#define AT(x, y) %s\n' % text); got, out = self.go(); self.assertEqual(got, rc, out); self.assertEqual('src/a.c:1: a name is put together' in out, bool(rc))

    def test_a_declaration_in_any_spelling_is_no_use(self):
        for text in ('void (func_80090300)(void);\n', 'extern long int func_80090300(void);\n', 'void func_80090300(void) __attribute__((noreturn));\n', 'extern int func_80090300[2][3];\n', 'int a(void), func_80090300(void);\n',
                     'extern struct S { int a; } func_80090300;\n', 'void go(void) {\n    extern void (func_80090300)(void);\n}\n', 'void go(void) {\n    unsigned long int func_80090300();\n}\n', 'void go(void) {\n    S *func_80090300(void);\n}\n',
                     'void go(void) {\n    int x = 0, func_80090300(void);\n}\n', 'void go(void) {\n    int x = max(1, 2), y[2], func_80090300(void);\n}\n', 'int x = 0, func_80090300(void);\n', 'void go(void) {\n#ifdef X\n    extern int func_80090300(void);\n#endif\n}\n',
                     'void go(void) {\n    int a;\n#define N 1\n    int func_80090300(void);\n}\n'):
            with self.subTest(text=text): self.put('src/a.c', text); self.known(self.now('-', 'src/a.c:1')); rc, out = self.go(); self.assertEqual(rc, 1); self.assertIn('prototype of func_80090300 that nothing uses', out)

    def test_what_is_a_use(self):
        for text in ('void func_80090300(void) {\n}\n', 'void (*p)(void) = func_80090300;\n', 'void (*p[])(void) = {\n    func_80090300,\n};\n', '#define GO func_80090300\nint a;\n', 'void go(void) {\n    func_80090300();\n}\n', 'int go(void) {\n    return func_80090300();\n}\n',
                     'void go(void) {\n    if (func_80090300()) return;\n}\n', 'void go(void) {\n    if (func_80090300()) a = 1;\n}\n', 'void go(void) {\n    while (func_80090300());\n}\n', 'void go(void) {\n    for (;; func_80090300());\n}\n',
                     'void go(void) {\n    switch (func_80090300()) case 1: return;\n}\n', 'void go(void) {\n    if (a) b = 1; else func_80090300();\n}\n', 'void go(void) {\n    int x = 1, a = func_80090300();\n}\n', 'int x = 0, (*p)(void) = func_80090300;\n',
                     'void go(void) {\n    int x = max(1, func_80090300());\n}\n', 'void go(void) {\n    int a = func_80090300();\n}\n', 'void go(void) {\n    (void)func_80090300();\n}\n', 'void go(void) {\n    (func_80090300)();\n}\n'):
            with self.subTest(text=text): self.put('src/a.c', text); rc, out = self.go(); self.assertEqual(rc, 1); self.assertIn('func_80090300 has no name', out)

    def test_a_condition_is_counted_as_a_use(self):
        self.listed(); self.put('src/a.c', 'void go(void) {\n    func_80090300();\n    if (func_80090300()) return;\n}\n'); rc, out = self.go(); self.assertEqual(rc, 1); self.assertIn('src/a.c: func_80090300 has 2 uses here and the list allows 1', out)

    def test_comments_strings_and_assembler_names_are_not_read(self):
        self.put('src/a.c', '/* func_80090100 */\nextern void again(short) __asm__("func_80090100");\nconst char *s = "func_80090300"; // func_80090300\n'); self.assertEqual(self.go()[0], 0)

    def test_a_row_that_no_longer_fits_goes(self):
        self.listed(); self.put('src/a.c', 'void go(void) {\n}\n'); self.put('include/more.h', ''); rc, out = self.go(); self.assertEqual(rc, 1); self.assertIn('the row goes', out)
        self.go('--write-known'); self.assertEqual(self.go()[0], 0); self.assertEqual((self.R/A.KNOWN).read_text(), '# list\n' + A.HEAD + '\n')

    def test_write_known_lowers_and_never_adds(self):
        self.listed(); self.put('src/a.c', 'void go(void) {\n    func_80090300();\n    func_80090300();\n}\n'); self.put('include/more.h', ''); self.assertEqual(self.go()[0], 1)
        self.assertEqual(self.go('--write-known')[0], 1); self.assertIn('func_80090300\tunnamed\tsrc/a.c:1\t-\ttwo routines\n', (self.R/A.KNOWN).read_text())
        self.put('src/a.c', 'void go(void) {\n    func_80090300();\n}\n'); self.assertEqual(self.go('--base', 'HEAD')[0], 0)

    def test_the_list_only_gets_shorter(self):
        self.known(); self.commit(); self.put('src/a.c', 'void func_80090300(void) {\n}\n'); self.known(('func_80090300', 'unnamed', 'src/a.c:1', '-', 'new'))
        self.assertEqual(self.go()[0], 0); rc, out = self.go('--base', 'HEAD'); self.assertEqual(rc, 1); self.assertIn('only gets shorter', out)
        self.commit(); self.assertEqual(self.go('--base', 'HEAD')[0], 0)


if __name__ == '__main__': unittest.main()
