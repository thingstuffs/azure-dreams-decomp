"""Plan complete declaration families from a census TSV, or apply the checked moves.

The input columns are clause, class, site (symbol) and file. Lines in --only
refer to this TSV, counting its heading as line 1. All anchors and include
edges are rediscovered from the current tree. Use the object comparison and
declaration agreement checks on the resulting paths before accepting changes.
"""
import argparse
from collections import Counter, defaultdict
import copy
import csv
import json
from pathlib import Path
import re
import sqlite3

from declaration_homes import (Edit, GENERATED, Sweep, cscan, decl_agreement, has_volatile,
                               missing_declaration_types, model, plan, write_tsv)


def outstanding(row, sites, definitions, sweep):
    """Count the offending sites, independent of their old line numbers."""
    kind = row['class']
    headers = {s.path for s in sites if s.header}
    if kind in ('local_redeclaration', 'declared_outside_header'):
        return sum(not s.header for s in sites)
    if kind == 'declared_in_several_headers':
        return max(0, len(headers) - 1)
    if kind == 'declared_unused':
        return len(sites)
    if kind == 'unprototyped_declaration':
        bare = re.compile(r'\b' + re.escape(row['site']) + r'\s*\(\s*\)')
        return sum(bool(bare.search(s.text)) for s in sites)
    if kind == 'no_header_prototype':
        return int(bool(definitions) and not headers)
    if kind == 'definition_does_not_see_prototype':
        return sum(not any(s.header and s.depth == sweep.depth(s.path) and
                           sweep.sees(d.path, d.start, s) for s in sites)
                   for d in definitions if d.path == row['file'])
    raise ValueError(f'unsupported declaration class: {kind}')


def link_references(root, names):
    """An unused declaration needs both lexical and recorded negative evidence."""
    if not names:
        return set()
    linked = set()
    for rel in ('config/link/copy_links.json', 'config/overlays/modules.json',
                'config/overlays/module_placements.json'):
        path = root / rel
        if not path.is_file():
            return names
        linked.update(names.intersection(cscan.IDENT.findall(path.read_text())))
    database = root / 'build/codemap.db'
    if not database.is_file():
        return names
    db = sqlite3.connect(database.as_uri() + '?mode=ro&immutable=1', uri=True)
    try:
        marks = ','.join('?' for _ in names)
        for table in ('call_site', 'call_bind'):
            sql = f'SELECT DISTINCT callee FROM {table} WHERE callee IN ({marks})'
            linked.update(row[0] for row in db.execute(sql, sorted(names)))
    finally:
        db.close()
    return linked


