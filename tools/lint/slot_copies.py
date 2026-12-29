#!/usr/bin/env python3
"""A routine of a monster has one source, not one for each slot.

usage: slot_copies.py [--root DIR] [--list]      exit 1 on a new second source or a stale row of the list

A floor holds up to seven monsters, one in each slot, and DUNGEON.BIN has the program of each of the 45 ordinary
monsters seven times, linked once for the address of each slot (slots g to a, 0x6000 bytes apart).  The seven copies of
one program are the same code: a word is equal, or it is an address moved by the distance of the slots.  So a routine
that ends at one offset of the program is one routine, and its copies in the other slots are entries of the link lists
(config/link/dungeon) and not sources of their own.  The end is compared and not the start, because the row of the
first routine of some programs begins at the head of the program, before the routine.

This check reads where the rows of ledger/rows.jsonl stand on the disc and which source each has
(ledger/layout.jsonl and the members of config/overlays/modules.json).  Two rows of one monster that end at the same offset with
two different sources are refused, unless tools/lint/slot_copies_known.tsv lists that place.  The list names the places
that still have more than one source; it may only shrink: a listed source that no longer stands there is refused too.
Only routines are compared, not data objects.  A row without a source is not seen.

The programs behind the ordinary monsters (large monsters, monsters of other floors) have no table of their own here.  Their
banks are link lists that carry a `layout`: the lists with one layout are one program at several addresses.  Two rows that end
at the same offset of two such lists are one routine in the same way; the first column of the list then names the layout.
"""
import argparse
import collections
import json
from pathlib import Path
import re
import sys

FIRST = 0x995000        # the first ordinary monster (species 1), slot g
MODULE = 0x6000
SLOTS = 'gfedcba'
MONSTERS = 45
KNOWN = 'tools/lint/slot_copies_known.tsv'
SPECIES = 'include/shared/monster_ids.h'


def rows_of(path):
    path = Path(path)
    return [json.loads(line) for line in path.read_text().splitlines() if line.strip()] if path.is_file() else []


def species(root):
    """{number: name}; empty when the tree has no such header."""
    path = Path(root) / SPECIES
    text = path.read_text(errors='replace') if path.is_file() else ''
    return {int(value, 0): name.lower() for name, value in
            re.findall(r'\bMONSTER_(\w+)\s*=\s*(0[xX][0-9a-fA-F]+|\d+)', text)}


def place(foff):
    """(monster, slot, offset in the program) of a position in DUNGEON.BIN, or None outside the ordinary monsters."""
    if not FIRST <= foff < FIRST + MONSTERS * len(SLOTS) * MODULE:
        return None
    index, offset = divmod(foff - FIRST, MODULE)
    return index // len(SLOTS) + 1, SLOTS[index % len(SLOTS)], offset


def banks(root):
    """[(start, end, layout, name)] of the banks of DUNGEON.BIN behind the ordinary monsters whose link list has a layout, sorted."""
    out = []
    for path in sorted((Path(root) / 'config/link/dungeon').glob('*.json')):
        doc = json.loads(path.read_text())
        start, size = int(str(doc['foff']), 0), int(str(doc['size']), 0)
        if doc.get('layout') and place(start) is None:
            out.append((start, start + size, doc['layout'], doc['image'].split('/')[1]))
    return sorted(out)


def sources(root):
    """{(monster or layout, end offset): {source: slots or banks}} of every routine that has a source."""
    root = Path(root)
    lists = banks(root)
    path = {row['id']: row['path'] for row in rows_of(root / 'ledger/layout.jsonl')}
    modules = root / 'config/overlays/modules.json'
    for module in json.loads(modules.read_text())['modules'] if modules.is_file() else ():
        path.update({member['id']: module['source'] for member in module['members']})
    out = collections.defaultdict(lambda: collections.defaultdict(list))
    for row in rows_of(root / 'ledger/rows.jsonl'):
        if row['container'] != 'dungeon' or not row['func'].startswith('func_'):
            continue
        at = place(row['foff'])
        found = [at] if at else [(layout, name, row['foff'] - start) for start, end, layout, name in lists
                                 if start <= row['foff'] and row['foff'] + row['size'] <= end]
        if not found:
            continue
        source = path.get(row['id'])
        if source is None:                               # a source that still has the name of its row has no line in the layout
            source = 'src/%s.c' % row['id']
            if not (root / source).is_file():
                continue
        for group, slot, offset in found:
            out[group, offset + row['size']][source].append(slot)
    return out


def known(root, problems):
    """{(monster, end offset): set of sources} of the list; a line that cannot be read becomes a problem."""
    path = Path(root) / KNOWN
    out = {}
    for at, line in enumerate(path.read_text().splitlines() if path.is_file() else (), 1):
        if line and line[0] != '#' and not line.startswith('monster\t'):
            try:
                number, _, offset, names = line.split('\t')
                out[int(number) if number.isdigit() else number, int(offset, 16)] = set(names.split(' '))
            except ValueError:
                problems.append('%s line %d: a row has four columns, parted by one tab each: monster, name, offset '
                                '(hexadecimal), sources (parted by spaces)' % (KNOWN, at))
    return out


def order(at):
    return isinstance(at[0], str), at


def check(root):
    """(problems, places with more than one source)"""
    name = species(root)
    found = {at: files for at, files in sources(root).items() if len(files) > 1}
    problems = []
    listed = known(root, problems)
    for at in sorted(set(found) | set(listed), key=order):
        label = '%s, routine that ends at +0x%X' % (name.get(at[0], at[0] if isinstance(at[0], str) else 'monster %d' % at[0]), at[1])
        files, allowed = found.get(at, {}), listed.get(at, set())
        new = sorted(set(files) - allowed)
        if new:
            problems.append('%s: one routine, %d sources: %s; keep one and place the other slots from it (tools/tu/copy_place.py)'
                            % (label, len(files), ', '.join('%s (slot %s)' % (f, ' '.join(files[f])) for f in sorted(files))))
        gone = sorted(allowed - set(files))
        if gone:
            problems.append('%s: %s lists %s, which is no second source now; take it out of the list' % (label, KNOWN, ', '.join(gone)))
    return problems, found


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--root', type=Path, default=Path(__file__).resolve().parents[2])
    parser.add_argument('--list', action='store_true', help='print the places with more than one source as rows of the list')
    args = parser.parse_args(argv)
    problems, found = check(args.root)
    if args.list:
        name = species(args.root)
        for (monster, offset), files in sorted(found.items(), key=lambda item: order(item[0])):
            print('%s\t%s\t0x%X\t%s' % (monster, name.get(monster, '-'), offset, ' '.join(sorted(files))))
        return 0
    for line in problems:
        print(line)
    print('slot copies: %d places with more than one source, %d problems' % (len(found), len(problems)))
    return 1 if problems else 0


if __name__ == '__main__':
    sys.exit(main())
