"""tools/recipe_neighbours.py: the odd recipe between equal ones, at a bank edge, and what must stay silent."""
import json, subprocess, sys, tempfile, unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS))
import recipe_neighbours as N  # noqa: E402

CDK, STOCK = "2.7.2-cdk-G0", "2.6.3-G0"


def bank(recipes, start=0x1000, size=0x40, container="dungeon", first=0):
    return [{"id": "%s/func_%08X" % (container, start + size * k), "foff": start + size * k, "size": size, "cfg": c}
            for k, c in enumerate(recipes, first)]


def odd(rows):
    return [(r["foff"], want) for r, want in N.overlay_findings(rows)]


class Neighbours(unittest.TestCase):
    def test_one_between_equal_neighbours(self):
        self.assertEqual(odd(bank([CDK] * 4 + [STOCK] + [CDK] * 4)), [(0x1100, "2.7.2-cdk")])

    def test_first_function_of_a_bank(self):
        # the monster spawner that started this check: nothing near before it, its own module behind it
        rows = bank([CDK] * 3) + bank([STOCK] + [CDK] * 3, start=0x9000)
        self.assertEqual(odd(rows), [(0x9000, "2.7.2-cdk")])

    def test_optimisation_level_counts_and_small_data_does_not(self):
        self.assertEqual(odd(bank([CDK + " -O1"] * 4 + [CDK] + [CDK + " -O1"] * 4)), [(0x1100, "2.7.2-cdk -O1")])
        self.assertEqual(odd(bank(["2.6.3"] * 4 + [STOCK] + ["2.6.3"] * 4)), [])

    def test_a_real_border_and_a_long_block_are_silent(self):
        self.assertEqual(odd(bank([CDK] * 9 + [STOCK] * 9)), [])
        self.assertEqual(odd(bank([CDK] * 9 + [STOCK] * 4 + [CDK] * 9)), [])

    def test_two_different_neighbours_are_silent(self):
        self.assertEqual(odd(bank([CDK] * 5 + ["2.7.2-G0"] + [STOCK] * 5)), [])

    def test_data_and_assembly_rows_are_no_neighbours(self):
        rows = bank([CDK] * 4 + ["platform-asm"] + [CDK] * 4)
        self.assertEqual(odd(rows), [])
        rows[4].update(cfg=STOCK, row_kind="data")
        self.assertEqual(odd(rows), [])

    def test_executable_regions(self):
        rows = [{"id": "slus/w_80054704", "cfg": "2.7.2-cdk -G0"}, {"id": "slus/w_80054705", "cfg": "2.7.2-cdk"},
                {"id": "slus/w_8005DA88", "cfg": "2.7.2"}, {"id": "slus/w_80034000", "cfg": "2.7.2-cdk "}, {"id": "slus/code", "cfg": "x"}]
        self.assertEqual([(r["id"], w) for r, w in N.slus_findings(rows)], [("slus/w_80054705", "2.7.2-cdk -G0")])

    def test_accepted_list_and_its_stale_rows(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d); (root / "ledger").mkdir(); (root / N.ACCEPTED).parent.mkdir(parents=True)
            rows = bank([CDK] * 4 + [STOCK] + [CDK] * 4)
            def run(cfg):
                (root / N.ACCEPTED).write_text("id\trecipe\treason\n%s\t%s\tproven\n" % (rows[4]["id"], cfg))
                (root / "ledger/rows.jsonl").write_text("".join(json.dumps(r) + "\n" for r in rows))
                return subprocess.run([sys.executable, str(TOOLS / "recipe_neighbours.py"), "--root", d], capture_output=True, text=True)
            self.assertEqual(run(STOCK).returncode, 0)
            self.assertEqual(run("2.7.2-G0").returncode, 1)          # accepted for another recipe
            rows[4]["cfg"] = CDK
            p = run(STOCK)
            self.assertEqual(p.returncode, 1); self.assertIn("remove the row", p.stdout)


if __name__ == "__main__":
    unittest.main()
