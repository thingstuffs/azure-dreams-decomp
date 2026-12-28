"""A test file that is started by its path runs its tests: without the two lines at its end it says nothing and ends with 0."""
from pathlib import Path
import re
import unittest

TOOLS = Path(__file__).resolve().parents[1]
MAIN = re.compile(r"^\s*if\s*\(?__name__\s*==\s*['\"]__main__['\"]", re.M)
NOT_ASKED = ('maspsx/',                           # taken over as it is
             'lanes/test_root_guard.py')          # no tests: a hook that the landing puts under the tests of others


def without_main(tools):
    files = [p.relative_to(tools).as_posix() for p in tools.rglob('test_*.py')]
    return sorted(f for f in files if not f.startswith(NOT_ASKED) and not MAIN.search((tools / f).read_text(errors='replace')))


class RunDirectly(unittest.TestCase):
    def test_every_test_file_starts_its_tests(self):
        self.assertEqual(without_main(TOOLS), [])


if __name__ == '__main__':
    unittest.main()
