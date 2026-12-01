#!/usr/bin/env python3
"""Apply reviewed declaration homes while preserving the original contracts."""

import argparse
from collections import Counter, defaultdict
import csv
from pathlib import Path
import re

from declaration_homes import Sweep, cscan, header_depth, is_protected, model, normalize, signature, write_tsv
from decl_agreement import FIXED_ALIASES, name_address


def declaration_anchors(corpus, path, symbol, kind, *, allow_include_prelude=False):
    scan = corpus.scan(path)
    matches = [
        (item, decl) for item in scan.items for decl in item.decls
        if item.kind == 'decl' and decl.name == symbol and 'typedef' not in item.storage
        and (kind == 'prototype') == decl.is_function
        and (kind == 'prototype' or 'extern' in item.storage)
    ]
    if not matches:
        return []
    if len(matches) > 1 and not path.endswith('.h'):
        raise ValueError(f'{path}: {symbol} has several source declaration anchors')
    depth = header_depth(scan, allow_include_prelude=allow_include_prelude and path.endswith('.h'))
    anchors = []
    for item, decl in matches:
        start = scan.text.rfind('\n', 0, item.start) + 1
        end = scan.text.find('\n', item.end)
        end = len(scan.text) if end < 0 else end + 1
        if (len(item.decls) != 1 or item.cond_depth != depth or
                'static' in item.storage or scan.text[start:item.start].strip() or
                scan.text[item.end:end].strip() or is_protected(item.text) or
                (kind != 'prototype' and '\n' in item.text)):
            raise ValueError(f'{path}: {symbol} has an unsupported declaration anchor')
        anchors.append((start, end, item, decl))
    return anchors


def declaration(corpus, path, symbol, kind, *, allow_include_prelude=False):
    anchors = declaration_anchors(corpus, path, symbol, kind,
                                  allow_include_prelude=allow_include_prelude)
    if len(anchors) > 1:
        raise ValueError(f'{path}: {symbol} has several declaration anchors')
    return anchors[0] if anchors else None


def prototype_key(anchor):
    _, _, item, decl = anchor
    return signature(item.spec, decl, FIXED_ALIASES)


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



def feature_header_prefix(home, dependencies=()):
    guard = re.sub(r'[^A-Z0-9]', '_', home.removeprefix('include/').upper())
    header = f'#ifndef {guard}\n#define {guard}\n\n#include "common.h"\n'
    for dependency in dependencies:
        header += f'#include "{dependency.removeprefix("include/")}"\n'
    return header + '\n'


def feature_prototypes(corpus, assignments, home, definitions, dependencies, forward_structs=()):
    """Extract a related prototype family without exporting its old header's other declarations."""
    changes = Changes(corpus, 'prototype-feature')
    exists = (corpus.root / home).is_file()
    if not exists:
        changes.insert(home, 0, feature_header_prefix(home, dependencies), '', home)
        if forward_structs:
            changes.insert(home, 0, ''.join(f'struct {tag};\n' for tag in forward_structs) + '\n', '', home)
    connected = set()
    for row in assignments:
        symbol, path = row['symbol'], row['file']
        old = declaration_anchors(corpus, path, symbol, 'prototype')
        owner = declaration(corpus, home, symbol, 'prototype') if exists else None
        if not old and owner:
            continue
        if not old or owner:
            raise ValueError(f'{symbol}: expected one prototype in {path}')
        contract = prototype_key(old[0])
        if contract is None or any(prototype_key(anchor) != contract for anchor in old):
            raise ValueError(f'{symbol}: move requires equivalent complete contracts in {path}')
        if exists and header_depth(corpus.scan(home)) != 1:
            raise ValueError(f'{home}: missing feature header guard')
        where = corpus.scan(home).directives[-1].start if exists else 0
        changes.insert(home, where, old[0][2].text + '\n', symbol, home)
        for start, end, _, _ in old:
            changes.replace(path, start, end, '', symbol, home)
        connected.add(path)
    for path in sorted(connected):
        scan = corpus.scan(path)
        spans = sorted(changes.edits[path])
        prototypes = sum(item.kind == 'decl' and any(decl.is_function for decl in item.decls)
                         for item in scan.items)
        if path.endswith('.h') and len(spans) == prototypes:
            for (_, end), (start, _) in zip(spans, spans[1:]):
                if end < start and not scan.text[end:start].strip():
                    changes.replace(path, end, start, '', '', home)
    for path in sorted(connected | set(definitions)):
        if not exists or home not in corpus.includes(path):
            changes.connect(path, home, '')
    if not exists:
        changes.insert(home, 0, '\n#endif\n', '', home)
    return changes


