"""rt_build.py imports the tree's own tools/codemap/typing_query.py and tools/headers/cscan.py (no vendored copies)
and parses its arguments; building a table needs a runtime merge and a code map, which this test does not use."""
import contextlib
import io
import sys
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS / 'typing'))


class Builder(unittest.TestCase):
    def test_imports_the_tree_modules_and_parses(self):
        import rt_build
        self.assertTrue(Path(rt_build.tq.__file__).resolve().samefile(TOOLS / 'codemap' / 'typing_query.py'))
        self.assertTrue(Path(rt_build.cscan.__file__).resolve().samefile(TOOLS / 'headers' / 'cscan.py'))
        with contextlib.redirect_stdout(io.StringIO()) as out, self.assertRaises(SystemExit) as e:
            rt_build.main(['--help'])
        self.assertEqual(e.exception.code, 0)
        self.assertIn('--to-rev', out.getvalue())


if __name__ == '__main__':
    unittest.main()
