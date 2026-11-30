#!/usr/bin/env python3
"""Apply reviewed declaration homes while preserving the original contracts."""

import argparse
from collections import defaultdict
import csv
from pathlib import Path
import re

from declaration_homes import cscan, header_depth, is_protected, model, signature, write_tsv
from decl_agreement import FIXED_ALIASES


def declaration(corpus, path, symbol, kind):
    scan = corpus.scan(path)
    matches = [
        (item, decl) for item in scan.items for decl in item.decls
        if item.kind == 'decl' and decl.name == symbol and 'typedef' not in item.storage
        and (kind == 'prototype') == decl.is_function
        and (kind == 'prototype' or 'extern' in item.storage)
    ]
    if not matches:
        return None
    if len(matches) != 1:
        raise ValueError(f'{path}: {symbol} has several declaration anchors')
    item, decl = matches[0]
    start = scan.text.rfind('\n', 0, item.start) + 1
    end = scan.text.find('\n', item.end)
    end = len(scan.text) if end < 0 else end + 1
    if (len(item.decls) != 1 or item.cond_depth != header_depth(scan) or
            'static' in item.storage or scan.text[start:item.start].strip() or
            scan.text[item.end:end].strip() or is_protected(item.text) or
            (kind != 'prototype' and '\n' in item.text)):
        raise ValueError(f'{path}: {symbol} has an unsupported declaration anchor')
    return start, end, item, decl


class Changes:
    def __init__(self, corpus, kind):
        self.corpus = corpus
        self.kind = kind
        self.edits = defaultdict(dict)
        self.insertions = defaultdict(dict)
        self.rows = []

    def replace(self, path, start, end, after, symbol, home):
        before = self.corpus.text(path)[start:end]
        previous = self.edits[path].setdefault((start, end), after)
        if previous != after:
            raise ValueError(f'{path}: conflicting edits for {symbol}')
        self.rows.append((self.kind, symbol, path, home, before.rstrip('\n'), after.rstrip('\n')))

    def insert(self, path, at, line, symbol, home):
        self.insertions[path].setdefault(at, {}).setdefault(line, None)
        self.rows.append((self.kind, symbol, path, home, '', line.rstrip('\n')))

    def connect(self, path, home, symbol):
        scan = self.corpus.scan(path)
        depth = header_depth(scan)
        # Use the initial dependency section even in a source with projected members.
        prefix_end = scan.items[0].start if scan.items else len(scan.text)
        directives = [d for d in scan.directives if d.kind == 'include' and d.depth == depth]
        at = next((d.start for d in directives if d.start < prefix_end), None)
        if at is None:
            if path.endswith('.h') and depth != 1:
                raise ValueError(f'{path}: no conventional dependency section for {symbol}')
            at = scan.directives[1].end if depth else 0
        self.insert(path, at, f'#include "{home.removeprefix("include/")}"\n', symbol, home)

    def render(self):
        for path in sorted(self.edits.keys() | self.insertions.keys()):
            original = self.corpus.text(path) if (self.corpus.root / path).is_file() else ''
            text = original
            edits = dict(self.edits[path])
            for at, lines in self.insertions[path].items():
                edits[at, at] = ''.join(lines)
            for (start, end), replacement in sorted(edits.items(), reverse=True):
                text = text[:start] + replacement + text[end:]
            if text != original:
                yield path, text



