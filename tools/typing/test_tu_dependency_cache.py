#!/usr/bin/env python3
"""tu_dependency_cache: a cached dependency list always equals a fresh scan, and an unrelated edit scans nothing."""
import concurrent.futures
import contextlib
import io
import os
from pathlib import Path
import shutil
import sqlite3
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent)]
import layout_compile_identity as L  # noqa: E402
import tu_dependency_cache as D  # noqa: E402
import tu_identity as T  # noqa: E402

FILES = {
    'include/base.h': '#ifndef BASE_H\n#define BASE_H\n#include "sub/leaf.h"\nstruct Base { int a; };\n#endif\n',
    'include/sub/leaf.h': 'struct Leaf { int b; };\n',
    'include/extra.h': 'struct Extra { int c; };\n',
    'src/one/a.c': '#include "base.h"\n#include "own.h"\nint a;\n',
    'src/one/own.h': 'int own;\n',
    'src/two/b.c': '#include "extra.h"\nint b;\n',
    'src/two/c.c': 'int c;\n',
    'src/three/c.c': 'int c;\n',
    'src/two/m.c': '#define WHICH "extra.h"\n#include WHICH\nint m;\n',
}


@unittest.skipUnless(shutil.which('clang'), 'needs clang')
class CacheTest(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        self.addCleanup(self.dir.cleanup)
        self.root = Path(self.dir.name).resolve() / 'root'
        for rel, text in FILES.items():
            self.write(rel, text)
        self.env = mock.patch.dict(os.environ, {'AZURE_TU_DEPS_CACHE': self.dir.name + '/cache',
                                                'AZURE_TU_DEPS_AUDIT': '0'})
        self.env.start()
        self.addCleanup(self.env.stop)
        self.scanned = []

    def write(self, rel, text):
        path = self.root / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)

    def units(self):
        return sorted(p.relative_to(self.root).as_posix() for p in (self.root / 'src').rglob('*.c'))

    def ask(self, scan=None):
        def real(units):
            for unit in units:
                self.scanned.append(unit)
                yield T.scan_one((str(self.root), unit, {}))
        self.scanned = []
        self.notes = []
        return D.dependencies(self.root, self.units(), scan or real, log=self.notes.append)

    def check(self, scanned=None):
        """The answer equals a fresh scan; exactly the given units were scanned."""
        got = self.ask()
        fresh = {u: T._mm((str(self.root), u, {}))[1] for u in self.units()}
        self.assertEqual(got, fresh)
        if scanned is not None:
            self.assertEqual(sorted(self.scanned), sorted(scanned))

    def test_second_run_scans_nothing(self):
        self.check(self.units())
        self.check([])

    def test_declaration_edit_scans_nothing_and_content_key_scans_readers(self):
        self.check()
        self.write('include/sub/leaf.h', 'struct Leaf { short b; }; /* #include "extra.h" */\n')
        self.check([])
        with mock.patch.dict(os.environ, {'AZURE_TU_DEPS_KEY': 'content'}):
            self.check(self.units())
            self.write('include/sub/leaf.h', 'struct Leaf { char b; };\n')
            self.check(['src/one/a.c'])

    def test_include_added_inside_a_header(self):
        self.check()
        self.write('include/sub/leaf.h', '#include "extra.h"\nstruct Leaf { int b; };\n')
        self.check(['src/one/a.c'])

    def test_include_uncovered_by_a_comment_edit(self):
        self.write('include/sub/leaf.h', '/* off\n#include "extra.h"\n*/\nstruct Leaf { int b; };\n')
        self.check()
        self.write('include/sub/leaf.h', '/* off */\n#include "extra.h"\n/* */\nstruct Leaf { int b; };\n')
        self.check(['src/one/a.c'])

    def test_macro_that_switches_an_include(self):
        self.write('src/two/b.c', '#include "own2.h"\n#ifdef MORE\n#include "extra.h"\n#endif\n')
        self.write('src/two/own2.h', 'int x;\n')
        self.check()
        self.write('src/two/own2.h', 'int x;\n#define MORE\n')
        self.check(['src/two/b.c'])

    def test_header_added_that_shadows(self):
        self.check()
        self.write('src/one/base.h', 'int nearer;\n')
        self.check(['src/one/a.c'])
        self.write('src/two/extra.h', 'int nearer;\n')           # also the macro-selected include
        self.check(['src/two/b.c', 'src/two/m.c'])
        os.remove(self.root / 'src/two/extra.h')                 # back to a known state
        self.check([])
        os.remove(self.root / 'src/one/base.h')
        self.check([])
        self.write('include/sub/sub/leaf.h', 'int nearer;\n')    # same base name: scanned although not a candidate
        self.check(['src/one/a.c'])

    def test_header_deleted_and_renamed(self):
        self.check()
        os.rename(self.root / 'src/one/own.h', self.root / 'include/own.h')
        self.check(['src/one/a.c'])
        self.write('src/one/a.c', '#include "base.h"\n#include "mine.h"\nint a;\n')
        os.rename(self.root / 'include/own.h', self.root / 'include/mine.h')
        self.check(['src/one/a.c'])
        os.remove(self.root / 'include/mine.h')
        with self.assertRaises(ValueError):
            self.ask()
        with self.assertRaises(ValueError):                      # a failed scan is not stored
            self.ask()

    def test_unit_renamed_or_equal_text_elsewhere(self):
        self.check()
        os.makedirs(self.root / 'src/four')
        os.rename(self.root / 'src/one/a.c', self.root / 'src/four/a.c')
        self.write('src/four/own.h', 'int other;\n')
        self.check(['src/four/a.c'])

    def test_same_size_same_time_edit(self):
        self.write('src/two/b.c', '#include "extra.h"\n#include "one_1.h"\n')
        self.write('src/two/one_1.h', '')
        self.write('src/two/one_2.h', '')
        self.check()
        path = self.root / 'src/two/b.c'
        st = path.stat()
        path.write_text('#include "extra.h"\n#include "one_2.h"\n')
        os.utime(path, ns=(st.st_atime_ns, st.st_mtime_ns))
        self.check(['src/two/b.c'])

    def test_scanner_changed(self):
        self.check()
        with mock.patch.object(D, 'COMMAND', (*D.COMMAND, '-DMORE')):
            self.check(self.units())
        with mock.patch.object(D, 'scanner_identity', lambda: 'another version'):
            self.check(self.units())
        with mock.patch.dict(os.environ, {'CPATH': str(self.root / 'src/one')}):
            self.check(self.units())
        self.check([])

    def test_never_cached(self):
        self.write('src/two/b.c', '#if __has_include("later.h")\n#include "later.h"\n#endif\n')
        self.write('src/two/c.c', '#include "nowhere/../extra.h"\n')
        os.makedirs(self.root / 'include/nowhere')
        self.write('outside.h', 'int o;\n')
        self.write('src/three/c.c', '#include "../../outside.h"\n')
        self.check()
        self.check(['src/three/c.c', 'src/two/b.c', 'src/two/c.c'])
        self.write('src/two/later.h', '')
        self.check(['src/three/c.c', 'src/two/b.c', 'src/two/c.c'])

    def test_linked_directory_turns_it_off(self):
        os.symlink(self.root / 'include/sub', self.root / 'src/one/linked')
        self.check(self.units())
        self.check(self.units())

    def test_position_dependent_unit_uses_whole_contents(self):
        self.write('src/two/b.c', '#include "extra.h"\n#if __LINE__ > 2\nint b;\n#endif\n')
        self.check()
        self.write('include/extra.h', '\nstruct Extra { int c; };\n')
        self.check(['src/two/b.c'])

    def test_edit_during_the_scan_is_not_stored(self):
        def scan(units):
            rows = [T.scan_one((str(self.root), u, {})) for u in units]
            self.write('src/two/c.c', '#include "extra.h"\nint c;\n')
            yield from rows
        self.ask(scan)
        self.check(['src/two/c.c'])

    def test_wrong_entry_is_found_and_cache_emptied(self):
        self.check()
        db = sqlite3.connect(self.dir.name + '/cache/deps.sqlite')
        name = db.execute("SELECT list FROM answers WHERE unit='src/two/b.c'").fetchone()[0]
        real = D.Tree.digest
        with mock.patch.object(D.Tree, 'digest', lambda self, s, u, deps: real(self, s, u, [u])):
            self.write('src/two/b.c', '#include "base.h"\n')      # stored under a digest that ignores what it reads
            self.ask()
            self.write('include/base.h', '#include "extra.h"\n')
            with mock.patch.dict(os.environ, {'AZURE_TU_DEPS_AUDIT': '99'}):
                got = self.ask()
        self.assertEqual(got, {u: T._mm((str(self.root), u, {}))[1] for u in self.units()})
        self.assertTrue(any('WRONG' in n for n in self.notes), self.notes)
        self.assertTrue(name)
        self.check(self.units())

    def test_damaged_store_is_a_full_scan(self):
        self.check()
        db = sqlite3.connect(self.dir.name + '/cache/deps.sqlite')
        db.execute("UPDATE lists SET body='[\"src/two/z.c\"]'")
        db.commit()
        db.close()
        self.check(self.units())
        for name in os.listdir(self.dir.name + '/cache'):
            Path(self.dir.name, 'cache', name).write_bytes(b'not a database' * 1000)
        self.check(self.units())

    def test_no_cache_configured(self):
        with mock.patch.dict(os.environ, {'AZURE_TU_DEPS_CACHE': '0', 'AZURE_OBJECT_CACHE_DIR': '/x/objects'}):
            self.check(self.units())
            self.check(self.units())

    def test_writers_side_by_side(self):
        env = dict(os.environ)
        with concurrent.futures.ProcessPoolExecutor(4) as pool:
            done = [pool.submit(_ask_again, str(self.root), self.units(), env) for _ in range(12)]
            rows = [d.result() for d in done]
        self.assertTrue(all(r == rows[0] for r in rows))
        self.check([])

    def test_roundtrip_proves_the_readers_of_an_added_header(self):
        def git(*argv):
            subprocess.run(['git', '-c', 'user.name=t', '-c', 'user.email=t@invalid', *argv], cwd=self.root, check=True,
                           capture_output=True)
        git('init', '-q')
        git('add', '-A')
        git('commit', '-qm', 'base')
        self.write('src/one/base.h', 'int nearer;\n')
        git('add', '-A')
        real, calls = T.main, []
        with mock.patch.object(L, 'recipes', lambda root: ({u: {} for u in self.units()}, set())), \
                mock.patch.object(T, 'main', lambda argv: calls.append(argv) or 0), \
                contextlib.redirect_stderr(io.StringIO()):
            self.assertEqual(real(['roundtrip', '--root', str(self.root), '--base', 'HEAD', '--proof', 'tu',
                                   '--receipt', self.dir.name + '/r.jsonl']), 0)
        self.assertEqual([c[0] for c in calls], ['snapshot', 'compare'])
        self.assertEqual(calls[0][calls[0].index('--also-tu') + 1:], ['src/one/a.c'])

    def test_directives(self):
        for text, want in [
                (b'int a;\n /* x */ # define A 1 // y\n', b'# define A 1'),
                (b'/* a\n#define NO\n*/ #define YES\n', b'#define YES'),
                (b'#define A \\\n 2\nint b;\n', b'#define A  2'),
                (b'char *s = "/*";\n#define A\n/* */', b'#define A'),
                (b"#error don't /* open\n#define A\n", b"#error don't /* open\n#define A"),
                (b'/\\\n* hidden\n#define A\n*/\n', b''),
                (b'/* open\n#define A\n', None),
                (b'#include <a//b.h>\n', None),
                (b'%:define A\n', None),
                (b'#define A\r\n', None)]:
            self.assertEqual(D.directives(text), want, text)


def _ask_again(root, units, env):
    os.environ.update(env)
    with contextlib.redirect_stderr(io.StringIO()):
        return D.dependencies(root, units, lambda us: [T.scan_one((root, u, {})) for u in us])


if __name__ == '__main__':
    unittest.main()