def prototype_moves(corpus, assignments):
    changes = Changes(corpus, 'prototype-review')
    origins = defaultdict(Counter)
    owners = {}
    for row in assignments:
        symbol, path, home = (row[k] for k in ('symbol', 'file', 'home'))
        if owners.setdefault(symbol, home) != home:
            raise ValueError(f'{symbol}: expected one owner header')
        owner = declaration(corpus, home, symbol, 'prototype')
        if owner is None:
            raise ValueError(f'{home}: missing owner prototype for {symbol}')
        contract = prototype_key(owner)
        for old in declaration_anchors(corpus, path, symbol, 'prototype', allow_include_prelude=True):
            if contract is None or prototype_key(old) != contract:
                raise ValueError(f'{path}: prototype contract differs for {symbol}')
            changes.replace(path, *old[:2], '', symbol, home)
            origins[symbol][path] += 1

    pattern = re.compile(r'\b(?:' + '|'.join(map(re.escape, sorted(owners))) + r')\b')
    for path in corpus.h_files + corpus.c_files:
        if not pattern.search(corpus.text(path)):
            continue
        scan = corpus.scan(path)
        refs = Counter(pattern.findall(scan.masked))
        directive_refs = {name for directive in scan.directives for name in pattern.findall(directive.arg)}
        closure = set(corpus.closure(path))
        for name in sorted(refs.keys() | directive_refs):
            home = owners[name]
            if home in closure or not closure & origins[name].keys():
                continue
            # The former declarations alone do not make this path a caller.
            if name not in directive_refs and refs[name] == origins[name][path]:
                continue
            if path in corpus.closure(home):
                raise ValueError(f'{path}: adding {home} would create an include cycle')
            changes.connect(path, home, name)
    return changes


def resident_import_prototypes(sweep, assignments):
    """Consolidate exact resident imports in SDK headers their callers already include."""
    corpus = sweep.corpus
    changes = Changes(corpus, 'prototype-import')
    symbols = (corpus.root / 'config/slus_006.14.symbols.txt').read_text()
    resident = set(re.findall(r'^([A-Za-z_]\w*)\s*=.*//\s*type:func\b', symbols, re.MULTILINE))
    floors = sweep.blocking_prototype_sites()
    families = defaultdict(list)
    for row in assignments:
        families[row['symbol']].append(row)
    for name, rows in sorted(families.items()):
        home = rows[0]['home']
        expected = {row['file']: normalize(row['declaration']) for row in rows}
        connections = {row['file'] for row in rows if row.get('connect') == 'yes'}
        if (name not in resident or sweep.definitions.get(name)
                or not Path(home).is_relative_to('include/sdk')
                or home not in corpus.h_files or sweep.depth(home) != 1
                or any(row['home'] != home for row in rows)
                or len(expected) != len(rows) or any(path.endswith('.h') for path in expected)):
            raise ValueError(f'{name}: expected a reviewed resident import and one guarded SDK header')
        sites = sweep.declarations[name]
        if not sites or sweep.prototype_problem(name, sites, []):
            raise ValueError(f'{name}: expected equivalent complete import declarations')
        owners = [site for site in sites if site.path == home]
        copies = [site for site in sites if site.path != home]
        actual = {site.path: normalize(site.text) for site in copies}
        reviewed = {normalize(row['declaration'].removeprefix('extern ')) for row in rows}
        if (len(owners) > 1 or len(actual) != len(copies) or actual.items() - expected.items()
                or (not owners and actual != expected)
                or any(normalize(site.text.removeprefix('extern ')) not in reviewed for site in owners)):
            raise ValueError(f'{name}: import anchors changed since review')
        for site in copies:
            if not sweep.editable(site) or (name, site.path) in floors:
                raise ValueError(f'{site.path}: protected import anchor for {name}')
            if not sweep.reaches(site.path, home, site.start):
                prefix = sweep.prototype_include_prefix(site.path)
                if (site.path not in connections or prefix is None or prefix > site.start
                        or not sweep.can_connect(name, site.path, home)):
                    raise ValueError(f'{site.path}: reviewed SDK declaration is unavailable for {name}')
                changes.insert(site.path, prefix, sweep.include_line(home) + '\n', name, home)
            start, end, _, _ = declaration(corpus, site.path, name, 'prototype')
            changes.replace(site.path, start, end, '', name, home)
        if not owners:
            prototype = copies[0].text.removeprefix('extern ')
            changes.insert(home, corpus.scan(home).directives[-1].start, prototype + '\n\n', name, home)
    return changes


