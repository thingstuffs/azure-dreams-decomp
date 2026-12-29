#!/usr/bin/env python3
"""Every path under src/ or include/ that the evidence of config/names.tsv cites must be a file of the tree, and every
record, routine or datum that a ledger row names must stand in the file that the row gives.

    python3 tools/lint/names_paths.py [--root DIR]     one line per path or name that is gone, exit 1; exit 0 when all exist

A file that is moved or divided takes its citations along; a text that names a file nobody can open proves nothing.
Only the path is asked for: that the file also shows what the evidence says is for the person who reads it.
A renamed record, routine or datum takes its ledger rows along: ledger/pad_records.tsv (record), ledger/bridge_casts.jsonl
(function), ledger/coverage_regions.jsonl (symbol of imported data), and the readers of the sprite manifest, which must
have a row in config/names.tsv. A row whose file is gone is left to the check of that ledger.
"""
import argparse
import json
from pathlib import Path
import re
import sys

NAMES = 'config/names.tsv'
SPRITES = 'docs/evidence/dungeon_sprite_resource_reads.json'
CITED = re.compile(r'(?<![\w/.-])((?:src|include)/[\w./-]+\.(?:c|h|inc))\b')


def gone(text, exists):
    """[(line, symbol, name, path)] of the evidence cells, once per row and path"""
    out = []
    for number, line in enumerate(text.split('\n'), 1):
        cells = line.split('\t')
        if line.startswith('#') or len(cells) < 4:
            continue
        for path in dict.fromkeys(CITED.findall(cells[3])):
            if not exists(path):
                out.append((number, cells[1], cells[2], path))
    return out


def cited_names(root):
    """(ledger, line, name, file that must hold it) of the ledger rows that name a record, a routine or a datum"""
    for number, line in enumerate(lines(root/'ledger/pad_records.tsv'), 1):
        cells = line.split('\t')
        if number > 1 and len(cells) > 1:
            yield 'ledger/pad_records.tsv', number, cells[0], cells[1]
    for ledger, name, path in (('ledger/bridge_casts.jsonl', 'function', 'file'), ('ledger/coverage_regions.jsonl', 'symbol', 'header')):
        for number, line in enumerate(lines(root/ledger), 1):
            row = json.loads(line) if line.strip() else {}
            if row.get(name) and row.get(path):
                yield ledger, number, row[name], row[path]
    manifest = root/SPRITES
    if manifest.is_file():
        for name in json.loads(manifest.read_text()).get('readers', {}):
            yield SPRITES, 0, name, NAMES


def lines(path):
    return path.read_text(encoding='utf-8', errors='replace').split('\n') if path.is_file() else []


def names_gone(root):
    """the rows of cited_names whose file exists and does not hold the name as a word; of config/names.tsv only the names count"""
    words = {NAMES: {line.split('\t')[2] for line in lines(root/NAMES) if line.count('\t') > 1}}
    for ledger, number, name, path in cited_names(root):
        if path not in words:
            words[path] = set(re.findall(r'\w+', '\n'.join(lines(root/path)))) if (root/path).is_file() else None
        if words[path] is not None and name not in words[path]:
            yield ledger, number, name, path


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--root', type=Path, default=Path(__file__).resolve().parents[2])
    root = parser.parse_args(argv).root
    found = gone((root/NAMES).read_text(encoding='utf-8', errors='replace'), lambda path: (root/path).is_file())
    for number, symbol, name, path in found:
        print(f'{NAMES}:{number}: {symbol} {name}: {path} is gone')
    old = list(names_gone(root))
    for ledger, number, name, path in old:
        print(f'{ledger}:{number}: {name} does not stand in {path}: a renamed thing takes its rows along')
    print(f'names-paths: {len(found)} cited paths are gone, {len(old)} names of ledger rows are gone')
    return 1 if found or old else 0


if __name__ == '__main__':
    sys.exit(main())
