"""Same-image copy links (tools/gate/linklist.py copy_link_*): the opt-in record, the rule, the object rewrite,
window inputs and the link-graph round trip.  No retail data; the object test needs mipsel binutils."""
import importlib.util
import json
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
from test_linklist import Fixture, image, HOME, COPY, K  # noqa: E402

CALLER = "dungeon/func_80F8E000"       # a home row inside bank_fad000 (no link-list entry of its own)
CALLER_FOFF = 0xFAE800


class Rule(Fixture):
    def setUp(self):
        super().setUp()
        self.tables = self.pair()

    def record(self, units):
        K.write_copy_links(self.root, units)

    def test_rule_picks_the_copy_in_the_image(self):
        self.assertEqual(K.copy_link_target(self.tables, "dungeon/bank_fad000", 0x80F8A664), 0x8016DE64)
        # the home's true-space entry vma names the same TU
        self.assertEqual(K.copy_link_target(self.tables, "dungeon/bank_fad000", 0x80173E64), 0x8016DE64)

    def test_home_image_and_unknown_symbols_refuse(self):
        with self.assertRaisesRegex(ValueError, "home of"):
            K.copy_link_target(self.tables, "dungeon/bank_fa7000", 0x80F8A664)
        with self.assertRaisesRegex(ValueError, "names 0 placed homes"):
            K.copy_link_target(self.tables, "dungeon/bank_fad000", 0x80F8A000)
        with self.assertRaisesRegex(ValueError, "not a link-list load image"):
            K.copy_link_target(self.tables, "dungeon/check_x", 0x80F8A664)

    def test_two_instances_in_one_image_are_ambiguous(self):
        twin = dict(COPY, row="dungeon/func_80F90700", foff="0xFB0700", vma="0x8016DF00")
        self.write(image("bank_fa7000", "0xFA7000", "0x80170800", [HOME]),
                   image("bank_fad000", "0xFAD000", "0x8016A800", [COPY, twin]))
        with self.assertRaisesRegex(ValueError, "holds 2 instances"):
            K.copy_link_target(K.load(self.root), "dungeon/bank_fad000", 0x80F8A664)

    def test_source_disambiguates_homes_at_the_same_address(self):
        twin = dict(HOME, row="dungeon/func_80F96664", home="dungeon/func_80F96664",
                    tu="src/dungeon/other.c", foff="0xFB6664")
        self.write(image("bank_fa7000", "0xFA7000", "0x80170800", [HOME]),
                   image("bank_fad000", "0xFAD000", "0x8016A800", [COPY]),
                   image("bank_fb3000", "0xFB3000", "0x80170800", [twin]))
        self.record({CALLER: {"func_80173E64": "func_8016DE64"}})
        with self.assertRaisesRegex(ValueError, "names 2 placed homes"):
            K.copy_link_renames(self.root, CALLER, "dungeon/bank_fad000")

        self.record({CALLER: {"func_80173E64": {"copy": "func_8016DE64", "source": HOME["tu"]}}})
        self.assertEqual(K.copy_link_renames(self.root, CALLER, "dungeon/bank_fad000"),
                         {"func_80173E64": "func_8016DE64"})
        self.assertEqual(K.copy_link_files(self.root, [CALLER]),
                         ["config/link/copy_links.json", "config/link/dungeon/bank_fa7000.json",
                          "config/link/dungeon/bank_fad000.json"])

        self.record({CALLER: {"func_80173E64": {"copy": "func_8016DE64", "source": "src/dungeon/missing.c"}}})
        with self.assertRaisesRegex(ValueError, "names 0 placed homes in src/dungeon/missing.c"):
            K.copy_link_renames(self.root, CALLER, "dungeon/bank_fad000")

        self.record({CALLER: {"func_80173E64": {"copy": "func_8016DE64", "source": twin["tu"]}}})
        with self.assertRaisesRegex(ValueError, "holds 0 instances"):
            K.copy_link_renames(self.root, CALLER, "dungeon/bank_fad000")

    def test_record_is_checked_against_the_rule(self):
        self.assertEqual(K.copy_link_renames(self.root, CALLER, "dungeon/bank_fad000"), {})
        self.record({CALLER: {"func_80F8A664": "func_8016DE64"}})
        self.assertEqual(K.copy_link_renames(self.root, CALLER, "dungeon/bank_fad000"),
                         {"func_80F8A664": "func_8016DE64"})
        self.assertEqual(K.copy_link_renames(self.root, CALLER, container="dungeon", foff=CALLER_FOFF),
                         {"func_80F8A664": "func_8016DE64"})
        self.record({CALLER: {"func_80F8A664": "func_8016DE68"}})
        with self.assertRaisesRegex(ValueError, "the record says"):
            K.copy_link_renames(self.root, CALLER, "dungeon/bank_fad000")
        with self.assertRaisesRegex(ValueError, "no load image"):
            self.record({CALLER: {"func_80F8A664": "func_8016DE64"}})
            K.copy_link_renames(self.root, CALLER, container="dungeon", foff=0x100)

    def test_row_outside_load_images_is_checked_in_its_registering_view(self):
        caller = {"row": "dungeon/func_80FE0100", "home": "dungeon/func_80FE0100", "tu": "src/dungeon/caller.c",
                  "foff": "0xFE0100", "vma": "0x80700100", "size": 16, "bindings": {}}
        copy = dict(COPY, row="dungeon/func_80FE0200", foff="0xFE0200", vma="0x80700200")
        self.write(image("bank_fa7000", "0xFA7000", "0x80170800", [HOME]),
                   image("diag_fe0000", "0xFE0000", "0x80700000", [caller, copy], size="0x1000", layout=None))
        self.record({caller["row"]: {"func_80F8A664": "func_80700200"}})
        self.assertEqual(K.copy_link_renames(self.root, caller["row"], container="dungeon", foff=0xFE0100),
                         {"func_80F8A664": "func_80700200"})
        self.assertEqual(K.copy_link_renames(self.root, caller["row"], "dungeon/diag_fe0000"),
                         {"func_80F8A664": "func_80700200"})
        # only the offset the view registers the row at, and only for a home entry
        with self.assertRaisesRegex(ValueError, "no load image"):
            K.copy_link_renames(self.root, caller["row"], container="dungeon", foff=0xFE0104)
        self.record({copy["row"]: {"func_80F8A664": "func_80700200"}})
        with self.assertRaisesRegex(ValueError, "no load image"):
            K.copy_link_renames(self.root, copy["row"], container="dungeon", foff=0xFE0200)
        self.record({caller["row"]: {"func_80F8A664": "func_80700204"}})
        with self.assertRaisesRegex(ValueError, "the record says"):
            K.copy_link_renames(self.root, caller["row"], container="dungeon", foff=0xFE0100)

    def test_record_schema(self):
        (self.root / "config/link/copy_links.json").write_text(json.dumps(
            {"schema": K.COPY_SCHEMA, "units": {CALLER: {"func_80F8A664": "D_8016DE64"}}}))
        with self.assertRaises(ValueError):
            K.copy_links(self.root)
        self.record({})
        self.assertFalse((self.root / "config/link/copy_links.json").exists())
        self.assertEqual(K.copy_links(self.root), {})

    def test_window_inputs_bind_the_record_and_the_callee_lists(self):
        self.assertEqual(K.window_files(self.root, [CALLER]), [])
        self.record({CALLER: {"func_80F8A664": "func_8016DE64"}})
        self.assertEqual(K.window_files(self.root, [CALLER]),
                         ["config/link/copy_links.json", "config/link/dungeon/bank_fa7000.json",
                          "config/link/dungeon/bank_fad000.json"])

    def test_link_lists_ignore_the_record_file(self):
        self.record({CALLER: {"func_80F8A664": "func_8016DE64"}})
        self.assertEqual(set(K.load(self.root)[0]), {"dungeon/bank_fa7000", "dungeon/bank_fad000"})

    def test_load_views_match_the_production_selection(self):
        sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'link'))
        from combined import selected_images
        docs = {"town/a": {"vma": "0x80016000"}, "town/b": {"vma": "0x80017800"}, "dungeon/bank_1": {"vma": 1},
                "dungeon/engine": {"vma": 2}, "main/x": {"vma": "0x80016000"}}
        self.assertEqual(sorted(i for i, d in docs.items() if K.is_load_view(i, int(str(d["vma"]), 0))),
                         selected_images(docs))


