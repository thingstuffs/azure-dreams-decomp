"""The view-root and journal environment of tools/build/gate_all.py, its window table under threads, and the row it restores."""
import contextlib, fcntl, os, shutil, subprocess, sys, tempfile, threading, time, unittest
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


class GateRootEnvTests(unittest.TestCase):
    """gate_all.py / container_check.py read their view root from GATE_BUILD_ROOT (default build_ovl)."""

    def constants(self, module, env_extra):
        code = ("import importlib.util,sys;"
                f"spec=importlib.util.spec_from_file_location('m',r'{ROOT}/tools/build/{module}');"
                "m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);"
                "print(m.B);print(getattr(m,'JOURNAL',''))")
        env = dict(os.environ); env.pop("GATE_BUILD_ROOT", None); env.pop("GATE_JOURNAL", None)
        env.update(env_extra)
        out = subprocess.run([sys.executable, "-c", code], capture_output=True, text=True,
                             env=env, cwd=str(ROOT), timeout=120)
        self.assertEqual(out.returncode, 0, out.stderr)
        return out.stdout.splitlines()

    def test_gate_all_defaults_unchanged(self):
        b, j = self.constants("gate_all.py", {})
        self.assertEqual(b, str(ROOT / "build_ovl"))
        self.assertEqual(j, str(ROOT / "ledger/gate.jsonl"))

    def test_gate_all_follows_the_environment(self):
        b, j = self.constants("gate_all.py", {"GATE_BUILD_ROOT": "build_ovl_gate",
                                              "GATE_JOURNAL": "/tmp/gate_proof.jsonl"})
        self.assertEqual(b, str(ROOT / "build_ovl_gate"))
        self.assertEqual(j, "/tmp/gate_proof.jsonl")

    def test_gate_journal_relative_is_repo_relative(self):
        _, j = self.constants("gate_all.py", {"GATE_JOURNAL": "work/x.jsonl"})
        self.assertEqual(j, str(ROOT / "work/x.jsonl"))

    def test_gate_all_locks_windows_only_in_an_isolated_root(self):
        code = ("import importlib.util,sys;"
                f"spec=importlib.util.spec_from_file_location('m',r'{ROOT}/tools/build/gate_all.py');"
                "m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);print(m.ISOLATED)")
        env = dict(os.environ); env.pop("GATE_BUILD_ROOT", None); env.pop("GATE_JOURNAL", None)
        r = subprocess.run([sys.executable, "-c", code], capture_output=True, text=True, env=env, cwd=str(ROOT))
        self.assertEqual(r.stdout.strip(), "False", r.stderr)
        env["GATE_BUILD_ROOT"] = "build_ovl_gate"
        r = subprocess.run([sys.executable, "-c", code], capture_output=True, text=True, env=env, cwd=str(ROOT))
        self.assertEqual(r.stdout.strip(), "True", r.stderr)

    def test_container_check_follows_the_same_root(self):
        self.assertEqual(self.constants("container_check.py", {})[0], str(ROOT / "build_ovl"))
        self.assertEqual(self.constants("container_check.py", {"GATE_BUILD_ROOT": "build_ovl_gate"})[0],
                         str(ROOT / "build_ovl_gate"))


class LazyCacheRaceTests(unittest.TestCase):
    """The window tables are built by threads (gate_all's workers, the sweeps).  A cache published
    before it is filled hands a peer a HALF table, and gate_all then journals a window's verdict
    under an inputs_sha that covers none of its src files - a later gate skips that window as
    "up to date" although its C changed (found on 1,850 of 2,175 windows, 2026-09-21)."""

    def build(self, threads):
        sys.path.insert(0, str(ROOT / "tools")); sys.path.insert(0, str(ROOT / "tools/build"))
        import importlib.util, common
        spec = importlib.util.spec_from_file_location("gate_all_t", ROOT / "tools/build/gate_all.py")
        g = importlib.util.module_from_spec(spec); spec.loader.exec_module(g)
        # Every window, but one row in twenty: the race is in publishing the table, not in its size.
        root = Path(tempfile.mkdtemp(prefix="window_rows_")); self.addCleanup(shutil.rmtree, root)
        (root / "ledger").mkdir()
        lines = (ROOT / "ledger/rows.jsonl").read_text().splitlines(keepends=True)
        (root / "ledger/rows.jsonl").write_text("".join(lines[::20]))
        g.ROOT = root
        common._WM = None; g._WROWS = None
        out = []
        with ThreadPoolExecutor(max_workers=threads) as ex:
            for r in ex.map(lambda _: dict(g.window_rows()), range(threads)):
                out.append(r)
        return out

    def test_every_thread_sees_the_whole_window_table(self):
        complete = self.build(1)[0]
        self.assertGreater(len(complete), 1000)
        for seen in self.build(8):
            self.assertEqual(len(seen), len(complete))
            self.assertEqual(sorted(seen), sorted(complete))


class GateCandidateRestoreTests(unittest.TestCase):
    """verify.gate_candidate restores the row it swapped out - but never over a newer text a
    concurrent landing wrote (the isolated landing runs while lanes gate)."""

    def setUp(self):
        sys.path.insert(0, str(ROOT / "tools"))
        import verify, common
        self.verify, self.common = verify, common
        self.d = Path(tempfile.mkdtemp(prefix="gate_cand_"))
        self.cp = self.d / "func_80000000.c"; self.cp.write_text("BEFORE\n")
        self.cand = self.d / "cand.c"; self.cand.write_text("CANDIDATE\n")
        self.row = {"kind": "overlay", "container": "town", "foff": 0, "size": 4,
                    "c_path": "town/func_80000000.c", "func": "func_80000000",
                    "gate_config": "config/overlays/town_x.overlay.yaml"}
        self._saved = (common.clean_path, common.covering_windows, verify.window_lock, verify.run_window_gate)
        common.clean_path = lambda row: self.cp
        common.covering_windows = lambda *a, **k: []
        verify.window_lock = lambda *a, **k: contextlib.nullcontext()

    def tearDown(self):
        (self.common.clean_path, self.common.covering_windows,
         self.verify.window_lock, self.verify.run_window_gate) = self._saved
        shutil.rmtree(self.d, ignore_errors=True)

    def test_the_row_is_restored_when_nothing_else_touched_it(self):
        self.verify.run_window_gate = lambda *a, **k: ("MATCH", "")
        res = self.verify.gate_candidate(self.row, self.cand)
        self.assertEqual(res["gate"], "MATCH")
        self.assertEqual(self.cp.read_text(), "BEFORE\n")

    def test_a_landing_that_wrote_the_row_meanwhile_is_not_reverted(self):
        def gate(*a, **k):
            self.cp.write_text("LANDED BY THE CASCADE\n")   # apply_candidates / sweep.py
            return ("MATCH", "")
        self.verify.run_window_gate = gate
        self.verify.gate_candidate(self.row, self.cand)
        self.assertEqual(self.cp.read_text(), "LANDED BY THE CASCADE\n")


if __name__ == "__main__":
    unittest.main()