def split_externs(corpus, assignments):
    """Separate reviewed object declarators without changing any of their types."""
    changes = Changes(corpus, 'data-split')
    for row in assignments:
        name, path, expected = (row[key] for key in ('symbol', 'file', 'declaration'))
        items = cscan.scan(expected).items
        if len(items) != 1:
            raise ValueError(f'{path}: expected one compound extern for {name}')
        original = items[0]
        if (original.kind != 'decl' or original.storage != ['extern'] or len(original.decls) < 2
                or 'volatile' in original.spec
                or original.has_body_braces or any(not cscan.IDENT.fullmatch(token) for token in original.spec)
                or any(decl.is_function or decl.complex or not decl.name or
                       not re.fullmatch(r'(?:\[\s*(?:[0-9]+)?\s*\]\s*)*', decl.suffix)
                       for decl in original.decls)):
            raise ValueError(f'{path}: cannot safely split the extern for {name}')
        prefix = ' '.join(['extern', *original.spec]) + ' '
        declared = {}
        for decl in original.decls:
            text = re.sub(r'\s+\[\s*(\d*)\s*\]', r'[\1]', decl.text)
            declared[decl.name] = f'{prefix}{text};'
        reconstructed = prefix + ', '.join(decl.text for decl in original.decls) + ';'
        if len(declared) != len(original.decls) or name not in declared or normalize(expected) != normalize(reconstructed):
            raise ValueError(f'{path}: reviewed extern contains additional syntax for {name}')

        scan = corpus.scan(path)
        matches = [item for item in scan.items if item.kind == 'decl' and 'extern' in item.storage
                   and any(decl.name == name for decl in item.decls)]
        if len(matches) != 1:
            raise ValueError(f'{path}: expected one extern anchor for {name}')
        site = matches[0]
        if normalize(site.text) == normalize(declared[name]):
            continue
        start = scan.text.rfind('\n', 0, site.start) + 1
        end = scan.text.find('\n', site.end)
        end = len(scan.text) if end < 0 else end
        if (normalize(site.text) != normalize(expected) or site.cond_depth != header_depth(scan)
                or scan.text[start:site.start].strip() or scan.text[site.end:end].strip()
                or cscan.mask(site.text) != site.text):
            raise ValueError(f'{path}: compound extern anchor changed for {name}')
        indent = scan.text[start:site.start]
        replacement = ('\n' + indent).join(declared.values())
        changes.replace(path, site.start, site.end, replacement, name, path)
    return changes


