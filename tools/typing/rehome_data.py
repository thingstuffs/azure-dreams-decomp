#!/usr/bin/env python3
"""Move reviewed object externs and retire bucket includes when their exports are unused."""

import argparse
from collections import defaultdict
import csv
from functools import cache
import json
from pathlib import Path
import re

from rehome_declarations import Changes, cscan, declaration, header_depth, model, write_tsv
from declaration_homes import normalize, record_body


class Layout:
    def __init__(self, corpus):
        self.corpus = corpus
        self.members = defaultdict(list)
        ledger = corpus.root / 'ledger/layout_inline.jsonl'
        if ledger.is_file():
            with ledger.open() as source:
                for line in source:
                    if line.strip():
                        row = json.loads(line)
                        start = row['offset']
                        self.members[row['tu_new']].append((start, start + row['inlined_bytes']))

    @cache
    def section(self, path, at):
        ranges = self.members.get(path, ())
        if not ranges:
            return None
        text = self.corpus.text(path)
        offset = len(text[:at].encode('utf-8', 'surrogateescape'))
        return next((pair for pair in ranges if pair[0] <= offset < pair[1]), None)

    def same_section_or_prefix(self, path, at, section):
        if section is None:
            return True
        text = self.corpus.text(path)
        offset = len(text[:at].encode('utf-8', 'surrogateescape'))
        return offset < min(self.members[path])[0] or self.section(path, at) == section

    @cache
    def definite_headers(self, path):
        visited = set()
        pending = [path]
        while pending:
            current = pending.pop()
            if current in visited:
                continue
            visited.add(current)
            scan = self.corpus.scan(current)
            depth = header_depth(scan)
            for directive in scan.directives:
                if directive.kind == 'include' and directive.depth == depth and directive.arg.startswith('"'):
                    target = self.corpus.resolve_include(current, directive.arg.split('"')[1])
                    if target:
                        pending.append(target)
        return visited

    def sees(self, path, at, home):
        scan = self.corpus.scan(path)
        depth = header_depth(scan)
        section = self.section(path, at)
        for directive in scan.directives:
            if directive.start >= at:
                break
            if directive.kind != 'include' or directive.depth != depth or not directive.arg.startswith('"'):
                continue
            if not self.same_section_or_prefix(path, directive.start, section):
                continue
            target = self.corpus.resolve_include(path, directive.arg.split('"')[1])
            if target and home in self.definite_headers(target):
                return True
        return False


def references(corpus, names):
    """Index only reviewed spellings, without retaining unrelated source tokens."""
    hits = defaultdict(lambda: defaultdict(list))
    for path in corpus.h_files + corpus.c_files:
        text = (corpus.root / path).read_text(errors='surrogateescape')
        raw_tokens = set(cscan.IDENT.findall(text))
        if not names & raw_tokens:
            continue
        for match in cscan.IDENT.finditer(cscan.mask(text)):
            if match.group() in names:
                hits[match.group()][path].append(match.start())
    return hits


def new_header(path):
    guard = re.sub(r'[^A-Z0-9]', '_', path.removeprefix('include/').upper())
    return f'#ifndef {guard}\n#define {guard}\n\n#include "common.h"\n\n#endif\n'


def data_moves(corpus, assignments, new_headers=(), drop_edge=()):
    changes = Changes(corpus, 'data-review')
    layout = Layout(corpus)
    refs = references(corpus, {row['symbol'] for row in assignments})
    allowed_new = set(new_headers)
    open_sites = []
    for row in assignments:
        symbol, origin, home, user, expected = (row[k] for k in
                                                 ('symbol', 'file', 'home', 'user', 'declaration'))
        try:
            start = relocate(corpus, layout, changes, refs[symbol], symbol, origin, home, user, expected,
                             allowed_new)
        except ValueError as error:
            open_sites.append((symbol, origin, str(error)))
            continue
        if start is not None:
            lo, hi = start
            changes.replace(origin, lo, hi, '', symbol, home)
    if not open_sites:
        for path, target in drop_edge:
            for directive in corpus.scan(path).directives:
                if directive.kind == 'include' and directive.arg == f'"{target.removeprefix("include/")}"':
                    changes.replace(path, directive.start, directive.end, '', '', target)
    return changes, open_sites