class Worklist:
    def __init__(self, root, rows):
        self.rows = rows
        self.functions = f = Sweep(root, 'prototype-redundant', {}, connect=True,
                                   check_compat_imports=True, allow_include_prelude=True,
                                   allow_extern_marker=True)
        # One corpus and one pending include graph, separate symbol tables.
        self.objects = d = copy.copy(f)
        d.kind = 'data'
        d.declarations = defaultdict(list)
        d.definitions = defaultdict(list)
        d.complete_arrays = True
        d.shared_data_types = True
        d.inspect()
        self.floors = f.blocking_prototype_sites()
        self.pinned = d.pinned_data_imports()
        self.imports = defaultdict(list)
        self.logical_members = set()
        manifest = f.corpus.root / 'config/overlays/modules.json'
        if manifest.is_file():
            for module in json.loads(manifest.read_text())['modules']:
                # A separate allocation witness has no independent production
                # recipe. The module source owns its physical declarations.
                self.logical_members.update(member['source'] for member in module.get('data_members', ())
                                            if member['source'] != module['source'])
                for entry in module.get('imports', ()):
                    self.imports[entry['symbol']].append((module, entry))
        self.addresses = decl_agreement.name_addresses(f.corpus.root)
        self.function_aliases = defaultdict(set)
        names = f.corpus.root / 'config/names.tsv'
        if names.is_file():
            for line in names.read_text().splitlines():
                fields = line.split('\t')
                if len(fields) >= 3 and fields[0].startswith('0x') and fields[1].startswith('func_'):
                    self.function_aliases[fields[2]].add(fields[1])
        self.linked = link_references(f.corpus.root, {r['site'] for r in rows.values()
                                                      if r['class'] == 'declared_unused'})
        self.refs = defaultdict(list)
        self.before = {}
        spans = defaultdict(lambda: defaultdict(list))
        for line, row in rows.items():
            name = row['site']
            sweep = self.table(row)
            sites = sweep.declarations[name]
            self.before[line] = outstanding(row, sites, sweep.definitions[name], sweep)
            for site in sites:
                spans[site.path][name].append((site.start, site.end))
        for name, path, at in f.references({r['site'] for r in rows.values()}, spans):
            self.refs[name].append((path, at))

    def table(self, row):
        return {'type:data': self.objects, 'prototype': self.functions}[row['clause']]

    def delete_unused(self, name, sites, defs):
        f = self.functions
        if self.refs[name] or defs or name in self.linked:
            return 'use, definition or link evidence precludes deletion'
        if any(not s.header or s.path.startswith('include/sdk/') or
               len(cscan.scan(s.text).items[0].decls) != 1 for s in sites):
            return 'expected single non-library header declarations'
        f.edits.extend(Edit(name, site, site.path, '') for site in sites)
        return ''

    def placement(self, path, address):
        """Compare image bindings, including coincident views of different lengths."""
        regions = self.objects.region_model()
        found = set()
        for node in regions.regions(path, address):
            if node[0] != 'image':
                found.add(node)
                continue
            container, offset, size, base = regions.instances[node[1]]
            # Two views with the same file and load starts translate every
            # byte of their overlap identically. Outside the overlap keep
            # the separate identities, even if their labels match.
            if base <= address < base + size:
                node = ('image', container, offset, base)
            found.add(node)
        return found

    def guarded_import(self, name, sites):
        """Keep a source-only import within its recorded module or single loaded image."""
        f = self.functions
        paths = {site.path for site in sites}
        if len(paths) != 1 or sites[0].header or any(path not in paths for path, _ in self.refs[name]):
            return 'import has users outside one source'
        source = sites[0].path
        address = self.address(name)
        aliases = self.function_aliases.get(name, set())
        if len(aliases) > 1 or (aliases and self.address(next(iter(aliases))) != address):
            return 'ambiguous function spelling'
        records = [pair for symbol in aliases | {name} for pair in self.imports.get(symbol, ())]
        home = plan.header_for(source)
        if records:
            if len(records) != 1:
                return 'no unique module import'
            module, entry = records[0]
            interface = 'include/' + source[4:-2] + '.h'
            if interface in module['headers']:
                home = interface
            if (entry['kind'] != 'function' or source != module['source'] or
                    entry['vma'] != address or home not in module['headers'] or
                    model.container_of(source) != module['container']):
                return 'module kind, binding or interface differs'
        else:
            regions = self.objects.region_model()
            if (not regions or not (aliases or re.fullmatch(r'func_[0-9A-Fa-f]{8}', name))
                    or address is None or not regions.images_of(source)[1]):
                return 'no recorded function import or resolved image'
            nodes = self.placement(source, address)
            if len(nodes) != 1 or len(next(iter(nodes))) != 4:
                return 'import outside a unique loaded image'
        if f.address_index().targets(source, name):
            return 'import has a separate C entry'
        if home not in f.corpus.h_files or f.depth(home) != 1 or any(
                not f.reaches(source, home, site.start) for site in sites):
            return 'import header unavailable at declaration'
        proto = sites[0].text.removeprefix('extern ')
        at = f.corpus.scan(home).directives[-1].start
        types = missing_declaration_types(proto, set())
        if (has_volatile(proto) or any(GENERATED.fullmatch(t) for t in cscan.IDENT.findall(proto))
                or any(not self.type_visible(t, sites, home, at) for t in types)
                or any(t in cscan.tokens(proto) for t in ('struct', 'enum', 'union', '...'))):
            return 'import types unavailable in module header'
        if any(name in f.surface(p) for p in f.connected_files(home)):
            return 'module header already binds this name'
        f.additions[home].append((at, name, home, proto))
        f.edits.extend(Edit(name, site, home, '') for site in sites)
        return ''

    def address(self, name):
        if re.fullmatch(r'func_[0-9A-Fa-f]{8}', name):
            return int(name[5:], 16)
        if name in self.addresses:
            return int(self.addresses[name], 16)
        return decl_agreement.name_address(name)

    def routine(self, name, kind, sites, defs):
        f = self.functions
        if kind == 'declared_unused':
            return self.delete_unused(name, sites, defs)
        if kind == 'unprototyped_declaration':
            # Screen all promoted calls together, separately from removals.
            f.kind = 'prototype-unprototyped'
            problem = f.prototype_problem(name, sites, defs)
            f.kind = 'prototype-redundant'
            if problem:
                return problem
            prototype = f.prototype_text(defs[0])
            if has_volatile(prototype) or any(GENERATED.fullmatch(t) for t in cscan.IDENT.findall(prototype)):
                return 'definition requires owner type review'
            self.promotions.extend(Edit(name, s, s.path, prototype) for s in sites if s.key is None)
            return ''
        problem = f.prototype_problem(name, sites, defs)
        if problem:
            return problem
        if not defs:
            return self.guarded_import(name, sites)
        definition = defs[0]
        home = plan.header_for(definition.path)
        if definition.depth or home not in f.corpus.h_files or f.depth(home) != 1:
            return 'no guarded definition folder header'
        owners = [s for s in sites if s.path == home]
        if not owners:
            if any(s.header for s in sites):
                # Keep the definition folder independent of the old interfaces.
                # Only retire them when every use already sees this folder.
                if any(not f.reaches(p, home, at) for p, at in self.refs[name]):
                    return 'caller lacks the defining folder header'
                prototype = f.prototype_text(definition)
                at = f.corpus.scan(home).directives[-1].start
                types = missing_declaration_types(prototype, set())
                if (has_volatile(prototype) or any(GENERATED.fullmatch(t) for t in cscan.IDENT.findall(prototype))
                        or any(t in cscan.tokens(prototype) for t in ('struct', 'enum', 'union', '...'))
                        or any(not self.type_visible(t, sites + defs, home, at) for t in types)):
                    return 'definition types unavailable in owning header'
                f.additions[home].append((at, name, home, prototype))
                f.edits.extend(Edit(name, site, home, '') for site in sites)
                return ''
            f.leads[name] = home, {s.path for s in sites + defs}
            if not f.publish_prototype(name, definition, sites):
                return 'cannot publish definition types or connect folder header'
            return ''
        if len(owners) != 1:
            return 'multiple owner anchors'
        owner = owners[0]
        if kind == 'definition_does_not_see_prototype':
            mark = len(f.open)
            f.connect_definition(name, sites, defs)
            return f.open[-1][2] if len(f.open) > mark else ''
        copies = [s for s in sites if s != owner]
        uncovered = {}
        for path, at in self.refs[name]:
            if not f.sees(path, at, owner):
                key = path, f.inline_member(path, at)
                uncovered[key] = min(at, uncovered.get(key, at))
        if not f.connect_prototype_users(name, owner, copies, uncovered):
            return f.open[-1][2]
        f.edits.extend(Edit(name, s, home, '') for s in copies)
        return ''

    def data_homes(self, name, paths, container):
        """Prefer a focused data header in the importing folder when one exists."""
        d = self.objects
        folders = {plan.header_for(path)[:-2] for path in paths}
        if len(folders) == 1:
            folder = folders.pop()
            species = Path(folder).name
            if (folder.startswith('include/dungeon/monster/') and name.startswith(species + '_')
                    and name.endswith('_frames')):
                target = folder + '_frames.h'
                if target not in d.corpus.h_files:
                    from rehome_data import new_header
                    d.corpus._text[target] = new_header(target)
                    d.corpus.h_files.append(target)
                yield target
            parts = name.split('_')
            for length in range(len(parts) - 1, 1, -1):
                prefix = '_'.join(parts[:length])
                target = f'{folder}/{prefix}_data.h'
                if target in d.corpus.h_files and any(n.startswith(prefix + '_') for n in d.surface(target)):
                    yield target
        yield f'include/{container}/data.h'

    def type_visible(self, token, sites, home, at):
        d = self.objects
        if d.shared_typedef_visible(token, sites, home, at):
            return True
        # An unrelated source can define a private typedef of the same name.
        # Only accept the *same* unconditional header anchor everywhere, with
        # no competing declaration or macro in any of these include closures.
        if GENERATED.fullmatch(token):
            return False
        providers = set()
        for path, before in [(home, at)] + [(s.path, s.start) for s in sites]:
            bindings = [p for p in d.connected_files(path) if token in d.surface(p)]
            if len(bindings) != 1:
                return False
            header = bindings[0]
            ends = [end for end, n in d.typedef_anchors(header) if n == token]
            if (not header.startswith('include/') or len(ends) != 1 or
                    d.surface(header)[token] != {('binding', header)} or
                    (ends[0] > before if path == header else not d.reaches(path, header, before))):
                return False
            providers.add(header)
        return len(providers) == 1

    def forward_element(self, token, home):
        """A visible forward typedef alone cannot supply an array element.

        A source may complete the tag privately after including its headers.
        Require a body on the record typedef itself for this automatic move.
        """
        d = self.objects
        for path in d.connected_files(home):
            for end, name in d.typedef_anchors(path):
                if name != token:
                    continue
                item = next(i for i in d.corpus.scan(path).items if i.end == end)
                if ({'struct', 'union', 'enum'}.intersection(item.spec) and '{' not in item.spec
                        and any(decl.name == token and not decl.ptr for decl in item.decls)):
                    return True
        return False

    def datum(self, name, sites, defs):
        d = self.objects
        if name in self.pinned:
            return 'pinned import witness'
        if any(s.block for s in sites):
            return 'block scope requires review'
        extent = d.existing_array_extent(name, sites, defs)
        problem = d.record_or_data_problem(sites, defs)
        if problem and extent is None:
            return problem
        seed = next(s for s in sites if extent is None or s.key == extent)
        paths = {path for path, _ in self.refs[name]} | {s.path for s in sites if not s.header}
        containers = {model.container_of(p) for p in paths}
        if not paths or len(containers) != 1 or any(not p.endswith('.c') for p in paths):
            return 'no single importing program or header contains a use'
        if defs:
            if 'static' in cscan.tokens(defs[0].text) or defs[0].depth:
                return 'private or conditional object definition'
            homes = [plan.header_for(defs[0].path)]
        else:
            address = self.address(name)
            model_ = d.region_model()
            if address is None or model_ is None:
                return 'missing data placement evidence'
            if any(self.functions.address_index().targets(p, name) for p in paths):
                return 'address binds a C routine'
            placements = {node for p in paths for node in self.placement(p, address)}
            if len(placements) != 1 or next(iter(placements))[0] == 'unplaced':
                return 'data placement is ambiguous'
            homes = self.data_homes(name, paths, containers.pop())
        spec, suffix, prefix = seed.key
        required = set(spec) - cscan.BASE_TYPES - cscan.QUALIFIERS
        problem = 'no guarded data home'
        for home in homes:
            if home not in d.corpus.h_files or d.depth(home) != 1:
                continue
            # The per-file counter includes headers. Removing an unknown
            # spelling at the source cannot pay for adding it to a header.
            if (re.search(r'\bM2C_\w+', seed.text)
                    and not any(s.path == home for s in sites)):
                problem = 'publishing here would add an unknown type to the header'
                continue
            at = d.corpus.scan(home).directives[-1].start
            if any(not self.type_visible(word, sites + defs, home, at) for word in required):
                problem = 'data type lacks a shared visible header definition'
                continue
            if suffix.startswith('[') and not prefix and any(self.forward_element(t, home) for t in required):
                problem = 'array element needs a complete record in the owning header'
                continue
            if any(name in d.surface(p) for p in d.consumers(home)
                   if not any(s.path == p for s in sites + defs)):
                problem = 'conflicting binding at a consumer'
                continue
            assignments = [dict(file=s.path, declaration=s.text, home=home) for s in sites]
            problem = d.relocate_data_family(name, assignments)
            if not problem:
                return ''
        return problem

    def reuse_includes(self):
        """Do not insert another copy of a guarded home already before every use.

        A declaration can precede its existing include in the same section.
        Check every use after removal, including directives and projected
        members. Never rely on another newly planned edge for this check.
        """
        d = self.objects
        for i, edit in enumerate(d.edits):
            if not edit.replacement.startswith('#include '):
                continue
            path = edit.site.path
            if not any(target == edit.home for _, target in d.include_edges(path)):
                continue
            refs = [(p, at) for p, at in self.refs[edit.symbol] if path in d.connected_files(p)]
            if refs and all(d.reaches(p, edit.home, at) for p, at in refs):
                d.edits[i] = Edit(edit.symbol, edit.site, edit.home, '')

    def collect(self, selected, exclude):
        f, d = self.functions, self.objects
        issues = {}
        self.promotions = []
        for line, row in self.rows.items():
            if not self.before[line] or line not in selected:
                continue
            name, kind = row['site'], row['class']
            if name in issues:
                continue
            sweep = self.table(row)
            sites, defs = sweep.declarations[name], sweep.definitions[name]
            if name in exclude:
                reason = 'excluded after comparison or review'
            elif (f.declarations[name] or f.definitions[name]) and (d.declarations[name] or d.definitions[name]):
                reason = 'name used for both function and object'
            elif row['file'] not in {s.path for s in sites + defs}:
                reason = 'original source anchor changed'
            elif any(s.path in self.logical_members for s in sites):
                reason = 'logical allocation belongs to a different module source'
            elif any(not sweep.editable(s) or (name, s.path) in self.floors or
                     (name, s.path) in f.static_sites for s in sites):
                reason = 'protected, conditional or private anchor'
            elif sweep is d:
                reason = self.datum(name, sites, defs)
            else:
                reason = self.routine(name, kind, sites, defs)
            issues[name] = reason
        if self.promotions:
            check = copy.copy(f)
            check.edits, check.open = self.promotions, []
            check.screen_promotions()
            f.edits.extend(check.edits)
            for name, _, reason in check.open:
                issues[name] = reason
        self.reuse_includes()
        d.prune_includes()
        changed = d.render()
        homes = {edit.symbol: edit.home for edit in d.edits}
        homes.update((name, home) for entries in d.additions.values() for _, name, home, _ in entries)
        report = []
        for line, row in self.rows.items():
            name = row['site']
            if not self.before[line]:
                status, reason = 'gone', ''
            elif line not in selected:
                status, reason = 'skip', ''
            elif name in homes:
                status, reason = 'plan', ''
            else:
                status, reason = 'hold', issues[name] or 'no eligible move'
            report.append((line, name, row['class'], self.before[line], status, reason, homes.get(name, '')))
        return changed, report


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=Path('.'))
    parser.add_argument('--worklist', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--only', type=Path, help='file of input line numbers')
    parser.add_argument('--exclude', type=Path, help='file of symbols to leave unchanged')
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--dry-run', action='store_true', help='report only (default)')
    mode.add_argument('--apply', action='store_true')
    args = parser.parse_args(argv)
    with args.worklist.open(newline='') as source:
        reader = csv.DictReader(source, delimiter='\t')
        rows = {reader.line_num: row for row in reader}
    selected = set(map(int, args.only.read_text().split())) if args.only else set(rows)
    if selected - rows.keys():
        parser.error('unknown input line')
    exclude = set(args.exclude.read_text().split()) if args.exclude else set()
    sweep = Worklist(args.root, rows)
    changed, report = sweep.collect(selected, exclude)
    args.out.mkdir(parents=True, exist_ok=True)
    write_tsv(args.out / 'report.tsv', ('line', 'symbol', 'class', 'before', 'status', 'reason', 'home'), report)
    d = sweep.objects
    moves = [(e.symbol, e.site.path, e.home, e.site.text, e.replacement) for e in d.edits]
    moves.extend((name, rel, home, '', text) for rel, entries in sorted(d.additions.items())
                 for _, name, home, text in entries)
    write_tsv(args.out / 'moves.tsv', ('symbol', 'file', 'home', 'from', 'to'), moves)
    (args.out / 'paths.txt').write_text(''.join(path + '\n' for path in changed))
    if args.apply:
        for path, text in changed.items():
            (args.root / path).write_bytes(text.encode('utf-8', 'surrogateescape'))
    print(f'{len(changed)} files, {dict(Counter(row[4] for row in report))}')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