def feature_externs(sweep, assignments):
    """Extract reviewed externs, preserving any witnessed complete array extent."""
    corpus = sweep.corpus
    changes = Changes(corpus, 'data-feature')
    families = defaultdict(list)
    headers = set()
    dependencies = {}
    for row in assignments:
        families[row['symbol']].append(row)
    pinned = sweep.pinned_data_imports()
    primitive = cscan.BASE_TYPES | cscan.QUALIFIERS | sweep.common_types()
    for name, rows in sorted(families.items()):
        home = rows[0]['home']
        path = Path(home)
        if (not path.is_relative_to('include') or '..' in path.parts or path.suffix != '.h'
                or any(row['home'] != home for row in rows)):
            raise ValueError(f'{name}: expected one feature header')
        if name in pinned or not sweep.declarations[name]:
            raise ValueError(f'{name}: pinned or unavailable extern family')
        sites = sweep.declarations[name]
        definitions = sweep.definitions[name]
        extent = sweep.existing_array_extent(name, sites, definitions)
        if (reason := sweep.record_or_data_problem(sites, definitions)) and extent is None:
            raise ValueError(f'{name}: {reason}')
        address = name_address(name)
        if address is not None and sweep.one_region(name, address, sites + definitions) is None:
            raise ValueError(f'{name}: address lacks a single confirmed placement')
        seed = next(site for site in sites if extent is None or site.key == extent)
        spec, suffix, prefix = seed.key
        if (set(spec) - primitive or 'volatile' in spec or any(token != '*' for token in prefix)
                or not re.fullmatch(r'(?:\[\s*(?:[0-9]+)?\s*\]\s*)*', suffix)):
            raise ValueError(f'{name}: extern needs a type or bound dependency')

        retained = [site for site in sites if site.path == home]
        former = [site for site in sites if site.path != home]
        expected = Counter((row['file'], normalize(row['declaration'])) for row in rows)
        actual = Counter((site.path, normalize(site.text)) for site in former)
        if (len(retained) > 1 or actual - expected or (not retained and actual != expected)
                or any(normalize(site.text) not in {text for _, text in expected} for site in retained)):
            raise ValueError(f'{name}: extern anchors changed since the review')
        exists = home in corpus.h_files
        if exists and (sweep.depth(home) != 1 or not retained or retained[0].key != seed.key):
            raise ValueError(f'{home}: expected the previously published extern for {name}')
        if not exists:
            if home not in headers:
                changes.insert(home, 0, feature_header_prefix(home), '', home)
                headers.add(home)
            changes.insert(home, 0, seed.text + '\n', name, home)
        for site in former:
            if not sweep.editable(site) or not sweep.reaches(site.path, 'include/common.h', site.start):
                raise ValueError(f'{site.path}: expected an unconditional extern after the common types for {name}')
            scan = corpus.scan(site.path)
            start = scan.text.rfind('\n', 0, site.start) + 1
            end = scan.text.find('\n', site.end)
            end = len(scan.text) if end < 0 else end + 1
            changes.replace(site.path, start, end, '', name, home)
            if not exists or not sweep.reaches(site.path, home, site.start):
                if not site.header:
                    start = sweep.prototype_include_prefix(site.path)
                    if start is None or start > site.start:
                        raise ValueError(f'{site.path}: no safe source prefix for {name}')
                key = site.path, home
                dependencies[key] = min(start, dependencies.get(key, start))
    for (path, home), start in sorted(dependencies.items()):
        changes.insert(path, start, sweep.include_line(home) + '\n', '', home)
    for home in sorted(headers):
        changes.insert(home, 0, '\n#endif\n', '', home)
    return changes