@unittest.skipUnless(shutil.which("mipsel-linux-gnu-as") and shutil.which(K.OBJCOPY), "mipsel binutils")
class Object(Fixture):
    def test_object_reference_binds_to_the_copy(self):
        self.pair()
        src = self.root / "c.s"
        src.write_text(".section .text.func_80F8E000,\"ax\"\n.globl func_80F8E000\nfunc_80F8E000:\n"
                       " jal func_80F8A664\n nop\n jal func_800AB464\n nop\n")
        obj = self.root / "c.o"
        subprocess.run(["mipsel-linux-gnu-as", "-EL", "-march=r3000", "-o", str(obj), str(src)], check=True)
        self.assertEqual(K.copy_link_object(self.root, CALLER, obj, "dungeon/bank_fad000"), {})
        K.write_copy_links(self.root, {CALLER: {"func_80F8A664": "func_8016DE64"}})
        log = self.root / "copylink.txt"
        self.assertEqual(K.copy_link_object(self.root, CALLER, obj, "dungeon/bank_fad000", log=log),
                         {"func_80F8A664": "func_8016DE64"})
        names = subprocess.run([K.NM, str(obj)], capture_output=True, text=True, check=True).stdout
        self.assertIn("U func_8016DE64", names); self.assertNotIn("func_80F8A664", names)
        self.assertIn("U func_800AB464", names)
        self.assertEqual(log.read_text(), "func_80F8A664 -> func_8016DE64\n")
        # a record naming a symbol the object does not import fails closed
        with self.assertRaisesRegex(ValueError, "does not import"):
            K.copy_link_object(self.root, CALLER, obj, "dungeon/bank_fad000")