def feature_prototypes(corpus, assignments, home, definition, dependencies):
    """Extract a related prototype family without exporting its old header's other declarations."""
    changes = Changes(corpus, 'prototype-feature')
    exists = (corpus.root / home).is_file()
    guard = re.sub(r'[^A-Z0-9]', '_', home.removeprefix('include/').upper())
    header = f'#ifndef {guard}\n#define {guard}\n\n#include "common.h"\n'
    for dependency in dependencies:
        header += f'#include "{dependency.removeprefix("include/")}"\n'
    if not exists:
        changes.insert(home, 0, header + '\n', '', home)
    connected = set()
    for row in assignments:
        symbol, path = row['symbol'], row['file']
        old = declaration(corpus, path, symbol, 'prototype')
        owner = declaration(corpus, home, symbol, 'prototype') if exists else None
        if not old and owner:
            continue
        if not old or owner:
            raise ValueError(f'{symbol}: expected one prototype in {path}')
        start, end, item, decl = old
        if signature(item.spec, decl, FIXED_ALIASES) is None:
            raise ValueError(f'{symbol}: move requires a complete contract')
        if exists and header_depth(corpus.scan(home)) != 1:
            raise ValueError(f'{home}: missing feature header guard')
        where = corpus.scan(home).directives[-1].start if exists else 0
        changes.insert(home, where, item.text + '\n', symbol, home)
        changes.replace(path, start, end, '', symbol, home)
        connected.add(path)
    for path in sorted(connected | {definition}):
        if not exists or home not in corpus.includes(path):
            changes.connect(path, home, '')
    if not exists:
        changes.insert(home, 0, '\n#endif\n', '', home)
    return changes


def prototype_moves(corpus, assignments):
    changes = Changes(corpus, 'prototype-review')
    origins = defaultdict(set)
    owners = {}
    for row in assignments:
        symbol, path, home = (row[k] for k in ('symbol', 'file', 'home'))
        if owners.setdefault(symbol, home) != home:
            raise ValueError(f'{symbol}: expected one owner header')
        owner = declaration(corpus, home, symbol, 'prototype')
        if owner is None:
            raise ValueError(f'{home}: missing owner prototype for {symbol}')
        old = declaration(corpus, path, symbol, 'prototype')
        if old is None:
            continue
        start, end, item, decl = old
        old_key = signature(item.spec, decl, FIXED_ALIASES)
        if old_key is None or old_key != signature(owner[2].spec, owner[3], FIXED_ALIASES):
            raise ValueError(f'{path}: prototype contract differs for {symbol}')
        changes.replace(path, start, end, '', symbol, home)
        origins[symbol].add(path)

    pattern = re.compile(r'\b(?:' + '|'.join(map(re.escape, sorted(owners))) + r')\b')
    for path in corpus.h_files + corpus.c_files:
        if not pattern.search(corpus.text(path)):
            continue
        scan = corpus.scan(path)
        refs = set(pattern.findall(scan.masked))
        refs.update(name for directive in scan.directives for name in pattern.findall(directive.arg))
        closure = set(corpus.closure(path))
        for name in sorted(refs):
            home = owners[name]
            if home in closure or not closure & origins[name]:
                continue
            if path in origins[name] and len(re.findall(r'\b' + re.escape(name) + r'\b', scan.masked)) == 1:
                continue
            if path in corpus.closure(home):
                raise ValueError(f'{path}: adding {home} would create an include cycle')
            changes.connect(path, home, name)
    return changes


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('kind', choices=('prototype-review', 'prototype-feature'))
    parser.add_argument('--root', type=Path, default=Path('.'))
    parser.add_argument('--relocate', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--feature-header')
    parser.add_argument('--definition')
    parser.add_argument('--dependency', action='append', default=[])
    parser.add_argument('--apply', action='store_true')
    args = parser.parse_args()
    with args.relocate.open(newline='') as source:
        assignments = list(csv.DictReader(source, delimiter='\t'))
    corpus = model.Corpus(args.root)
    if args.kind == 'prototype-feature':
        if not args.feature_header or not args.definition:
            parser.error('prototype-feature requires --feature-header and --definition')
        changes = feature_prototypes(corpus, assignments, args.feature_header, args.definition, args.dependency)
    else:
        changes = prototype_moves(corpus, assignments)
    changed = dict(changes.render())
    args.out.mkdir(parents=True, exist_ok=True)
    write_tsv(args.out / 'moves.tsv', ('class', 'symbol', 'file', 'home', 'from', 'to'), changes.rows)
    (args.out / 'paths.txt').write_text(''.join(path + '\n' for path in changed))
    if args.apply:
        for path, text in changed.items():
            (args.root / path).write_bytes(text.encode('utf-8', 'surrogateescape'))
    print(f'{args.kind}: {len(changes.rows)} edits in {len(changed)} paths')


if __name__ == '__main__':
    main()
