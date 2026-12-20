"""tools/source_set.py and the Makefile rule that uses it: a deleted or renamed translation unit or header makes the
generated plan (build/build.mk) out of date, so the next make regenerates it; an edit does not.

The make tests run the tree's real Makefile in a temporary root whose tools/build/mkbuild.py and
tools/lint/closure_asm.py are stand-ins: `generate` writes a plan naming every source it saw (rewritten only when its
bytes change, as the real generator does) and the asm check fails, as the real one did, on a planned source that is
gone ("preprocessor failed on src/...: No such file or directory").
"""
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import time
import unittest

TREE = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(TREE / 'tools'))
import source_set  # noqa: E402

FAKE_MKBUILD = r'''import os, sys
from pathlib import Path
cmd = sys.argv[1]
Path('build/.state').mkdir(parents=True, exist_ok=True)
with open('build/calls.log', 'a') as fh:
    fh.write(cmd + '\n')
if cmd == 'bootstrap':
    Path('build/.state/setup.ok').write_text('ok\n')
elif cmd == 'generate':
    names = sorted(str(p) for d in ('src', 'include') for p in Path(d).rglob('*') if p.is_file())
    blob = '# plan\n' + ''.join('# source %s\n' % n for n in names)
    plan = Path('build/build.mk')
    if not plan.exists() or plan.read_text() != blob:
        plan.write_text(blob)
'''
FAKE_CLOSURE_ASM = r'''import re, sys
from pathlib import Path
missing = [n for n in re.findall(r'^# source (\S+)$', Path('build/build.mk').read_text(), re.M) if not Path(n).exists()]
for n in missing:
    print('closure_asm: input error %s: preprocessor failed on %s: No such file or directory' % (n, n))
sys.exit(2 if missing else 0)
'''


def prerequisites(makefile):
    """The files the Makefile's setup.ok and build.mk rules name (the stand-in root must hold them)."""
    names = set()
    for line in makefile.splitlines():
        m = re.match(r'^build/(?:\.state/setup\.ok|build\.mk):(.*)$', line)
        if m:
            names.update(w for w in m.group(1).split() if not w.startswith(('$', 'build/')))
    return sorted(names)