def relocate(corpus, layout, changes, refs, symbol, origin, home, user, expected, allowed_new):
    origin_site = declaration(corpus, origin, symbol, 'data')
    exists = (corpus.root / home).is_file()
    home_site = declaration(corpus, home, symbol, 'data') if exists else None
    if not origin_site and not home_site:
        # A merged tree may already have chosen a different focused home.
        others = [path for path in refs if path.startswith('include/') and path != origin]
        if len(others) == 1:
            alternate = declaration(corpus, others[0], symbol, 'data')
            if alternate and normalize(alternate[2].text) == normalize(expected):
                return None
        raise ValueError('reviewed extern missing from the old and new homes')
    for site in (origin_site, home_site):
        if site and normalize(site[2].text) != normalize(expected):
            raise ValueError('extern spelling or type changed since the review')
    if any(path.startswith('include/') and path not in (origin, home) for path in refs):
        raise ValueError('another header references the object')
    users = {path: offsets for path, offsets in refs.items() if path.startswith('src/')}
    if user and users.keys() != {user}:
        raise ValueError('source witnesses changed since the review')
    if not users:
        raise ValueError('no source reference remains')
    if not exists and home not in allowed_new:
        raise ValueError(f'feature header is unavailable: {home}')
    scan = corpus.scan(home) if exists else cscan.scan(new_header(home))
    if header_depth(scan) != 1:
        raise ValueError(f'{home} has no conventional include guard')
    spec = set((origin_site or home_site)[2].spec)
    common = {'s8', 's16', 's32', 'u8', 'u16', 'u32'}
    allowed = (cscan.BASE_TYPES | cscan.QUALIFIERS | common) - {'volatile', '__volatile__'}
    if not spec <= allowed:
        raise ValueError('extern uses a type outside the common type set')
    connections = []
    for path, offsets in sorted(users.items()):
        if exists and all(layout.sees(path, offset, home) for offset in offsets):
            continue
        if exists and path in corpus.closure(home):
            raise ValueError(f'adding {home} to {path} would create an include cycle')
        connections.append(path)
    if not exists and not changes.insertions[home]:
        changes.insert(home, 0, new_header(home).removesuffix('#endif\n'), symbol, home)
    if not home_site:
        at = scan.directives[-1].start if exists else 0
        if exists and spec & common and 'include/common.h' not in layout.definite_headers(home):
            changes.connect(home, 'include/common.h', symbol)
        changes.insert(home, at, (origin_site or home_site)[2].text + '\n', symbol, home)
    for path in connections:
        changes.connect(path, home, symbol)
    return origin_site[:2] if origin_site else None


def finish_headers(changes, new_headers):
    for path in new_headers:
        if changes.insertions[path] and not (changes.corpus.root / path).is_file():
            changes.insert(path, 0, '\n#endif\n', '', path)


@cache
def tokens(text):
    return frozenset(cscan.IDENT.findall(cscan.mask(text)))


def names_exported(scan):
    names = {decl.name for item in scan.items for decl in item.decls if decl.name}
    for directive in scan.directives:
        if directive.kind == 'define' and (match := cscan.IDENT.match(directive.arg)):
            names.add(match.group())
    names.update(re.findall(r'\b(?:struct|union|enum)\s+([A-Za-z_]\w*)\s*\{', scan.masked))
    for match in re.finditer(r'\benum\s*(?:[A-Za-z_]\w*\s*)?\{([^{}]*)\}', scan.masked):
        for entry in match[1].split(','):
            if name := cscan.IDENT.match(entry.strip()):
                names.add(name.group())
    return names


