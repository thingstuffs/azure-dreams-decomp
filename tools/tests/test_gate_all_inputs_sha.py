"""tools/build/gate_all.py: legacy_inputs_sha is stable and reacts to the absolute symbol list.

Hermetic: split_records and window_rows are monkeypatched to return nothing (real ledger/ data is
never read) and gate_all.ROOT is monkeypatched to a throwaway temp tree, so no real repo file is
read or written.

    ./.venv/bin/python3 -m pytest tools/tests/test_gate_all_inputs_sha.py -q
"""
import importlib.util
import tempfile
import unittest
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
_spec = importlib.util.spec_from_file_location("gate_all_under_test", REPO / "tools/build/gate_all.py")
gate_all = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(gate_all)


class InputsSha(unittest.TestCase):
    def setUp(self):
        self._root = gate_all.ROOT
        self._split_records = gate_all.split_records
        self._window_rows = gate_all.window_rows
        # hermetic: no real ledger/ read for the split-record or row-table contributions
        gate_all.split_records = lambda cont, name: []
        gate_all.window_rows = lambda: {}
        self._tmpdir = tempfile.TemporaryDirectory()
        self.tmp = Path(self._tmpdir.name)
        (self.tmp / "config" / "overlays").mkdir(parents=True)
        gate_all.ROOT = self.tmp
        self.addCleanup(self._tmpdir.cleanup)
        self.addCleanup(lambda: setattr(gate_all, "ROOT", self._root))
        self.addCleanup(lambda: setattr(gate_all, "split_records", self._split_records))
        self.addCleanup(lambda: setattr(gate_all, "window_rows", self._window_rows))

    def _yaml(self, stem):
        p = self.tmp / "config/overlays" / f"{stem}.overlay.yaml"
        p.write_text(f"name: {stem}\n")
        return p

    def test_sha_changes_when_the_abs_syms_file_changes(self):
        # config/overlays/abs_syms.txt (round 95 equate migration) resolves names every window's rows reference
        y = self._yaml("town_scene")
        before = gate_all.legacy_inputs_sha(y)
        (self.tmp / "config/overlays/abs_syms.txt").write_text("D_80701DC4_0 = 0x80701DC4;\n")
        mid = gate_all.legacy_inputs_sha(y)
        (self.tmp / "config/overlays/abs_syms.txt").write_text("D_80701DC4_0 = 0x80701DC4;\nT_80010000 = 0x80010000;\n")
        after = gate_all.legacy_inputs_sha(y)
        self.assertNotEqual(before, mid)
        self.assertNotEqual(mid, after)

    def test_sha_stable_when_nothing_changes(self):
        y = self._yaml("dungeon_deep_0a68")
        self.assertEqual(gate_all.legacy_inputs_sha(y), gate_all.legacy_inputs_sha(y))


if __name__ == "__main__":
    unittest.main()