class SourceSet(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        for rel in ('src/town/a.c', 'src/town/b.c', 'include/town/a.h', 'src/INDEX.md'):
            (self.root / rel).parent.mkdir(parents=True, exist_ok=True)
            (self.root / rel).write_text('/* %s */\n' % rel)
        self.stamp = self.root / source_set.STAMP

    def test_lists_source_files_only(self):
        self.assertEqual(source_set.source_set(self.root), ['include/town/a.h', 'src/town/a.c', 'src/town/b.c'])

    def test_rewritten_only_when_the_set_changes(self):
        self.assertTrue(source_set.update(self.root))
        os.utime(self.stamp, (1000, 1000))
        self.assertFalse(source_set.update(self.root))
        (self.root / 'src/town/a.c').write_text('int edited;\n')          # an edit: unchanged
        (self.root / 'src/NOTES.md').write_text('x\n')                     # not a source file: unchanged
        self.assertFalse(source_set.update(self.root))
        self.assertEqual(self.stamp.stat().st_mtime, 1000)
        (self.root / 'src/town/b.c').unlink()                              # a deletion
        self.assertTrue(source_set.update(self.root))
        self.assertNotIn('src/town/b.c', self.stamp.read_text())
        os.utime(self.stamp, (1000, 1000))
        (self.root / 'src/town/menu').mkdir()
        (self.root / 'src/town/a.c').rename(self.root / 'src/town/menu/a.c')   # an exact move
        self.assertTrue(source_set.update(self.root))
        self.assertGreater(self.stamp.stat().st_mtime, 1000)

    def test_unwritable_stamp_never_fails(self):
        blocker = self.root / 'build'
        blocker.write_text('a file where the build directory should be\n')
        self.assertEqual(source_set.main(['--root', str(self.root)]), 0)


@unittest.skipUnless(shutil.which('make'), 'make is not installed')
class MakefileRule(unittest.TestCase):
    """The real Makefile, stand-in generator and asm check."""

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        makefile = (TREE / 'Makefile').read_text()
        (self.root / 'Makefile').write_text(makefile)
        for rel in prerequisites(makefile):
            (self.root / rel).parent.mkdir(parents=True, exist_ok=True)
            (self.root / rel).write_text('')
        (self.root / 'tools/build/mkbuild.py').write_text(FAKE_MKBUILD)
        (self.root / 'tools/lint').mkdir(parents=True, exist_ok=True)
        (self.root / 'tools/lint/closure_asm.py').write_text(FAKE_CLOSURE_ASM)
        if (TREE / 'tools/source_set.py').is_file():
            shutil.copy(TREE / 'tools/source_set.py', self.root / 'tools/source_set.py')
        for rel in ('src/town/a.c', 'src/town/b.c', 'include/town/b.h'):
            (self.root / rel).parent.mkdir(parents=True, exist_ok=True)
            (self.root / rel).write_text('/* %s */\n' % rel)

    def make(self, *goals):
        time.sleep(0.02)        # distinct mtimes between steps
        env = {k: v for k, v in os.environ.items() if not k.startswith(('MAKE', 'MFLAGS'))}
        return subprocess.run(['make', '--no-print-directory', *goals], cwd=self.root, env=env,
                              capture_output=True, text=True)

    def generations(self):
        log = self.root / 'build/calls.log'
        return log.read_text().split().count('generate') if log.is_file() else 0

    def checked(self):
        r = self.make('asm-check')
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        return self.generations()

    def test_deleted_unit_regenerates_the_plan(self):
        first = self.checked()
        self.assertEqual(self.checked(), first)                       # nothing changed: no regeneration
        (self.root / 'src/town/a.c').write_text('int edited;\n')
        self.assertEqual(self.checked(), first)                       # an edit: no regeneration
        (self.root / 'src/town/b.c').unlink()
        self.assertEqual(self.checked(), first + 1)                   # the deletion: regenerated, check passes
        self.assertEqual(self.checked(), first + 1)                   # and settles

    def test_exact_move_and_header_deletion_regenerate(self):
        first = self.checked()
        (self.root / 'src/town/menu').mkdir()
        (self.root / 'src/town/b.c').rename(self.root / 'src/town/menu/b.c')
        self.assertEqual(self.checked(), first + 1)
        (self.root / 'include/town/b.h').unlink()
        self.assertEqual(self.checked(), first + 2)
        self.assertEqual(self.checked(), first + 2)

    def test_seed_from_another_tree_regenerates(self):
        """A root seeded with the build of a tree that still had the unit (mtimes kept, as a seed copy keeps them)."""
        self.checked()
        seeded = Path(tempfile.mkdtemp(dir=self.root.parent))
        self.addCleanup(shutil.rmtree, seeded, True)
        shutil.copytree(self.root, seeded, symlinks=True, dirs_exist_ok=True)
        (seeded / 'src/town/b.c').unlink()
        (seeded / 'build/calls.log').unlink()
        time.sleep(0.02)
        env = {k: v for k, v in os.environ.items() if not k.startswith(('MAKE', 'MFLAGS'))}
        r = subprocess.run(['make', '--no-print-directory', 'asm-check'], cwd=seeded, env=env, capture_output=True,
                           text=True)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn('generate', (seeded / 'build/calls.log').read_text().split())

    def test_configure_acknowledges_the_plan(self):
        self.checked()
        (self.root / 'src/town/b.c').unlink()
        r = self.make('configure')
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        after = self.generations()
        self.assertEqual(self.checked(), after)                       # make after configure does not generate again


if __name__ == '__main__':
    unittest.main()