def prune_bucket_includes(corpus, assignments):
    """Keep the include if any identifier or external dependency would be lost."""
    changes = Changes(corpus, 'data-include-review')
    layout = Layout(corpus)
    open_sites = []
    buckets = {row['home'] for row in assignments}

    @cache
    def exports(path):
        return names_exported(corpus.scan(path))

    @cache
    def object_externs(path):
        scan = corpus.scan(path)
        return {(decl.name, normalize(item.text)) for item in scan.items
                if item.kind == 'decl' and 'extern' in item.storage and len(item.decls) == 1
                and item.cond_depth == header_depth(scan)
                for decl in item.decls if decl.name and not decl.is_function}

    @cache
    def unresolved_directives(path):
        return {d.arg for d in corpus.scan(path).directives if d.kind == 'include'
                and (not d.arg.startswith('"') or not corpus.resolve_include(path, d.arg.split('"')[1]))}

    @cache
    def has_pragma(path):
        return bool(re.search(r'^\s*#\s*pragma\b', corpus.scan(path).masked, re.M))

    for row in assignments:
        path, target = row['file'], row['home']
        scan = corpus.scan(path)
        literal = f'"{target.removeprefix("include/")}"'
        covers = [d for d in scan.directives if d.kind == 'include' and d.arg == literal]
        if not covers:
            continue
        if len(covers) != 1 or not path.endswith('.c') or covers[0].depth != 0:
            open_sites.append(('', path, f'{target}: include is repeated, conditional, or in a header'))
            continue
        anchor = covers[0]
        roots = []
        for directive in scan.directives:
            if (directive.kind == 'include' and directive.start < anchor.start and directive.depth == 0
                    and directive.arg.startswith('"')
                    and layout.same_section_or_prefix(path, directive.start, layout.section(path, anchor.start))):
                resolved = corpus.resolve_include(path, directive.arg.split('"')[1])
                if resolved:
                    roots.append(resolved)
        preserved = set().union(*(layout.definite_headers(root) for root in roots))
        lost = set(corpus.closure(target)) - preserved
        if any(has_pragma(header) for header in lost):
            open_sites.append(('', path, f'{target}: retains a compiler directive'))
            continue
        available = set().union(*(unresolved_directives(header) for header in preserved | {path}))
        missing = set().union(*(unresolved_directives(header) for header in lost)) - available
        if missing:
            open_sites.append(('', path, f'{target}: retains an external include'))
            continue
        available_externs = set().union(*(object_externs(header) for header in preserved))
        old_externs = set().union(*(object_externs(header) for header in lost))
        same_externs = {name for name, _ in old_externs & available_externs}
        same_externs -= {name for name, _ in old_externs - available_externs}
        names = set().union(*(exports(header) for header in lost)) - same_externs
        # Use whole files conservatively. A retained header may refer to an export
        # even if this source file never spells that identifier itself.
        reachable = set(corpus.closure(path)) - lost
        used = set()
        for name in reachable:
            used.update(names & tokens(corpus.text(name)))
        needed = set()
        for name in used:
            providers = {header for header in lost if name in exports(header)}
            if len(providers) != 1:
                break
            provider, = providers
            if set(corpus.closure(provider)) & buckets or has_pragma(provider):
                break
            needed.add(provider)
        else:
            direct = sorted(header for header in needed
                            if all(header == other or header not in corpus.closure(other) for other in needed))
            if 'include/m2c_compat.h' in direct and 'include/common.h' not in preserved:
                # The compatibility typedefs use the scalar types from common.h.
                common = 'include/common.h'
                direct = [common] + [header for header in direct if header != common]
            if all(path not in corpus.closure(header) for header in direct):
                replacement = ''.join(f'#include "{header.removeprefix("include/")}"\n' for header in direct)
                changes.replace(path, anchor.start, anchor.end, replacement, '', target)
                continue
        open_sites.append(('', path, f'{target}: still exports ' + ', '.join(sorted(used))))
    return changes, open_sites



def record_export(corpus, origin, home, record, text, moving):
    """Find the reviewed extern that is published with its exact record type."""
    items = cscan.scan(text).items
    if (len(items) != 1 or tuple(items[0].spec) != (record,) or len(items[0].decls) != 1
            or items[0].decls[0].is_function or 'extern' not in items[0].storage):
        raise ValueError(f'{record}: expected an extern with the reviewed record type')
    name = items[0].decls[0].name
    path = origin if moving else home
    site = declaration(corpus, path, name, 'data')
    if not site or normalize(site[2].text) != normalize(text):
        raise ValueError(f'{path}: record extern {name} changed since review')
    other = home if moving else origin
    if (corpus.root / other).is_file() and declaration(corpus, other, name, 'data'):
        raise ValueError(f'{name}: expected a single extern in the reviewed headers')
    return name, site


