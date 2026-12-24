"""cc.sh runs the assembler front end of its own checkout, not the one behind a shared toolchain link."""
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]


def script(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text)
    path.chmod(0o755)


def front_end_that_ran(tmp_path, layout):
    other, own = tmp_path/'other', tmp_path/'own'
    front = 'import sys\nopen(sys.argv[sys.argv.index("-o")+1], "w").write({!r})\n'
    script(other/'toolchain/compilers/gcc-2.7.2/gcc', '#!/bin/sh\nfor a; do o=$a; done\n: > "$o"\n')
    script(other/'toolchain/maspsx/maspsx.py', front.format('other checkout'))
    script(own/'tools/maspsx/maspsx.py', front.format('own checkout'))
    (own/'tools/build').mkdir()
    for name in ('cc.sh', 'ccproc.py', 'name_inputs.py'):
        shutil.copy2(REPO/'tools/build'/name, own/'tools/build'/name)
    root = own/'build_x'
    root.mkdir()
    if layout == 'link':                      # the executable's build root links tools/build
        (root/'tools').symlink_to(own/'tools/build')
    else:                                     # the gate view holds copies
        shutil.copytree(own/'tools/build', root/'tools')
        shutil.copytree(own/'tools/maspsx', root/'tools/maspsx')
    (root/'toolchain').symlink_to(other/'toolchain')
    script(root/'.venv/bin/python', f'#!/bin/sh\nexec {sys.executable} "$@"\n')
    (root/'in.c').write_text('int x;\n')
    env = {k: v for k, v in os.environ.items() if not k.startswith(('AZURE_', 'MASPSX_'))}
    subprocess.run(['bash', 'tools/cc.sh', 'in.c', 'out.o'], cwd=root, env=env, check=True)
    return (root/'out.o').read_text()


# They build a stand-in for a checkout of the time when the shared toolchain directory linked the front end.
OLD_LAYOUT = {'tools/tests/test_cc_own_assembler.py', 'tools/tests/test_audit_full.py', 'tools/lanes/test_root_guard.py',
              'tools/lanes/cdk_cookbook/tools/setup.py', 'tools/lanes/cdk_cookbook/tools/compile.py'}


class OwnAssemblerTests(unittest.TestCase):
    def test_front_end_of_the_own_checkout_runs(self):
        for layout in ('view', 'link'):
            with self.subTest(layout), tempfile.TemporaryDirectory() as tmp:
                self.assertEqual(front_end_that_ran(Path(tmp), layout), 'own checkout')

    def test_no_tool_takes_the_front_end_through_the_toolchain_directory(self):
        files = [p for pattern in ('*.py', '*.sh') for p in (REPO/'tools').rglob(pattern)]
        self.assertGreater(len(files), 100)
        named = {p.relative_to(REPO).as_posix() for p in files if 'toolchain/maspsx' in p.read_text(errors='replace')}
        self.assertEqual(named - OLD_LAYOUT, set())


if __name__ == '__main__':
    unittest.main()
