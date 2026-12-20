#!/usr/bin/env python3
"""Regenerate src/<container>/INDEX.md from the ledger: one row per function with its CURRENT recipe.

    python3 tools/gen_src_index.py            # all containers (also run by tools/status.py)

An image whose rows all live in other folders (MAIN: src/frontend) still gets src/<image>/INDEX.md, with a header
line saying so: tools/census.py and tools/fidelity/split_fingerprint.py treat a missing src/<image>/ as "no sources for
this image", and tools/build/land_make.py and tools/fidelity/slus_recipe.py find these files as src/*/INDEX.md.

Columns: file | function | bytes | compiler | level | module | pins.  `compiler` is ledger/rows.jsonl `cfg` (the
recipe the row is gated at), `level` ledger/levels.jsonl, `module` ledger/modules.jsonl, `pins` the live pin sites
of the src text.  Until 2026-10-01 these files were written once at import (061b85f8d) and never refreshed: 4,271 of
6,756 compiler cells were stale after rounds 55-84 moved recipes.
"""
import collections
import json
import os
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from common import rows, LEDGER, read_jsonl  # noqa: E402
from decoded_images import manifests, number
from source_layout import row_path as layout_row_path
from pin_census import sites_of  # noqa: E402


# Fixed descriptions of a container folder's own file naming, printed under the generated line (they describe the
# pattern, never a particular address).
FOLDER_NOTES = {
    "slus": (
        "Files named `w_<address>.c` hold one executable row each whose code has no feature folder yet: the name is "
        "the row id, the address where the row's first function starts in the executable, and the table below lists "
        "each such file with that id. Files named `w_<address>_owned.c` are not rows: each is a physical compile "
        "unit that defines the data its member rows share and includes those row files, together with the generated "
        "partition views under `build/partition_sources/`, so the group builds as one translation unit "
        "(docs/SLUS_PARTITIONS.md). The other `*_owned.c` files here are owner units of the same kind."
    ),
}


def folder_note(container):
    """The fixed description of a container folder's file naming, else None."""
    return FOLDER_NOTES.get(container)


def elsewhere_note(container, display_paths):
    """The header line of an index none of whose rows has its file in src/<container>/, else None."""
    paths = list(display_paths)
    if not paths or any(not p.startswith("../") for p in paths):
        return None
    folders = sorted({p.split("/")[1] for p in paths if p.count("/") >= 2})
    return (f"No C lives in src/{container}/: every row below has its file in another folder ("
            + ", ".join(f"src/{f}/" for f in folders) + "), linked relative to this index.")


def main():
    lev = {r["id"]: r.get("level") for r in read_jsonl(LEDGER / "levels.jsonl")}
    mod = {r["id"]: r.get("module", "") for r in read_jsonl(LEDGER / "modules.jsonl")}
    by = collections.defaultdict(list)
    for r in rows():
        by[r["id"].split("/")[0]].append(r)
    decoded = collections.defaultdict(list)
    for image in manifests(ROOT):
        container = image['image'].split('/', 1)[0]
        decoded[container].append(image)
    for c, rs in sorted(by.items()):
        d = ROOT / "src" / c
        if not (d / "INDEX.md").exists():
            continue
        table = []
        for r in sorted(rs, key=lambda r: r["id"]):
            name = r["id"].split("/", 1)[1]
            p = layout_row_path(r, ROOT)
            # LL7 (decision 65): a container's rows can live under another subsystem folder (MAIN.BIN code in
            # src/frontend) - link relative to this INDEX.md instead of assuming src/<container>/.
            display_path = Path(os.path.relpath(p, d)).as_posix()
            pins = len(list(sites_of(p.read_text(errors="replace")))) if p.exists() else ""
            lv = lev.get(r["id"])
            table.append((display_path, f"| {display_path} | {name} | {r.get('size', '')} | {r['cfg']} | "
                                        f"{'' if lv is None else lv} | {mod.get(r['id'], '')} | {pins} |"))
        sections, decoded_paths = [], []
        for image in decoded[c]:
            base = number(image['address'])
            entries = [(unit, function) for unit in image['units'] for function in unit['functions']]
            sections.extend(["", f"## Decoded image `{image['image']}`", "",
                             "| file | function | decoded offset | bytes | compiler | placement |",
                             "|---|---|---:|---:|---|---|"])
            for unit, function in sorted(entries, key=lambda entry: number(entry[1]['address'])):
                source = Path(os.path.relpath(ROOT / unit['source'], d)).as_posix()
                decoded_paths.append(source)
                offset = number(function['address']) - base
                recipe = unit['compiler'] + unit['flags']
                sections.append(f"| {source} | {function['name']} | 0x{offset:04X} | "
                                f"{number(function['size'])} | {recipe} | {unit.get('placement', '')} |")
        note = elsewhere_note(c, [path for path, _ in table] + decoded_paths)
        out = [f"# {c}: {len(rs)} rows", "",
               "Generated by tools/gen_src_index.py from the ledger (recipe = ledger/rows.jsonl cfg); do not edit by hand.", ""]
        out += [note, ""] if note else []
        described = folder_note(c)
        out += [described, ""] if described else []
        out += ["| file | function | bytes | compiler | level | module | pins |", "|---|---|---:|---|---:|---|---:|"]
        out += [line for _, line in table] + sections
        (d / "INDEX.md").write_text("\n".join(out) + "\n")
        print(f"{c}: {len(rs)} rows")


if __name__ == "__main__":
    main()
