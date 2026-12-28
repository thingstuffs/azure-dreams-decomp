#!/usr/bin/env python3
"""Are the records of config/link/copy_links.json right, and is one missing?

    check_copy_links.py [--root DIR]        one line per problem, exit 1; exit 2 when an input is missing

A name in a source leads to the address of the routine's home (config/names.tsv).  When a load holds a copy of that routine, its
callers there need a record that says so.  Two questions, asked of the whole tree, because a change that moves a home, splits it in
two or gives a place another home can make a record wrong, or needed, whose own files it does not touch:

  the records   linklist.copy_link_renames for every caller, as the build asks it when it links that caller
  the calls     every address that a home calls on the disc must be one that a name in its source leads to: the address of the name,
                or the one that a record of the caller or an import of its module gives instead

The calls are read from the retail containers; without them nothing is said (exit 2).  A name that the source has for another reason
can hide a missing record; the image build then finds it."""
import argparse
import collections
import json
from pathlib import Path
import re
import sys

HERE = Path(__file__).resolve()
sys.path.insert(0, str(HERE.parents[1]))
import source_layout  # noqa: E402
from gate import linklist  # noqa: E402

WORD = re.compile(r"\b[A-Za-z_]\w*\b")
COMMENT = re.compile(r"/\*.*?\*/|//[^\n]*", re.S)
DEFINE = re.compile(r"^[ \t]*#[ \t]*define[ \t]+(\w+)((?:[^\n]*\\\n)*[^\n]*)", re.M)
INLINE = re.compile(r"\b(?:inline|__inline__)\b[^;{}]*?\b(\w+)\s*\([^;{}]*\)\s*\{(.*?)^\}", re.M | re.S)
SPELLED = re.compile(r"func_([0-9A-Fa-f]{8})$")
LABEL = re.compile(r"\b(\w+)\s*\([^;{}()]*\)\s*(?:asm|__asm__)\s*\(\s*\"(\w+)\"\s*\)")
PROGRAMS = 0x80010000, 0x80200000
SYMBOL = re.compile(r"^\s*(\w+)\s*=\s*(0x[0-9A-Fa-f]+)", re.M)


class Missing(Exception):
    pass


def words(text):
    return set(WORD.findall(COMMENT.sub(" ", text)))


class Names:
    """The addresses that the words of a source lead to."""

    def __init__(self, root):
        self.at, self.inside = collections.defaultdict(set), collections.defaultdict(set)
        for line in (root / "config/names.tsv").read_text().splitlines():
            cells = line.split("\t")
            spelled = SPELLED.match(cells[1]) if len(cells) > 2 and cells[0].startswith("0x") else None
            if spelled:                                         # a name leads to the address in its old name
                self.at[cells[2]].add(int(spelled[1], 16))
        for table in sorted(root.glob("config/slus_*.symbols.txt")):
            for name, address in SYMBOL.findall(table.read_text()):
                self.at[name].add(int(address, 16))
        for top in ("include", "src"):
            for path in (root / top).rglob("*.h"):
                text = COMMENT.sub(" ", path.read_text(errors="replace"))
                for name, body in DEFINE.findall(text) + INLINE.findall(text):
                    self.inside[name] |= set(WORD.findall(body))
                for name, symbol in LABEL.findall(text):
                    self.inside[name].add(symbol)

    def reached(self, text):
        """{address: a word of the text that leads there}, with the words of the macros and inline routines that it uses"""
        found = words(text)
        found |= {symbol for _, symbol in LABEL.findall(text)}
        todo = [w for w in found if w in self.inside]
        while todo:
            new = self.inside[todo.pop()] - found
            found |= new
            todo += [w for w in new if w in self.inside]
        out = {}
        for word in sorted(found):
            spelled = SPELLED.match(word)
            for address in self.at.get(word, ()) or ([int(spelled[1], 16)] if spelled else ()):
                out.setdefault(address, word)
        return out


def module_imports(root):
    """{row: {address in the name of an import: address that the module link gives it}}"""
    path, out = root / "config/overlays/modules.json", {}
    for module in json.loads(path.read_text())["modules"] if path.is_file() else ():
        given = {}
        for one in module["imports"]:
            spelled = SPELLED.match(one["symbol"])
            if spelled and one["kind"] == "function":
                given[int(spelled[1], 16)] = one["vma"]
        for member in module["members"]:
            out[member["id"]] = given
    return out