def record_splits(sweep, assignments, new_homes=()):
    """Publish reviewed layouts and split a reused tag along existing type boundaries."""
    corpus = sweep.corpus
    changes = Changes(corpus, 'records')
    new_homes = set(new_homes) - set(corpus.h_files)
    for home in new_homes:
        path = Path(home)
        if not path.is_relative_to('include') or '..' in path.parts or path.suffix != '.h':
            raise ValueError(f'{home}: expected a feature header path')
    reviewed = {(row['symbol'], row['file']): row for row in assignments}
    if len(reviewed) != len(assignments):
        raise ValueError('a record spelling and file must have one reviewed destination')
    names = {name for name, _ in reviewed}
    pattern = re.compile(r'\b(?:' + '|'.join(map(re.escape, sorted(names))) + r')\b')
    destinations = {}
    for row in assignments:
        if not row['definition']:
            continue
        name_pattern = r'\b' + re.escape(row['symbol']) + r'\b'
        body = normalize(re.sub(name_pattern, row['name'], row['definition']))
        destination = row['home'], body
        if destinations.setdefault(row['name'], destination) != destination:
            raise ValueError(f'{row["name"]}: competing reviewed definitions')
    references = defaultdict(list)
    for path in sweep.source_paths:
        scan = corpus.scan(path)
        for item in scan.items:
            if item.has_body_braces and 'typedef' in item.storage:
                for decl in item.decls:
                    if decl.name in destinations and (decl.name, path) not in reviewed:
                        if destinations[decl.name] != (path, normalize(item.text)):
                            raise ValueError(f'{path}: destination type {decl.name} is already defined')
        if any(pattern.search(cscan.mask(d.arg)) for d in scan.directives
               if d.kind not in ('include', 'include_next', 'import')):
            raise ValueError(f'{path}: record spelling is used by a preprocessor directive')
        for hit in pattern.finditer(scan.masked):
            key = hit[0], path
            if key not in reviewed:
                # An unchanged spelling may already have been published by an earlier replay.
                if any(row['symbol'] == hit[0] == row['name'] and row['home'] == path
                       for row in assignments):
                    continue
                raise ValueError(f'{path}: unreviewed reference to {hit[0]}')
            references[key].append((hit.start(), hit.end()))

    for (name, path), row in reviewed.items():
        home, replacement, expected = (row[k] for k in ('home', 'name', 'definition'))
        scan = corpus.scan(path)
        positions = references[name, path]
        if expected:
            new_home = home in new_homes
            if not new_home and (home not in corpus.h_files or sweep.depth(home) != 1):
                raise ValueError(f'{home}: record needs an existing guarded feature header')
            name_pattern = r'\b' + re.escape(name) + r'\b'
            renamed = re.sub(name_pattern, replacement, expected)
            home_scan = None if new_home else corpus.scan(home)
            published = home_scan and any(normalize(item.text) == normalize(renamed) for item in home_scan.items)
            found = [item for item in scan.items if item.has_body_braces and 'typedef' in item.storage
                     and len(item.decls) == 1 and item.decls[0].name == name]
            if not found and published and (replacement == name or not positions):
                continue
            if len(found) != 1 or normalize(found[0].text) != normalize(expected):
                raise ValueError(f'{path}: record definition changed for {name}')
            item = found[0]
            start = scan.text.rfind('\n', 0, item.start) + 1
            end = scan.text.find('\n', item.end)
            end = len(scan.text) if end < 0 else end + 1
            if (item.cond_depth != sweep.depth(path) or scan.text[start:item.start].strip()
                    or scan.text[item.end:end].strip() or
                    (home != path and not new_home and not sweep.reaches(path, home, item.start))):
                raise ValueError(f'{path}: record requires a standalone anchor with its home visible')
            if home == path and replacement != name:
                replacement_body = re.sub(name_pattern, replacement, item.text)
                changes.replace(path, item.start, item.end, replacement_body, name, home)
            elif new_home:
                body = item.text[item.text.index('{') + 1:item.text.rindex('}')]
                primitive = cscan.BASE_TYPES | cscan.QUALIFIERS | sweep.common_types()
                members = cscan.scan(body).items
                if (not path.endswith('.c') or not members or any(member.has_body_braces or
                        set(member.spec) - primitive or any(re.search(r'\b[A-Za-z_]\w*', decl.suffix)
                                                            for decl in member.decls) for member in members)):
                    raise ValueError(f'{name}: record requires types beyond the common feature header')
                changes.insert(home, 0, feature_header_prefix(home), '', home)
                changes.connect(path, home, name)
            if home != path and not published:
                renamed = re.sub(name_pattern, replacement, item.text)
                at = 0 if new_home else home_scan.directives[-1].start
                changes.insert(home, at, renamed + '\n\n', name, home)
            if home != path:
                changes.replace(path, start, end, '', name, home)
            positions = [(low, high) for low, high in positions if not start <= low < end]
        elif row.get('use') == 'typedef':
            if any(not sweep.reaches(path, home, low)
                   or not re.match(r'\s*(?:\*+\s*)?[A-Za-z_]\w*', scan.masked[high:])
                   for low, high in positions):
                raise ValueError(f'{path}: expected visible typedef uses of {name}')
        elif any(not re.search(r'\bstruct\s*$', scan.masked[:low]) for low, _ in positions):
            raise ValueError(f'{path}: expected only tag references for {name}')
        if replacement != name:
            for low, high in positions:
                changes.replace(path, low, high, replacement, name, home)
    for home in sorted(new_homes & changes.insertions.keys()):
        changes.insert(home, 0, '#endif\n', '', home)
    return changes


