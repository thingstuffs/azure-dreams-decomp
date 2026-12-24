"""Text functions of tools/fidelity/slus_recipe.py: a compiler entry of configure.py, and what a regenerated recipe may change."""
import sys
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(TOOLS), str(TOOLS / 'fidelity')]
from fidelity import slus_recipe as L  # noqa: E402
from slus_iso import set_tu_recipe  # noqa: E402


class PureTextTests(unittest.TestCase):
    CFG = 'x = 1\nCC_VER = {\n    "src/a.c": ("2.8.1", ""),\n    "src/b.c": ("2.7.2", "-G0"),\n}\nDEFAULT_CC = ("2.7.2", "")\n'

    def test_set_cc_ver_replaces_the_tus_line(self):
        out = L.set_cc_ver(self.CFG, "b", "2.7.2-cdk", "-G0", "note")
        self.assertIn('"src/b.c": ("2.7.2-cdk", "-G0"),  # note', out)
        self.assertEqual(out.count('"src/b.c"'), 1)
        self.assertIn('"src/a.c": ("2.8.1", ""),', out)

    def test_set_cc_ver_adds_a_line_for_a_default_tu(self):
        out = L.set_cc_ver(self.CFG, "c", "2.7.2-cdk", "", "note")
        lines = out.split("\n")
        self.assertEqual(lines[lines.index("}") - 1], '    "src/c.c": ("2.7.2-cdk", ""),  # note')

    def test_set_cc_ver_refuses_a_duplicate_entry(self):
        with self.assertRaises(ValueError):
            L.set_cc_ver(self.CFG.replace('"src/a.c"', '"src/b.c"'), "b", "2.8.1", "", "n")

    NINJA = ("build build/src/a.o: cc src/a.c | tools/cc.sh\n  ccver = 2.7.2\n  ccflags = \n  asflags = \n\n"
             "build build/src/b.o: cc src/b.c | tools/cc.sh\n  ccver = 2.8.1\n  ccflags = -G0\n  asflags = \n")

    def test_recipe_diff_only_on_the_moved_tus_lines(self):
        new = set_tu_recipe(self.NINJA, "a", "2.7.2-cdk", "-G0")
        self.assertEqual(L.recipe_diff_ok(self.NINJA, new, {"a"}), [])
        self.assertTrue(L.recipe_diff_ok(self.NINJA, new, {"b"}))                     # a changed but b was moved
        self.assertTrue(L.recipe_diff_ok(self.NINJA, new.replace("asflags = \n\nbuild", "asflags = x\n\nbuild"), {"a"}))
        self.assertTrue(L.recipe_diff_ok(self.NINJA, new + "build extra: cc x\n", {"a"}))

    def test_set_tu_recipe_needs_a_cc_edge(self):
        with self.assertRaises(ValueError):
            set_tu_recipe(self.NINJA, "zz", "2.8.1", "")


if __name__ == "__main__":
    unittest.main()