def record_moves(corpus, assignments, new_headers):
    changes = Changes(corpus, 'record-review')
    refs = references(corpus, {row['symbol'] for row in assignments})
    layout = Layout(corpus)
    for row in assignments:
        name, origin, home, expected = (row[key] for key in ('symbol', 'file', 'home', 'declaration'))
        exists = (corpus.root / home).is_file()
        if not exists and home not in new_headers:
            raise ValueError(f'{name}: feature header is unavailable')
        scan = corpus.scan(home) if exists else cscan.scan(new_header(home))
        if header_depth(scan) != 1:
            raise ValueError(f'{home} has no conventional include guard')
        records = []
        for path in (origin, home) if exists else (origin,):
            for item in corpus.scan(path).items:
                record = record_body(corpus.scan(path), item)
                if record and record[0] == name:
                    if normalize(item.text) != normalize(expected):
                        raise ValueError(f'{name}: record body changed since the review')
                    records.append((path, item))
        if len({path for path, _ in records}) != len(records) or not records:
            raise ValueError(f'{name}: expected one record body in its old or new home')
        others = set(refs[name]) - {origin, home}
        tag = re.compile(r'^[ \t]*struct[ \t]+' + re.escape(name) + r'[ \t]*;[ \t]*$', re.M)
        for path in sorted(others):
            if not path.endswith('.h'):
                continue
            masked = corpus.scan(path).masked
            forwards = [match.span() for match in tag.finditer(masked)]
            if all(any(start <= offset < end for start, end in forwards) for offset in refs[name][path]):
                others.remove(path)
        if not others or any(not path.startswith(row['source prefix']) for path in others):
            raise ValueError(f'{name}: record has a new source or header user')
        old = next((item for path, item in records if path == origin), None)
        export = row.get('extern')
        if export:
            symbol, site = record_export(corpus, origin, home, name, export, old is not None)
        if old:
            text = corpus.text(origin)
            start = text.rfind('\n', 0, old.start) + 1
            end = text.find('\n', old.end) + 1
            if start != old.start or not end or text[old.end:end].strip():
                raise ValueError(f'{name}: record is no longer a standalone declaration')
            replacement = f'#include "{home.removeprefix("include/")}"\n' if export else ''
            changes.replace(origin, start, end, replacement, name, home)
        if not exists:
            changes.insert(home, 0, new_header(home).removesuffix('#endif\n'), name, home)
        at = scan.directives[-1].start if exists else 0
        if not any(path == home for path, _ in records):
            changes.insert(home, at, expected + '\n', name, home)
        if export and old:
            changes.replace(origin, *site[:2], '', symbol, home)
            changes.insert(home, at, '\n' + site[2].text + '\n', symbol, home)
        for path in sorted(others):
            if export and old and all(layout.sees(path, offset, origin) for offset in refs[name][path]):
                continue
            if not exists or not all(layout.sees(path, offset, home) for offset in refs[name][path]):
                changes.connect(path, home, name)
    finish_headers(changes, new_headers)
    return changes

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('kind', choices=('data-review', 'data-include-review', 'record-review'))
    parser.add_argument('--root', type=Path, default=Path('.'))
    parser.add_argument('--relocate', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--new-header', action='append', default=[])
    parser.add_argument('--drop-edge', action='append', nargs=2, default=[])
    parser.add_argument('--apply', action='store_true')
    args = parser.parse_args()
    with args.relocate.open(newline='') as source:
        assignments = list(csv.DictReader(source, delimiter='\t'))
    corpus = model.Corpus(args.root)
    if args.kind == 'data-review':
        changes, open_sites = data_moves(corpus, assignments, args.new_header, args.drop_edge)
        finish_headers(changes, args.new_header)
    elif args.kind == 'record-review':
        changes = record_moves(corpus, assignments, args.new_header)
        open_sites = []
    else:
        changes, open_sites = prune_bucket_includes(corpus, assignments)
    changed = dict(changes.render())
    args.out.mkdir(parents=True, exist_ok=True)
    write_tsv(args.out / 'moves.tsv', ('class', 'symbol', 'file', 'home', 'from', 'to'), changes.rows)
    write_tsv(args.out / 'open.tsv', ('symbol', 'file', 'reason'), open_sites)
    (args.out / 'paths.txt').write_text(''.join(path + '\n' for path in changed))
    if args.drop_edge and open_sites:
        raise SystemExit('required shared include edge remains until every object is placed')
    if args.apply:
        for path, text in changed.items():
            (args.root / path).write_bytes(text.encode('utf-8', 'surrogateescape'))
    print(f'{args.kind}: {len(changes.rows)} edits in {len(changed)} paths, {len(open_sites)} held')


if __name__ == '__main__':
    main()