def local_extern_copies(sweep, assignments):
    """Remove reviewed local copies of an already visible owning declaration."""
    corpus = sweep.corpus
    changes = Changes(corpus, 'data-copy')
    pinned = sweep.pinned_data_imports()
    for row in assignments:
        name, path, home, expected = (row[key] for key in ('symbol', 'file', 'home', 'declaration'))
        if path not in corpus.c_files or home not in corpus.h_files or sweep.depth(home) != 1 or name in pinned:
            raise ValueError(f'{name}: expected an unpinned local extern and a guarded owning header')
        owner = declaration(corpus, home, name, 'data')
        old = declaration(corpus, path, name, 'data')
        if not owner or any(normalize(site[2].text) != normalize(expected) for site in (owner, old) if site):
            raise ValueError(f'{name}: local or owning declaration changed since review')

        scan = corpus.scan(path)
        spelling = re.compile(r'\b' + re.escape(name) + r'\b')
        positions = [match.start() for match in spelling.finditer(scan.masked)]
        if any(spelling.search(directive.arg) for directive in scan.directives):
            raise ValueError(f'{path}: expected direct references to {name}')
        if not positions or any(not sweep.reaches(path, home, at) for at in positions):
            raise ValueError(f'{path}: owning declaration is unavailable at a reference to {name}')
        if old:
            types = set(old[2].spec) - cscan.BASE_TYPES - cscan.QUALIFIERS - sweep.common_types()
            declarations = [site for site in sweep.declarations[name] if site.path in (path, home)]
            if (len(declarations) != 2 or not all(
                    sweep.shared_typedef_visible(spec, declarations, home, owner[0]) for spec in types)):
                raise ValueError(f'{path}: cannot confirm a common declaration type for {name}')
            changes.replace(path, *old[:2], '', name, home)
    return changes


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('kind', choices=('prototype-review', 'prototype-feature', 'prototype-import',
                                         'data-split', 'data-feature', 'data-copy', 'record-split'))
    parser.add_argument('--root', type=Path, default=Path('.'))
    parser.add_argument('--relocate', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--feature-header')
    parser.add_argument('--definition', action='append', default=[])
    parser.add_argument('--dependency', action='append', default=[])
    parser.add_argument('--forward-struct', action='append', default=[])
    parser.add_argument('--new-record-home', action='append', default=[])
    parser.add_argument('--complete-existing-arrays', action='store_true')
    parser.add_argument('--apply', action='store_true')
    args = parser.parse_args()
    if args.complete_existing_arrays and args.kind != 'data-feature':
        parser.error('--complete-existing-arrays requires data-feature')
    if args.forward_struct and (args.kind != 'prototype-feature' or
                                any(not cscan.IDENT.fullmatch(tag) for tag in args.forward_struct)):
        parser.error('--forward-struct requires prototype-feature and a struct tag')
    with args.relocate.open(newline='') as source:
        assignments = list(csv.DictReader(source, delimiter='\t'))
    if args.kind == 'record-split':
        changes = record_splits(Sweep(args.root, 'records', {}), assignments, args.new_record_home)
    elif args.kind == 'data-split':
        changes = split_externs(model.Corpus(args.root), assignments)
    elif args.kind == 'data-feature':
        changes = feature_externs(Sweep(args.root, 'data', {}, complete_arrays=args.complete_existing_arrays), assignments)
    elif args.kind == 'data-copy':
        changes = local_extern_copies(Sweep(args.root, 'data', {}), assignments)
    elif args.kind == 'prototype-feature':
        if not args.feature_header:
            parser.error('prototype-feature requires --feature-header')
        changes = feature_prototypes(model.Corpus(args.root), assignments,
                                     args.feature_header, args.definition, args.dependency, args.forward_struct)
    elif args.kind == 'prototype-import':
        changes = resident_import_prototypes(Sweep(args.root, 'prototype-redundant', {}), assignments)
    else:
        changes = prototype_moves(model.Corpus(args.root), assignments)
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
