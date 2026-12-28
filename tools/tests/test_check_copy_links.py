"""tools/link/check_copy_links.py: wrong records and missing ones, on a synthetic tree and disc."""
import contextlib
import io
import json
from pathlib import Path
import struct
import subprocess
import sys
import unittest

sys.path[:0] = [str(Path(__file__).resolve().parent), str(Path(__file__).resolve().parents[1] / "link")]
import check_copy_links as C  # noqa: E402
import test_copy_links as T  # noqa: E402
from test_linklist import HOME, Fixture  # noqa: E402

K, CALLER, CALLER_FOFF = C.linklist, T.CALLER, T.CALLER_FOFF
SOURCE = "src/dungeon/caller.c"
RECORD = {"copy": "func_8016DE64", "source": HOME["tu"], "foff": "0xFB0664"}


def jal(address):
    return 0x0C000000 | (address & 0x0FFFFFFF) >> 2


class Tree(Fixture):
    X, BODY, MOVED = T.Stated.X, T.Stated.BODY, T.Stated.MOVED
    caller, disc = T.Stated.caller, T.Stated.disc

    def setUp(self):
        super().setUp()
        self.pair()
        (self.root / "ledger/splits").mkdir(parents=True)
        self.caller(0x8016C000)
        self.disc(self.BODY, self.MOVED)
        for name in ("MAIN_MAIN.BIN", "TOWN_TOWN.BIN", "OVMOVIE.BIN"):
            (self.root / "work/disc/containers" / name).write_bytes(b"")
        self.names("0x80173E64\tfunc_80173E64\tshow_thing\t-")
        rows = [dict(id=CALLER, container="dungeon", func="func_80F8E000", foff=CALLER_FOFF, size=16, c_path="overlays/dungeon/a.c"),
                dict(id=HOME["row"], container="dungeon", func="func_80F8A664", foff=0xFAA664, size=56, c_path="overlays/dungeon/b.c")]
        (self.root / "ledger/rows.jsonl").write_text("".join(json.dumps(r) + "\n" for r in rows))
        (self.root / "ledger/layout.jsonl").write_text(
            json.dumps({"id": CALLER, "path": SOURCE}) + "\n" + json.dumps({"id": HOME["row"], "path": HOME["tu"]}) + "\n")
        self.source("void show_thing(void);\nvoid caller(void) { show_thing(); }\n")
        (self.root / HOME["tu"]).write_text("void show_thing(void) { first(); }\n#define X func_80014000 func_80018000\n")
        self.calls(jal(self.X))

    def names(self, *lines):
        (self.root / "config/names.tsv").write_text("# table\n" + "".join(x + "\n" for x in lines))

    def source(self, text):
        path = self.root / SOURCE
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)

    def calls(self, *body):
        with (self.root / "work/disc/containers/DUNGEON_DUNGEON.BIN").open("r+b") as f:
            f.seek(CALLER_FOFF)
            f.write(struct.pack("<4I", *(list(body) + [0] * 4)[:4]))

    def found(self, record=None):
        K.write_copy_links(self.root, {CALLER: {"func_80173E64": record}} if record else {})
        return C.check(self.root)[2]


class Records(Tree):
    def test_a_right_record_passes(self):
        self.assertEqual(self.found(RECORD), [])

    def test_the_words_of_the_copy_are_compared(self):
        self.disc(self.BODY, self.MOVED[:3] + [0x27BDFFE0] + self.MOVED[4:])
        self.calls(jal(self.X))
        self.assertRegex(self.found(RECORD)[0], "differs from its home on the disc: word 3")

    def test_a_record_of_no_row(self):
        K.write_copy_links(self.root, {"dungeon/func_80F8E100": {"func_80173E64": RECORD}})
        self.assertIn("copy link: dungeon/func_80F8E100 is no row of ledger/rows.jsonl", C.check(self.root)[2])


class Calls(Tree):
    def test_a_missing_record_is_written_out(self):
        found = self.found()
        self.assertEqual(len(found), 1, found)
        self.assertIn("%s calls 0x8016DE64 at word 0" % CALLER, found[0])
        self.assertIn('"func_80173E64": %s' % json.dumps({k: RECORD[k] for k in ("copy", "foff", "source")}), found[0])

    def test_a_call_that_the_name_reaches_needs_none(self):
        self.calls(jal(0x80173E64))
        self.assertEqual(self.found(), [])

    def test_a_record_of_another_call_does_not_answer(self):
        self.names("0x80173E64\tfunc_80173E64\tshow_thing\t-", "0x80014000\tfunc_80014000\tother\t-")
        self.calls(jal(self.X), 0, jal(0x80014000))
        found = self.found(RECORD)
        self.assertEqual(len(found), 1, found)
        self.assertIn("calls 0x80014000 at word 2", found[0])

    def test_a_name_in_a_comment_does_not_count(self):
        self.source("/* show_thing func_8016DE64 */\nvoid caller(void) { }\n")
        self.assertNotIn("which it names", self.found()[0])

    def test_names_from_macros_inline_routines_and_labels_count(self):
        self.calls(jal(0x80014000), jal(0x80018000), jal(0x8001C000))
        (self.root / "include").mkdir()
        (self.root / "include/a.h").write_text(
            "#define FIRST() second()\nstatic inline int second(void) {\n    return func_80014000();\n}\n"
            '#define THIRD(a) \\\n    func_80018000(a)\nvoid fourth(int a) __asm__("func_8001C000");\n')
        self.source("void caller(void) { FIRST(); THIRD(1); fourth(2); }\n")
        self.assertEqual(self.found(), [])
        self.source("void caller(void) { FIRST(); }\n")
        self.assertEqual(len(self.found()), 2)

    def test_an_import_of_a_module_counts(self):
        self.assertEqual(len(self.found()), 1)
        (self.root / "config/overlays").mkdir()
        (self.root / "config/overlays/modules.json").write_text(json.dumps({"modules": [{
            "imports": [{"symbol": "func_80173E64", "kind": "function", "vma": self.X}], "members": [{"id": CALLER}]}]}))
        self.assertEqual(self.found(), [])

    def test_jumps_out_of_the_programs_are_data(self):
        self.calls(jal(0x80004000), jal(0x8E804000))
        self.assertEqual(self.found(), [])


class Command(Tree):
    def run_it(self):
        out = io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(out):
            argv, sys.argv = sys.argv, ["check_copy_links.py", "--root", str(self.root)]
            try:
                return C.main(), out.getvalue()
            finally:
                sys.argv = argv

    def test_exit_status(self):
        K.write_copy_links(self.root, {CALLER: {"func_80173E64": RECORD}})
        self.assertEqual(self.run_it()[0], 0)
        self.assertIn("1 records and the calls of 2 homes asked, all agree", self.run_it()[1])
        K.write_copy_links(self.root, {})
        self.assertEqual(self.run_it()[0], 1)
        (self.root / "work/disc/containers/TOWN_TOWN.BIN").unlink()
        self.assertEqual(self.run_it(), (2, "copy links NOT CHECKED: the retail container TOWN_TOWN.BIN is needed\n"))

    def test_the_program_starts_by_itself(self):
        done = subprocess.run([sys.executable, C.__file__, "--root", str(self.root)], capture_output=True, text=True)
        self.assertEqual(done.returncode, 1, done.stderr)
        self.assertIn("copy links: 0 records", done.stdout)


if __name__ == "__main__":
    unittest.main()
