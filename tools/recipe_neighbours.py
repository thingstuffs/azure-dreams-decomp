#!/usr/bin/env python3
"""Functions whose recorded compiler recipe differs from the recipe of the functions on both sides.

    recipe_neighbours.py [--root DIR] [--rows FILE] [--list]

One original source file was compiled in one way, so a short run of functions that stands between functions of one
other recipe is suspect: the recipe, or the C that was fitted to it, may be wrong.  Overlay functions are ordered by
their offset in the container; those of the executable are compared with the recipe of their region.

  overlays     the recipe is the compiler and the -O level.  -G is left out: no overlay function reads $gp.
  executable   SLUS_REGIONS, -G included.  The last region is Sony's sound library, not the game's own build.

An overlay run is reported when it has at most MAX_RUN functions, the neighbours within MAX_GAP bytes have one other
recipe, and each neighbouring run is longer than it.  At the edge of a bank only one neighbour is that near.  What
stands alone, with no neighbour within MAX_GAP on either side, is not seen.  A known case stands in
config/lint/recipe_neighbours.allow (id, recipe, reason); a row there that no longer applies is an error too, so the list
cannot go stale.

Exit: 0 nothing new, 1 findings or stale rows, 2 usage.
"""
import argparse, json, re, sys
from pathlib import Path

ACCEPTED = "config/lint/recipe_neighbours.allow"
MAX_RUN, MAX_GAP = 3, 0x800
# Contiguous blocks of the executable.  The -G borders follow the retail code: the blocks without -G0 read their small
# variables through $gp, the -G0 blocks never do.  The last block is LIBSPU, compiled by Sony: its recipe is the one
# our C matches with and says nothing about the game's compiler.
SLUS_REGIONS = (
    (0x80033AA8, 0x8004EB30, "2.7.2-cdk"),
    (0x8004EB30, 0x8004F558, "2.7.2-cdk -G0"),
    (0x8004F558, 0x80053D64, "2.7.2-cdk"),
    (0x80053D64, 0x8005CA90, "2.7.2-cdk -G0"),
    (0x8005CA90, 0x8005FE18, "2.7.2"),
)


def slus_region(address):
    """The recipe of the block of the executable that holds the address; None outside the known blocks."""
    return next((recipe for low, high, recipe in SLUS_REGIONS if low <= address < high), None)


def overlay_recipe(cfg):
    """Compiler and optimisation level of an overlay recipe; -O2 is the default and -G says nothing there."""
    words = cfg.replace("-G0", " ").replace("-G8", " ").replace("+", " ").split()
    return " ".join(w for w in words if w != "-O2")


def overlay_findings(rows):
    """[(row, recipe of both neighbours)] over the rows of one container."""
    code = sorted((r for r in rows if r.get("foff") is not None and r.get("cfg") and r["cfg"] != "platform-asm"
                   and r.get("row_kind") != "data" and not r["id"].split("/")[1].startswith("D_")), key=lambda r: r["foff"])
    runs = []
    for r in code:
        recipe = overlay_recipe(r["cfg"])
        near = bool(runs) and r["foff"] - (runs[-1][1][-1]["foff"] + runs[-1][1][-1]["size"]) <= MAX_GAP
        if near and runs[-1][0] == recipe:
            runs[-1][1].append(r)
        else:
            runs.append((recipe, [r], near))
    out = []
    for k, (recipe, run, near) in enumerate(runs):
        sides = [runs[k - 1]] if near else []
        sides += [runs[k + 1]] if k + 1 < len(runs) and runs[k + 1][2] else []
        if (len(run) <= MAX_RUN and sides and len({side[0] for side in sides}) == 1 and sides[0][0] != recipe
                and min(len(side[1]) for side in sides) > len(run)):
            out += [(r, sides[0][0]) for r in run]
    return out


def slus_findings(rows):
    """[(row, recipe of its region)] for the rows of the executable that are named by the address of their function."""
    out = []
    for r in rows:
        m = re.search(r"/w_([0-9A-F]{8})$", r["id"])
        want = m and slus_region(int(m[1], 16))
        if want and " ".join(r["cfg"].split()) != want:
            out.append((r, want))
    return out


def accepted(path):
    if not path.exists():
        return {}
    lines = [l.split("\t") for l in path.read_text().splitlines() if l.strip() and not l.startswith("#")]
    bad = [l[0] for l in lines if len(l) != 3 or not l[2].strip()]
    if bad:
        raise SystemExit("%s: a row needs id, recipe and reason: %s" % (path, ", ".join(bad)))
    return {l[0]: l[1] for l in lines[1:]}


def findings(rows_file):
    by = {}
    for line in Path(rows_file).read_text().splitlines():
        if line.strip():
            r = json.loads(line)
            by.setdefault(r["id"].split("/")[0], []).append(r)
    out = []
    for container, rows in sorted(by.items()):
        out += slus_findings(rows) if container == "slus" else overlay_findings(rows)
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    ap.add_argument("--rows", help="another row table than ledger/rows.jsonl")
    ap.add_argument("--list", action="store_true", help="also print the accepted ones")
    a = ap.parse_args(argv)
    known, seen, new = accepted(a.root / ACCEPTED), set(), 0
    for r, want in findings(a.rows or a.root / "ledger/rows.jsonl"):
        ok = known.get(r["id"]) == r["cfg"]
        seen.add(r["id"])
        new += not ok
        if not ok or a.list:
            print("%s  %s, neighbours %s%s" % (r["id"], r["cfg"], want, "  (accepted)" if ok else ""))
    stale = sorted(set(known) - seen)
    for i in stale:
        print("%s: stands in %s but no longer differs from its neighbours: remove the row" % (i, ACCEPTED))
    print("RECIPE NEIGHBOURS %s: %d new, %d accepted, %d stale" % ("FAIL" if new or stale else "ok", new, len(seen) - new, len(stale)))
    return 1 if new or stale else 0


if __name__ == "__main__":
    sys.exit(main())
