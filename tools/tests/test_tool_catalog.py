"""Exercise the tool inventory against an isolated Git repository."""

import ast
import os
import subprocess
import tempfile
import unittest
from pathlib import Path, PurePosixPath

from tools.tool_catalog import catalog, python_references


class ToolCatalogTests(unittest.TestCase):
    def test_explicit_top_level_sibling_prepend_disambiguates_imports(self):
        parent = PurePosixPath('tools/nested')
        alternatives = {'tools/shared.py', 'tools/nested/shared.py'}
        statements = [
            ('sys.path.insert(0, str(Path(__file__).resolve().parent))\n'
             'from shared import load\n', {'tools/nested/shared.py'}),
            ('HERE = Path(__file__).resolve().parent\n'
             'sys.path[:0] = [str(HERE), str(Path.cwd())]\n'
             'import shared\n', {'tools/nested/shared.py'}),
            ('import shared\n'
             'sys.path.insert(0, str(Path(__file__).resolve().parent))\n', set()),
            ('sys.path.insert(0, str(Path(__file__).resolve().parent))\n'
             'sys.path.insert(0, user_path)\n'
             'import shared\n', set()),
            ('HERE = Path(__file__).resolve().parent\n'
             'HERE = user_path\n'
             'sys.path[:0] = [str(HERE)]\n'
             'import shared\n', set()),
            ('sys.path.insert(0, str(Path(__file__).resolve().parent))\n'
             'def run():\n    import shared\n', set()),
        ]
        for source, expected in statements:
            with self.subTest(source=source):
                self.assertEqual(set(python_references(ast.parse(source), parent, alternatives)), expected)

    def test_prepend_leaves_a_previously_imported_name_ambiguous(self):
        parent = PurePosixPath('tools/nested')
        alternatives = {'tools/shared.py', 'tools/nested/shared.py'}
        source = ('import shared\n'
                  'sys.path.insert(0, str(Path(__file__).resolve().parent))\n'
                  'from shared import load\n')
        self.assertEqual(set(python_references(ast.parse(source), parent, alternatives)), set())

    def test_prepend_leaves_competing_dotted_packages_ambiguous(self):
        parent = PurePosixPath('tools/nested')
        alternatives = {'tools/pkg/__init__.py', 'tools/nested/pkg/child.py'}
        for statement, expected in [('import pkg.child', set()),
                                    ('from pkg import child', {'tools/pkg/__init__.py'})]:
            with self.subTest(statement=statement):
                source = 'sys.path.insert(0, str(Path(__file__).resolve().parent))\n' + statement
                self.assertEqual(set(python_references(ast.parse(source), parent, alternatives)), expected)

    def test_catalog_tracks_dates_imports_recipes_and_test_evidence(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            files = {
                'Makefile': '# python tools/unused.py\n'
                            'all: tools/unused.py\n\tpython tools/report.py\n',
                'tools/report.py': '"""\nGenerate a report.\n\nTry tools/unused.py.\n"""\n'
                                   'from tools.nested import reader\n'
                                   'import helper\n',
                'tools/nested/reader.py': 'from . import formats\nimport shared\n',
                'tools/nested/formats.py': '"""Read named formats."""\n',
                'tools/nested/run.sh': 'python ./reader.py\n# python tools/unused.py\n',
                'tools/shim.py': 'def open_gate():\n    from tools.nested import gate\n',
                'tools/nested/shim.py': '# Direct execution reaches this module.\n',
                'tools/nested/gate.py': 'import sys\nfrom pathlib import Path\n'
                                        'sys.path.insert(0, str(Path(__file__).resolve().parent))\n'
                                        'from shim import mapping\n',
                'tools/helper.py': '"""Initial."""\n',
                'tools/unused.py': '# Nothing calls this.\n',
                'tools/shared.py': '# Ambiguous bare import in the reader.\n',
                'tools/nested/shared.py': 'def run():\n    """Try tools/unused.py."""\n',
                'tools/other/shared.py': '"""An unrelated module with the same name."""\n',
                'tools/tests/test_formats.py': 'from tools.nested.formats import load\n',
                'tools/tests/test_helper.py': '# Conventionally named test.\n',
                'tools/tests/test_shared.py': 'from tools.nested.shared import run\n',
            }
            for path, contents in files.items():
                output = root / path
                output.parent.mkdir(parents=True, exist_ok=True)
                output.write_text(contents)

            def git(*args, date='2025-05-01T12:00:00+00:00'):
                env = dict(os.environ, GIT_COMMITTER_DATE=date, GIT_AUTHOR_DATE=date)
                subprocess.run(['git', '-C', str(root), '-c', 'user.name=Test',
                                '-c', 'user.email=test@invalid', *args],
                               check=True, capture_output=True, env=env)

            git('init', '-q')
            git('add', 'Makefile', 'tools')
            git('commit', '-qm', 'Add tools')
            (root / 'tools/helper.py').write_text('"""Helper now."""\n')
            git('commit', '-qam', 'Update helper', date='2025-06-02T12:00:00+00:00')
            (root / 'tools/untracked.py').touch()
            rows = {path: rest for path, *rest in catalog(root)}

        self.assertEqual(list(rows), sorted(rows))
        self.assertEqual(len(rows), 11)
        self.assertEqual(rows['tools/report.py'], ['Generate a report.', '2025-05-01', 'Makefile', 'no'])
        self.assertEqual(rows['tools/helper.py'], ['Helper now.', '2025-06-02', 'tools/report.py', 'yes'])
        self.assertEqual(rows['tools/nested/reader.py'],
                         ['', '2025-05-01', 'tools/nested/run.sh, tools/report.py', 'no'])
        self.assertEqual(rows['tools/nested/formats.py'],
                         ['Read named formats.', '2025-05-01', 'tools/nested/reader.py', 'yes'])
        self.assertEqual(rows['tools/unused.py'][2:], ['', 'no'])
        self.assertEqual(rows['tools/nested/shared.py'][2:], ['', 'yes'])
        self.assertEqual(rows['tools/shared.py'][2:], ['', 'no'])
        self.assertEqual(rows['tools/other/shared.py'][3], 'no')
        self.assertEqual(rows['tools/nested/gate.py'][2], 'tools/shim.py')
        self.assertEqual(rows['tools/nested/shim.py'][2], '')
        self.assertEqual(rows['tools/shim.py'][2], '')


if __name__ == '__main__':
    unittest.main()