def calls(root, entry):
    """{address: number of the word} of the calls that leave the body.  A target outside the memory that programs are loaded
    to is no call: some rows hold data, or a header in front of the code."""
    start, out = entry["vma"] + entry.get("body_offset", 0), {}
    body = linklist._entry_words(root, entry)
    for k, word in enumerate(body):
        if word >> 26 == 3:
            to = (start + 4 * k + 4) & 0xF0000000 | (word & 0x3FFFFFF) << 2
            if PROGRAMS[0] <= to < PROGRAMS[1] and not start <= to < start + 4 * len(body):
                out.setdefault(to, k)
    return out


def homes(root, tables):
    """The rows with a source of their own, as entries of a link list where one has them."""
    by_row = tables[2]
    for row in source_layout.registry(root).values():
        if row.get("source_row") or row["container"] not in linklist.RETAIL or not isinstance(row.get("foff"), int):
            continue
        entry = by_row.get(row["id"])
        if entry is not None and (entry["row"] != entry["home"] or entry["vma"] is None):
            continue
        yield entry or dict(row=row["id"], container=row["container"], foff=row["foff"], size=row["size"],
                            vma=linklist.caller_place(root, row["id"])[1])


def check_calls(root, tables):
    """(homes asked, [problem])"""
    names, imports, links = Names(root), module_imports(root), linklist.copy_links(root)
    asked, problems, read = 0, [], {}
    for entry in homes(root, tables):
        there = calls(root, entry)
        asked += 1
        if not there:
            continue
        path = source_layout.row_path(entry["row"], root)
        if path not in read:                                    # the routines of one unit see the same declarations
            read[path] = names.reached(path.read_text(errors="replace"))
        named = read[path]
        given = {home: copy for home, (copy, _) in links.get(entry["row"], {}).items()}
        given.update(imports.get(entry["row"], {}))
        leads = {given.get(address, address) for address in named}
        for address, k in sorted(there.items()):
            if address in leads:
                continue
            spot = linklist._stands_at(tables, entry, address)
            copy = tables[1].get(spot) if spot else None
            what = "copy link: %s calls 0x%08X at word %d and no name in its source leads there" % (entry["row"], address, k)
            home = tables[2].get(copy["home"]) if copy else None
            if home is not None and home is not copy:
                spelled = home["vma"] + home.get("body_offset", 0) if home["vma"] is not None else None
                what += "; %s 0x%X is a copy of %s" % (spot[0], spot[1], home["tu"])
                if spelled in named:
                    what += ', which it names: record "func_%08X": {"copy": "func_%08X", "foff": "0x%X", "source": "%s"}' % (
                        spelled, address, spot[1], home["tu"])
            problems.append(what)
    return asked, problems


def check_records(root):
    """(records asked, [problem])"""
    links, rows, problems = linklist.copy_links(root), source_layout.registry(root), []
    for row in sorted(links):
        if row not in rows:
            problems.append("copy link: %s is no row of ledger/rows.jsonl" % row)
            continue
        try:
            linklist.copy_link_renames(root, row, container=rows[row]["container"], foff=rows[row]["foff"])
        except ValueError as why:
            problems.append(str(why))
    return sum(map(len, links.values())), problems


def check(root):
    """(records asked, homes asked, [problem])"""
    root = Path(root).resolve()
    for container in linklist.RETAIL.values():
        if not (root / "work/disc/containers" / container).is_file():
            raise Missing("the retail container %s is needed" % container)
    tables, read = linklist.load(root), linklist.load
    linklist.load = lambda _root: tables            # nothing changes meanwhile; each record would look at every list again
    try:
        records, wrong = check_records(root)
        asked, missing = check_calls(root, tables)
    finally:
        linklist.load = read
    return records, asked, wrong + missing


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--root", type=Path, default=HERE.parents[2])
    try:
        records, asked, problems = check(parser.parse_args().root)
    except (Missing, OSError) as why:
        print("copy links NOT CHECKED: %s" % why, file=sys.stderr)
        return 2
    for line in problems:
        print(line)
    print("copy links: %d records and the calls of %d homes asked, %s"
          % (records, asked, "%d problems" % len(problems) if problems else "all agree"))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