class Graph(Fixture):
    def test_graph_compare_sees_the_record(self):
        sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'link'))
        import graph as G
        self.pair()
        K.write_copy_links(self.root, {CALLER: {"func_80F8A664": "func_8016DE64"}})

        class Fake:
            def documents(self, validate=False):
                return {}
            def stats(self):
                return {}
            def __init__(self, links):
                self.links = links
            def copy_links(self):
                return self.links
        _, holds = G.compare(Fake({CALLER: {"func_80F8A664": "func_8016DE64"}}), self.root / "config/link")
        self.assertFalse([h for h in holds if h['image'] == 'copy_links'])
        _, holds = G.compare(Fake({}), self.root / "config/link")
        self.assertEqual([h['image'] for h in holds if h['image'] == 'copy_links'], ['copy_links'])


class Stated(Fixture):
    """A record that states the copy by its file offset, compared with its home on a synthetic disc."""
    X = 0x8016DE64
    LINKS = {"func_80F8A664": {"copy": "func_8016DE64", "source": HOME["tu"], "foff": "0xFB0664"}}
    # lui v0,%hi; lw v0,%lo(v0); jal; addiu sp; then nops to 56 bytes
    BODY = [0x3C028001, 0x8C421234, 0x0C005000, 0x27BDFFE8] + [0] * 10
    MOVED = [0x3C028002, 0x8C424321, 0x0C006000, 0x27BDFFE8] + [0] * 10

    def setUp(self):
        super().setUp()
        self.pair()
        lint = self.root / "ledger/splits"
        lint.mkdir(parents=True)
        self.caller(0x8016DE64 - 0xFB0664 + CALLER_FOFF)
        self.disc(self.BODY, self.MOVED)

    def caller(self, vma, count=1):
        rec = {"func_vram": "func_80F8E000", "true_name": "func_%08X" % vma, "foff": CALLER_FOFF, "size": 16}
        (self.root / "ledger/splits/dungeon.jsonl").write_text((json.dumps(rec) + "\n") * count)
        K._split_places.cache_clear()

    def disc(self, home, copy, second=None):
        d = self.root / "work/disc/containers"
        d.mkdir(parents=True, exist_ok=True)
        with (d / "DUNGEON_DUNGEON.BIN").open("wb") as f:
            for foff, words in ((0xFAA664, home), (0xFB0664, copy), (0xFB0700, second or copy)):
                f.seek(foff)
                f.write(struct.pack("<%dI" % len(words), *words))

    def renames(self, links=None, image=None):
        K.write_copy_links(self.root, {CALLER: links or self.LINKS})
        return K.copy_link_renames(self.root, CALLER, image, container="dungeon", foff=CALLER_FOFF)

    def refuses(self, message, links=None):
        with self.assertRaisesRegex(ValueError, message):
            self.renames(links)

    def test_equal_apart_from_addresses(self):
        want = {"func_80F8A664": "func_8016DE64"}
        self.assertEqual(self.renames(), want)
        self.assertEqual(self.renames(image="dungeon/check_x"), want)        # the image does not decide it
        self.assertIn("ledger/splits/dungeon.jsonl", K.copy_link_files(self.root, [CALLER]))

    def test_the_copy_of_the_tool_that_the_build_runs(self):
        root = Path(K.__file__).resolve().parents[2]
        for name, place in (("tools/gate/linklist.py", "build_ovl/tools/linklist.py"),
                            ("tools/lint/placed_copies.py", "tools/lint/placed_copies.py")):
            (self.root / place).parent.mkdir(parents=True, exist_ok=True)
            shutil.copy(root / name, self.root / place)
        spec = importlib.util.spec_from_file_location("linklist_of_the_build", self.root / "build_ovl/tools/linklist.py")
        tool = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(tool)
        self.assertEqual(tool._relocations(self.BODY, self.BODY, 0x80170000, 0x80170000)[0], [])

    def test_one_of_two_copies_in_the_image(self):
        twin = dict(COPY, row="dungeon/func_80F90700", foff="0xFB0700", vma="0x8016DF00")
        self.write(image("bank_fa7000", "0xFA7000", "0x80170800", [HOME]),
                   image("bank_fad000", "0xFAD000", "0x8016A800", [COPY, twin]))
        self.assertEqual(self.renames(), {"func_80F8A664": "func_8016DE64"})
        self.refuses("does not run at", {"func_80F8A664": dict(self.LINKS["func_80F8A664"], foff="0xFB0700")})

    def test_words_that_differ_refuse(self):
        self.disc(self.BODY, self.MOVED[:3] + [0x27BDFFE0] + self.MOVED[4:])
        self.refuses("differs from its home on the disc: word 3")

    def test_addresses_that_do_not_correspond_refuse(self):
        body, moved = list(self.BODY), list(self.MOVED)
        body[4], moved[4] = 0x0C005000, 0x0C007000                           # one target at home, two in the copy
        self.disc(body, moved)
        self.refuses("not one-to-one")

    def test_home_is_no_copy_and_other_places_refuse(self):
        link = self.LINKS["func_80F8A664"]
        self.refuses("is the home itself", {"func_80F8A664": dict(link, foff="0xFAA664")})
        self.refuses("no link list places", {"func_80F8A664": dict(link, foff="0xFB0668")})

    def test_a_routine_of_another_home_refuses(self):
        other = dict(HOME, row="dungeon/func_80F90700", home="dungeon/func_80F90700", tu="src/dungeon/other.c",
                     foff="0xFB0700", vma="0x8016DF00")
        self.write(image("bank_fa7000", "0xFA7000", "0x80170800", [HOME]),
                   image("bank_fad000", "0xFAD000", "0x8016A800", [COPY, other]))
        link = dict(self.LINKS["func_80F8A664"], foff="0xFB0700", copy="func_8016DF00")
        self.refuses("holds dungeon/func_80F90700", {"func_80F8A664": link})

    def test_two_homes_that_fit_refuse(self):
        twin = dict(HOME, row="dungeon/func_80F96664", home="dungeon/func_80F96664", foff="0xFB6664")
        self.write(image("bank_fa7000", "0xFA7000", "0x80170800", [HOME]),
                   image("bank_fad000", "0xFAD000", "0x8016A800", [COPY]),
                   image("bank_fb3000", "0xFB3000", "0x80170800", [twin]))
        self.refuses("names 2 placed homes", {"func_80173E64": self.LINKS["func_80F8A664"]})

    def two_homes(self, home, other, copy, *entries, copy_of=HOME):
        """HOME in one bank, a second home at 0xFB6664 in another, the copy in a third; ENTRIES: (foff, home row or None, words)."""
        twin = dict(HOME, row="dungeon/func_80F96664", home="dungeon/func_80F96664", foff="0xFB6664", tu="src/dungeon/other.c")
        rows = {"dungeon/func_80F8A664": HOME["tu"], twin["row"]: twin["tu"]}
        banks = {0xFA7000: [HOME], 0xFAD000: [dict(COPY, home=copy_of["row"], tu=copy_of["tu"]) if copy_of is HOME else
                                              dict(COPY, home=twin["row"], tu=twin["tu"])], 0xFB3000: [twin]}
        vma = {0xFA7000: 0x80170800, 0xFAD000: 0x8016A800, 0xFB3000: 0x80170800}
        self.disc(home, copy)
        with (self.root / "work/disc/containers/DUNGEON_DUNGEON.BIN").open("r+b") as f:
            for foff, words in [(0xFB6664, other), *((e[0], e[2]) for e in entries)]:
                f.seek(foff)
                f.write(struct.pack("<%dI" % len(words), *words))
        for foff, owner, words in entries:
            if owner is not None:
                bank = max(b for b in banks if b <= foff)
                row = "dungeon/func_%08X" % (0x7FFE0000 + foff)
                rows.setdefault(row, "src/dungeon/callee_%X.c" % foff)
                owner = owner or row
                banks[bank].append(dict(row=row, home=owner, tu=rows[owner], foff="0x%X" % foff,
                                        vma="0x%X" % (vma[bank] + foff - bank), size=4 * len(words)))
        self.write(*(image("bank_%x" % b, "0x%X" % b, "0x%X" % vma[b], sorted(e, key=lambda x: int(x["foff"], 16)))
                     for b, e in banks.items()))

    @staticmethod
    def calling(address):
        return [0x0C000000 | (address & 0x0FFFFFFF) >> 2, 0, 0x27BDFFE8] + [0] * 11

    ONE, TWO = [0x24020001, 0x03E00008, 0, 0], [0x24020002, 0x03E00008, 0, 0]          # li v0,1 (li v0,2); jr ra
    OTHER = {"func_80F96664": {"copy": "func_8016DE64", "source": "src/dungeon/other.c", "foff": "0xFB0664"}}

    def test_what_the_copy_calls_tells_two_homes_with_the_same_words_apart(self):
        """HOME calls the routine at 0xFA8000 and the other home the one at 0xFB4000; the copy calls a placement of one of them."""
        first, second = "dungeon/func_%08X" % (0x7FFE0000 + 0xFA8000), "dungeon/func_%08X" % (0x7FFE0000 + 0xFB4000)
        words = self.calling(0x80171800), self.calling(0x80171800), self.calling(0x8016B800)
        for called, body, right, wrong, of in ((first, self.ONE, self.LINKS, self.OTHER, HOME), (second, self.TWO, self.OTHER, self.LINKS, None)):
            callees = (0xFA8000, "", self.ONE), (0xFB4000, "", self.TWO), (0xFAE000, called, body)
            with self.subTest(called=called):
                self.two_homes(*words, *callees, copy_of=of or dict(row="", tu=""))
                self.assertEqual(self.renames(right), {next(iter(right)): "func_8016DE64"})
                self.refuses("holds dungeon/", wrong)                         # the link list and the record have to agree
                self.two_homes(*words, *callees, copy_of=dict(row="", tu="") if of else HOME)      # both name the wrong home
                self.refuses("do not single out the one named.*reaches 0x8016B800 there", wrong)

    def test_a_called_routine_that_no_list_has_is_told_by_its_words(self):
        first = "dungeon/func_%08X" % (0x7FFE0000 + 0xFA8000)
        words = self.calling(0x80171800), self.calling(0x80171800), self.calling(0x8016B800)
        self.two_homes(*words, (0xFA8000, "", self.ONE), (0xFB4000, None, self.TWO), (0xFAE000, first, self.ONE))
        self.assertEqual(self.renames(), {"func_80F8A664": "func_8016DE64"})
        self.two_homes(*words, (0xFA8000, "", self.ONE), (0xFB4000, None, self.ONE), (0xFAE000, first, self.ONE))
        self.refuses("other.c dungeon/func_80F96664 open word 0: nothing says")

    def test_two_homes_that_reach_the_same_or_neither_refuse(self):
        same = self.calling(0x80012340)                                       # the main program: the same routine for all
        self.two_homes(same, same, same)
        self.refuses("agrees; src/dungeon/other.c dungeon/func_80F96664 agrees")
        self.two_homes(same, same, self.calling(0x80012380))
        self.refuses("differs word 0 .*other.c dungeon/func_80F96664 differs word 0")
        self.two_homes(same, self.calling(0x80012380), same)
        self.assertEqual(self.renames(), {"func_80F8A664": "func_8016DE64"})
        self.two_homes(same, same[:2] + [0x27BDFFE0] + same[3:], self.calling(0x80012380))     # one home has the words: they decide, as before
        self.assertEqual(self.renames(), {"func_80F8A664": "func_8016DE64"})

    def test_data_that_no_list_names_does_not_decide(self):
        """The same words with a table of each bank: nothing says whose table it is."""
        load = lambda a: [0x3C020000 | (a + 0x8000) >> 16, 0x8C420000 | a & 0xFFFF] + [0] * 12
        self.two_homes(load(0x80173000), load(0x80173100), load(0x8016D000))
        self.refuses("open word 1: nothing says whether 0x8016D000 there is 0x80173000 at home")

    def test_a_copy_in_another_load_refuses(self):
        self.caller(0x80100000)
        self.refuses("not in the caller's load")
        self.caller(0x8016DE64 - 0xFB0664 + CALLER_FOFF, count=2)
        self.refuses("has 2 split records")

    def test_without_the_disc_it_refuses(self):
        (self.root / "work/disc/containers/DUNGEON_DUNGEON.BIN").unlink()
        self.refuses("retail container DUNGEON_DUNGEON.BIN is needed")

    def test_record_schema(self):
        link = self.LINKS["func_80F8A664"]
        for bad in (dict(link, foff=0xFB0664), dict(link, foff="0xfb0664"), {"copy": link["copy"], "foff": link["foff"]}):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                self.renames({"func_80F8A664": bad})


if __name__ == "__main__":
    unittest.main()
