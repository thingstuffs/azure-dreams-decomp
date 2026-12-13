#!/usr/bin/env python3
"""Consolidate equivalent declarations using existing headers and guarded anchors."""

from __future__ import annotations

import argparse
from collections import Counter, defaultdict
import csv
from dataclasses import dataclass, replace
from functools import cache
import json
from pathlib import Path
import re
import sys

TOOLS = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(TOOLS / 'headers'), str(TOOLS / 'lint')]

import cscan
import decl_agreement
from debt_check import GENERATED
from handler_addresses import AddressIndex
import model
import plan
import refresh_layout_inline

LITERAL_ARRAY_EXTENTS = re.compile(r'(?:\[\s*(?:[0-9]+|0[xX][0-9A-Fa-f]+)?\s*\]\s*)*')


@dataclass(frozen=True)
class Site:
    path: str
    start: int
    end: int
    depth: int
    text: str
    key: tuple
    block: bool = False

    @property
    def header(self):
        return self.path.startswith('include/')


@dataclass(frozen=True)
class Edit:
    symbol: str
    site: Site
    home: str
    replacement: str


def signature(spec, decl, aliases):
    """Keep tags and pointer qualifiers in the comparison."""
    params = model.proto_params(decl.params)
    if params is None:
        return None
    args = []
    for tokens in params:
        if '[' in tokens or '(' in tokens or '*' in tokens and {'const', 'volatile'}.intersection(tokens):
            args.append(tuple(tokens))
            continue
        tags = tuple(t for t in tokens if t in ('struct', 'union', 'enum'))
        args.append((tags, decl_agreement.normalize_type(' '.join(tokens), aliases)))
    tags = tuple(t for t in spec if t in ('struct', 'union', 'enum'))
    return tags, decl_agreement.normalize_type(' '.join(spec), aliases), declarator_prefix(decl), tuple(args)


def declarator_prefix(decl):
    tokens = cscan.tokens(decl.text)
    return tuple(tokens[:tokens.index(decl.name)])


def header_depth(scan, *, allow_include_prelude=False):
    """Allow only unconditional text or text inside a conventional outer include guard."""
    directives = scan.directives
    start = 0
    if allow_include_prelude:
        count = 0
        for directive in directives:
            if directive.kind != 'include' or directive.depth or scan.masked[start:directive.start].strip():
                break
            start = directive.end
            count += 1
        directives = directives[count:]
    if len(directives) < 3:
        return 0
    begin, define, *_, end = directives
    if (begin.kind == 'ifndef' and define.kind == 'define' and define.arg == begin.arg
            and end.kind == 'endif' and end.depth == 0
            and not scan.masked[start:begin.start].strip() and not scan.masked[end.end:].strip()
            and not any(d.kind in ('else', 'elif') and d.depth == 1 for d in directives)):
        return 1
    return 0


def is_protected(text):
    return bool(re.search(r'/\*|//|^\s*#|__attribute__', text, re.M))


def has_volatile(text):
    return bool({'volatile', '__volatile__'} & set(cscan.tokens(cscan.mask(text))))


def normalize(text):
    return ' '.join(cscan.tokens(cscan.mask(text)))


def object_spec(spec):
    """An extern's type words with the fixed-width typedefs spelled as their C types (s32 and int name one type,
    so two headers that spell them differently expose the same binding)."""
    words = ' '.join(decl_agreement.FIXED_ALIASES.get(word, word) for word in spec).split()
    text = ' '.join(words)
    for long_form, short_form in (('unsigned int', 'unsigned'), ('signed int', 'int'), ('short int', 'short')):
        text = re.sub(r'\b%s\b' % long_form, short_form, text)
    return tuple(text.split())


def missing_declaration_types(text, visible):
    item = cscan.scan(text).items[0]
    specs = [item.spec]
    for tokens in item.decls[0].params or []:
        spec, _, _, complex_, _ = model.param_parts(tokens)
        if not complex_:
            specs.append(spec)
    known = cscan.BASE_TYPES | cscan.QUALIFIERS | set(visible)
    return {word for spec in specs if not {'struct', 'union', 'enum'}.intersection(spec)
            for word in spec if word not in known}


def promotion_call_risks(corpus, arities):
    if not arities:
        return []
    aliases = defaultdict(set)
    risks = set()
    paths = corpus.h_files + corpus.c_files
    for path in paths:
        for directive in corpus.scan(path).directives:
            if directive.kind != 'define':
                continue
            match = re.fullmatch(r'([A-Za-z_]\w*)\s+([A-Za-z_]\w*)', directive.arg)
            if match:
                aliases[match[2]].add(match[1])
            elif '(' in directive.arg:
                for name in set(cscan.IDENT.findall(directive.arg)) & arities.keys():
                    risks.add((name, path, f'macro call requires contract review at line {directive.line}'))

    call_names = defaultdict(set)
    for name in arities:
        seen = {name}
        pending = [name]
        while pending:
            next_names = aliases[pending.pop()] - seen
            pending.extend(next_names)
            seen.update(next_names)
        for spelling in seen:
            call_names[spelling].add(name)
    pattern = re.compile(r'\b(' + '|'.join(re.escape(n) for n in sorted(call_names)) + r')\s*\(')
    for path in paths:
        scan = corpus.scan(path)
        for item in scan.items:
            if item.kind != 'def':
                continue
            for call in pattern.finditer(scan.masked, *item.body):
                close = cscan._match(scan.masked, call.end() - 1, '(', ')')
                args = cscan._split_top(cscan.tokens(scan.masked[call.end():close - 1]))
                arity = 0 if args == [[]] else len(args)
                for name in call_names[call[1]]:
                    if arity != arities[name]:
                        line = scan.line_of(call.start())
                        risks.add((name, path, f'call at line {line} supplies {arity} arguments for {arities[name]} parameters'))
    return sorted(risks)


class Sweep:
    def __init__(self, root, kind, leads, connect=False, publish=(), canonical_typedefs=False, homes=(),
                 complete_arrays=False, check_compat_imports=False, shared_data_types=False,
                 allow_include_prelude=False, allow_extern_marker=False):
        self.corpus = model.Corpus(root)
        self.kind = kind
        self.leads = leads
        self.connect = connect
        self.publish = set(publish)
        self.homes = set(homes)
        self.complete_arrays = complete_arrays
        self.check_compat_imports = check_compat_imports
        self.shared_data_types = shared_data_types
        self.allow_include_prelude = allow_include_prelude
        self.allow_extern_marker = allow_extern_marker
        self.aliases = (decl_agreement.scalar_aliases(root) if canonical_typedefs
                        else decl_agreement.FIXED_ALIASES)
        self.added_edges = defaultdict(set)
        self.additions = defaultdict(list)
        self.definitions = defaultdict(list)
        self.declarations = defaultdict(list)
        self.edits = []
        self.open = []
        self.static_sites = set()
        self.inspect()

    def inspect(self):
        src = self.corpus.root / 'src'
        local_headers = sorted(p.relative_to(self.corpus.root).as_posix() for p in src.rglob('*.h'))
        self.source_paths = self.corpus.h_files + local_headers + self.corpus.c_files
        for path in self.source_paths:
            scan = self.corpus.scan(path)
            for item in scan.items:
                if self.kind == 'records':
                    record = record_body(scan, item)
                    if record:
                        name, key = record
                        self.declarations[name].append(self.site(path, item, key))
                    continue
                for decl in item.decls:
                    if self.kind.startswith('prototype'):
                        if decl.is_function and 'typedef' not in item.storage:
                            self.inspect_function(path, item, decl)
                    elif item.kind == 'decl' and not decl.is_function and 'typedef' not in item.storage and decl.name:
                        sites = self.declarations if 'extern' in item.storage else self.definitions
                        sites[decl.name].append(self.site(path, item, data_key(item, decl)))
            if self.kind == 'data' and path.endswith('.c'):
                self.inspect_block_externs(path, scan)

    def inspect_block_externs(self, path, scan):
        for item in scan.items:
            if item.kind != 'def':
                continue
            begin, end = item.body
            for match in re.finditer(r'^[ \t]+extern[ \t]+[^;{}#]+;', scan.masked[begin:end], re.M):
                start = begin + match.start()
                text = scan.text[start:begin + match.end()]
                inner = cscan.scan(text)
                for decl in inner.items[0].decls:
                    if not decl.is_function and decl.name:
                        statement = inner.items[0]
                        site = Site(path, start + statement.start, start + statement.end,
                                    item.cond_depth, statement.text, data_key(statement, decl), block=True)
                        self.declarations[decl.name].append(site)

    def inspect_function(self, path, item, decl):
        key = signature(item.spec, decl, self.aliases) if not decl.complex and len(item.decls) == 1 else None
        if item.kind == 'def' and ';' in self.corpus.scan(path).masked[item.start:item.body[0]]:
            key = None
        site = self.site(path, item, key)
        if item.kind == 'def':
            if 'static' not in item.storage:
                self.definitions[decl.name].append(site)
            return
        if item.kind == 'decl':
            self.declarations[decl.name].append(site)
            if 'static' in item.storage:
                self.static_sites.add((decl.name, path))

    @staticmethod
    def site(path, item, key):
        return Site(path, item.start, item.end, item.cond_depth, item.text, key)

    @cache
    def depth(self, path):
        return (header_depth(self.corpus.scan(path), allow_include_prelude=self.allow_include_prelude)
                if path.endswith('.h') else 0)

    @cache
    def include_edges(self, path):
        edges = []
        for directive in self.corpus.scan(path).directives:
            if directive.kind != 'include' or directive.depth != self.depth(path):
                continue
            match = re.match(r'"([^"]+)"', directive.arg)
            if match:
                target = self.corpus.resolve_include(path, match[1])
                if target:
                    edges.append((directive.start, target))
        return edges

    def sees(self, path, start, home):
        if path == home.path:
            member = self.inline_member(path, start)
            return home.start < start and (member is None or self.inline_member(path, home.start) == member)
        return self.reaches(path, home.path, start)

    @cache
    def inline_members(self):
        members = defaultdict(list)
        ledger = self.corpus.root / 'ledger/layout_inline.jsonl'
        if ledger.is_file():
            with ledger.open() as source:
                for line in source:
                    if line.strip():
                        row = json.loads(line)
                        start = row['offset']
                        members[row['tu_new']].append((start, start + row['inlined_bytes']))
        return members

    def inline_member(self, path, at):
        if self.kind not in ('data', 'records', 'prototype-redundant', 'prototype-visibility',
                             'prototype-visible-copies') or path not in self.inline_members():
            return None
        text = self.corpus.text(path)
        offset = len(text[:at].encode('utf-8', 'surrogateescape'))
        return next(((start, end) for start, end in self.inline_members()[path] if start <= offset < end), None)

    def reaches(self, path, target, before):
        seen = {path}
        member = self.inline_member(path, before)
        edges = self.include_edges(path)
        if member is not None:
            # Production projections prepend the owner's includes before the first member.
            first = min(self.inline_members()[path])[0]
            text = self.corpus.text(path)
            visible = []
            for start, header in edges:
                offset = len(text[:start].encode('utf-8', 'surrogateescape'))
                if offset < first or member[0] <= offset < member[1]:
                    visible.append((start, header))
            edges = visible
        pending = [h for start, h in edges if start < before]
        while pending:
            source = pending.pop()
            if source == target:
                return True
            if source not in seen:
                seen.add(source)
                pending.extend(h for _, h in self.include_edges(source))
        return False

    def editable(self, site):
        sc = self.corpus.scan(site.path)
        line_start = sc.text.rfind('\n', 0, site.start) + 1
        line_end = sc.text.find('\n', site.end)
        if line_end < 0:
            line_end = len(sc.text)
        tail = sc.text[site.end:line_end].strip()
        # The exact storage marker merely repeats external linkage. Keep
        # every other annotation, including a second comment, protected.
        marker = self.allow_extern_marker and tail == '/* extern */'
        return (site.depth == self.depth(site.path) and not is_protected(site.text)
                and not sc.text[line_start:site.start].strip() and (not tail or marker))

    @cache
    def typedef_anchors(self, path):
        return [(item.end, decl.name) for item in self.corpus.scan(path).items
                if 'typedef' in item.storage and item.cond_depth == self.depth(path)
                for decl in item.decls if decl.name]

    def visible_typedefs(self, path, before):
        names = {name for end, name in self.typedef_anchors(path) if end <= before}
        seen = {path}
        pending = [header for start, header in self.include_edges(path) if start < before]
        while pending:
            header = pending.pop()
            if header in seen:
                continue
            seen.add(header)
            names.update(name for _, name in self.typedef_anchors(header))
            pending.extend(target for _, target in self.include_edges(header))
        return names

    def choose_home(self, name, sites, defs):
        headers = [s for s in sites if s.header and s.key is not None and s.depth == self.depth(s.path)]
        if self.kind.startswith('prototype'):
            headers = [s for s in headers if Path(s.path).stem != name or sum(
                d.is_function for item in self.corpus.scan(s.path).items
                for d in item.decls if item.kind == 'decl') > 1]
        if not headers:
            return None
        lead = self.leads.get(name)
        hinted = lead[0] if lead else ''
        if defs and self.kind.startswith('prototype'):
            preferred = plan.header_for(defs[0].path)
        else:
            preferred = ''
        return min(headers, key=lambda site: (
            site.path != preferred,
            site.path != hinted,
            -sum(self.sees(d.path, d.start, site) for d in defs),
            len(Path(site.path).parts),
            site.path, site.start,
        ))

    def prototype_problem(self, name, sites, defs):
        if any((name, s.path) in self.static_sites for s in sites):
            return 'static declaration shares the name'
        if self.kind == 'prototype-unprototyped':
            return self.promotion_problem(name, sites, defs)
        if any(s.key is None for s in sites):
            return 'unprototyped or complex declaration requires a separate trial'
        if len({s.key for s in sites + defs}) != 1:
            return 'definition or declaration signature differs'
        if len(defs) > 1:
            return 'multiple definitions require link identity evidence'
        return ''

    def promotion_problem(self, name, sites, defs):
        if len(defs) != 1 or defs[0].key is None:
            return 'no single prototyped definition'
        if any(s.key is not None and s.key != defs[0].key for s in sites):
            return 'definition or declaration signature differs'
        if any(s.key is None and not self.promotable(name, s, defs[0]) for s in sites):
            return 'old declaration shape or return type differs'
        return ''

    def promotable(self, name, site, definition):
        match = re.fullmatch(r'((?:extern\s+)?[\w\s*]+?)\b' + re.escape(name) + r'\s*\(\s*\)\s*;', site.text)
        if not match or not self.editable(site):
            return False
        tags, ret, prefix, _ = definition.key
        expected = ' '.join([*tags, ret, *prefix])
        return (not tags and not {'const', 'volatile'}.intersection(prefix)
                and decl_agreement.normalize_type(match[1], self.aliases)
                == decl_agreement.normalize_type(expected, self.aliases))

    def record_or_data_problem(self, sites, defs):
        if len({s.key for s in sites + defs}) != 1 or sites[0].key is None:
            return 'declaration shape, type, extent or record body differs'
        if len(defs) > 1:
            return 'multiple object definitions require link identity evidence'
        return ''

    def existing_array_extent(self, name, sites, defs):
        """Find a complete header declaration compatible with each incomplete view."""
        if self.kind != 'data' or not self.complete_arrays:
            return None
        keys = {site.key for site in sites + defs}
        if len(keys) != 2 or None in keys or len(defs) > 1:
            return None
        for site in sites:
            spec, suffix, prefix = site.key
            if (site.header and re.fullmatch(r'\[ [1-9][0-9]* \]', suffix)
                    and (spec, '[ ]', prefix) in keys):
                address = decl_agreement.name_address(name)
                if address is None or self.one_region(name, address, sites + defs) is not None:
                    return site.key
        return None

    @cache
    def surface(self, path):
        """Declarations, record tags and macros that can be exposed by an include."""
        scan = self.corpus.scan(path)
        found = defaultdict(set)
        for item in scan.items:
            if item.kind not in ('decl', 'def', 'other'):
                continue
            for decl in item.decls:
                if not decl.name:
                    continue
                if decl.is_function and 'typedef' not in item.storage:
                    key = signature(item.spec, decl, self.aliases)
                    if key is not None and 'static' not in item.storage and item.kind == 'decl':
                        found[decl.name].add(('function', key))
                    else:
                        found[decl.name].add(('binding', path))
                elif item.kind == 'decl' and 'extern' in item.storage:
                    found[decl.name].add(('object', object_spec(item.spec), normalize(decl.text)))
                else:
                    found[decl.name].add(('binding', path))
            record = record_body(scan, item)
            if record:
                name, (tag, _, _) = record
                if tag:
                    found['struct ' + tag].add(('record', path, name))
        for directive in scan.directives:
            if directive.kind == 'define':
                match = re.match(r'([A-Za-z_]\w*)(.*)', directive.arg, re.S)
                if match:
                    found[match[1]].add(('macro', match[2].strip()))
        return found

    def connected_files(self, path):
        root = self.corpus
        seen = set(root.closure(path))
        pending = list(seen)
        while pending:
            at = pending.pop()
            for home in self.added_edges[at]:
                new = set(root.closure(home)) - seen
                pending.extend(new)
                seen.update(new)
        return seen

    @cache
    def consumers(self, path):
        if not path.endswith('.h'):
            return [path]
        all_paths = self.corpus.c_files + self.corpus.h_files
        return [p for p in all_paths if path in self.corpus.closure(p)]

    @cache
    def calls(self, path):
        return plan._called(self.corpus, path)

    @cache
    def uses_compat_header(self, path):
        return any(d.kind == 'include' and d.arg == '"m2c_compat.h"'
                   for d in self.corpus.scan(path).directives)

    @cache
    def defines_compat_type(self, path):
        return any(name == 'M2C_UNK' for _, name in self.typedef_anchors(path))

    def can_connect(self, name, origin, target):
        if origin in self.connected_files(target):
            return False
        if self.depth(target) != 1:
            return False
        introduced = self.connected_files(target)
        if any(not path.startswith('include/') for path in introduced):
            return False
        legacy_headers = ({path for path in introduced if self.uses_compat_header(path)}
                          if self.check_compat_imports else set())
        if legacy_headers:
            consumers = set(self.consumers(origin))
            for path, homes in list(self.added_edges.items()):
                if homes and origin in self.connected_files(path):
                    consumers.update(self.consumers(path))
            for consumer in consumers:
                present = self.connected_files(consumer)
                if (legacy_headers - present
                        and not any(self.uses_compat_header(path) for path in present)
                        and any(self.defines_compat_type(path) for path in present)):
                    return False
        for consumer in self.consumers(origin):
            present = self.connected_files(consumer)
            new = introduced - present
            exposed = defaultdict(set)
            for path in new:
                for symbol, entries in self.surface(path).items():
                    exposed[symbol].update(entries)
            if self.kind in ('data', 'records', 'prototype-redundant'):
                for symbol in self.calls(consumer) & exposed.keys():
                    if any(e[0] == 'function' for e in exposed[symbol]) and not any(
                            symbol in self.surface(path) for path in present):
                        return False
            for path in present:
                surface = self.surface(path)
                for symbol in surface.keys() & exposed.keys():
                    entries = surface[symbol]
                    if path == origin and (symbol == name or all(
                            e[0] == 'record' and e[2] == name for e in entries)):
                        continue
                    if entries != exposed[symbol] or any(
                            e[0] not in ('function', 'object', 'macro') for e in entries):
                        return False
        return True

    def include_replacement(self, name, site, home):
        lead = self.leads.get(name)
        hinted = lead and lead[0] == home.path and site.path in lead[1]
        if site.block or site.path == home.path or not (hinted or self.connect):
            return None
        if self.inline_member(site.path, site.start) is None and home.path in self.corpus.closure(site.path):
            return None
        if not self.can_connect(name, site.path, home.path):
            return None
        self.added_edges[site.path].add(home.path)
        return self.include_line(home.path)

    @staticmethod
    def include_line(path):
        return '#include "' + plan.include_token(path) + '"'

    def connect_definition(self, name, sites, defs):
        if len(defs) != 1 or defs[0].key is None:
            return
        definition = defs[0]
        if any(s.key != definition.key for s in sites):
            self.open.append((name, definition.path, 'definition or declaration signature differs'))
            return
        home = self.choose_home(name, sites, defs)
        if not home:
            if name in self.publish and not any(site.header for site in sites):
                if not self.publish_prototype(name, definition, sites):
                    self.open.append((name, definition.path, 'owning header or declaration types are unavailable'))
            return
        if self.sees(definition.path, definition.start, home):
            return
        projected = self.inline_member(definition.path, definition.start) is not None
        # Keep existing ordering if the header is already included later or conditionally.
        if not projected and home.path in self.connected_files(definition.path):
            self.open.append((name, definition.path, 'existing include is late or conditional'))
            return
        at = (self.prototype_include_prefix(definition.path) if projected else
              self.corpus.text(definition.path).rfind('\n', 0, definition.start) + 1)
        if (definition.depth or at is None or at > definition.start or
                not self.can_connect(name, definition.path, home.path)):
            self.open.append((name, definition.path, 'header would introduce a conflicting binding'))
            return
        self.added_edges[definition.path].add(home.path)
        self.additions[definition.path].append((at, name, home.path, self.include_line(home.path)))

    def pinned_data_imports(self):
        manifest = self.corpus.root / 'config/overlays/modules.json'
        modules = json.loads(manifest.read_text())['modules'] if manifest.is_file() else []
        pinned = {entry['source_symbol'] for module in modules for entry in module.get('owned_data', ())
                  if entry['kind'] == 'imported_retail_text'}
        coverage = self.corpus.root / 'ledger/coverage_regions.jsonl'
        if coverage.is_file():
            with coverage.open() as source:
                rows = (json.loads(line) for line in source if line.strip() and not line.startswith('#'))
                pinned.update(row['symbol'] for row in rows if row.get('category') == 'imported_retail_text')
        return pinned

    def collect(self, exclude):
        if self.kind == 'prototype-redundant':
            self.redundant_prototypes(exclude)
            return
        if self.kind == 'prototype-visible-copies':
            self.visible_prototype_copies(exclude)
            return
        names = self.declarations.keys() | self.publish
        ordered = sorted(names, key=lambda n: (-len(self.declarations[n]), n))
        pinned = self.pinned_data_imports() if self.kind == 'data' else set()
        for name in ordered:
            sites = self.declarations[name]
            defs = self.definitions.get(name, [])
            if self.kind == 'prototype-visibility':
                if name not in exclude:
                    self.connect_definition(name, sites, defs)
                continue
            if self.kind == 'prototype-unprototyped':
                relevant = any(s.key is None for s in sites)
            else:
                relevant = len(sites) > 1
            if self.kind == 'data' and self.connect:
                relevant = relevant or any(not s.header for s in sites)
            if not relevant:
                continue
            if name in pinned:
                self.open.append((name, sites[0].path, 'extern is pinned to a checked import source or header'))
                continue
            if name in exclude:
                self.open.append((name, sites[0].path, 'excluded after proof or review'))
                continue
            extent = self.existing_array_extent(name, sites, defs)
            if self.kind.startswith('prototype'):
                problem = self.prototype_problem(name, sites, defs)
            else:
                problem = self.record_or_data_problem(sites, defs)
            if problem and extent is None:
                self.open.append((name, sites[0].path, problem))
                continue
            if self.kind == 'prototype-unprototyped':
                replacement = self.prototype_text(defs[0])
                if has_volatile(replacement):
                    self.open.append((name, defs[0].path, 'explicit qualification requires owner review'))
                    continue
                if any(GENERATED.fullmatch(token) for token in cscan.IDENT.findall(replacement)):
                    self.open.append((name, defs[0].path, 'definition exposes a generated layout type'))
                    continue
                for site in sites:
                    if site.key is None:
                        self.edits.append(Edit(name, site, site.path, replacement))
                continue
            homes = [site for site in sites if extent is None or site.key == extent]
            home = self.choose_home(name, homes, defs)
            if home is not None and self.homes and home.path not in self.homes:
                self.open.append((name, sites[0].path, 'owning header outside the selected proof scope'))
                continue
            if home is None and self.kind == 'records' and self.connect:
                if self.publish_record(name, sites):
                    continue
            if home is None:
                reason = ('no eligible home in the selected proof scope' if self.homes
                          else 'no existing header with an unconditional declaration')
                if self.kind == 'data' and self.connect:
                    reason = self.publish_data(name, sites, defs)
                    if reason is None:
                        continue
                self.open.append((name, sites[0].path, reason))
                continue
            for site in sites:
                if site == home:
                    continue
                if not self.editable(site):
                    self.open.append((name, site.path, 'conditional, annotated or compound declaration'))
                    continue
                if self.sees(site.path, site.start, home):
                    replacement = ''
                else:
                    replacement = self.include_replacement(name, site, home)
                if replacement is None:
                    self.open.append((name, site.path, 'home not visible at declaration'))
                    continue
                self.edits.append(Edit(name, site, home.path, replacement))
        self.prune_includes()
        if self.kind == 'prototype-unprototyped':
            self.screen_promotions()

    def visible_prototype_copies(self, exclude):
        """Drop individual copies while leaving uncovered declarations in place."""
        floors = self.blocking_prototype_sites()
        for name, sites in sorted(self.declarations.items()):
            if len(sites) < 2 or name in exclude:
                continue
            if any((name, site.path) in self.static_sites for site in sites):
                self.open.append((name, sites[0].path, 'static declaration shares the name'))
                continue
            home = self.choose_home(name, sites, self.definitions[name])
            if home is None:
                self.open.append((name, sites[0].path, 'no existing header with an unconditional prototype'))
                continue
            for site in sites:
                if site == home:
                    continue
                if site.key != home.key:
                    reason = 'prototype differs from the retained declaration'
                elif (name, site.path) in floors or not self.editable(site):
                    reason = 'declaration has a protected anchor'
                elif not self.sees(site.path, site.start, home):
                    reason = 'retained prototype is not already visible'
                else:
                    self.edits.append(Edit(name, site, home.path, ''))
                    continue
                self.open.append((name, site.path, reason))

    def redundant_prototypes(self, exclude):
        """Remove equivalent copies while preserving explicit visibility at each use."""
        homes = {}
        copies = {}
        declarations = defaultdict(lambda: defaultdict(list))
        floors = self.blocking_prototype_sites()
        for name, sites in sorted(self.declarations.items()):
            if len(sites) < 2 or name in exclude:
                continue
            defs = self.definitions.get(name, [])
            problem = self.prototype_problem(name, sites, defs)
            if problem or len(defs) != 1:
                self.open.append((name, sites[0].path, problem or 'no single linked definition'))
                continue
            definition = defs[0]
            home = self.choose_home(name, sites, defs)
            if not home or (not self.connect and not self.sees(definition.path, definition.start, home)):
                self.open.append((name, definition.path, 'retained header is unavailable at the definition'))
                continue
            duplicates = [site for site in sites if site != home]
            protected = [site for site in duplicates
                         if not self.editable(site) or (name, site.path) in floors]
            if protected:
                self.open.extend((name, site.path, 'declaration has a protected anchor') for site in protected)
                continue
            homes[name] = home
            copies[name] = duplicates
            for site in sites:
                declarations[site.path][name].append((site.start, site.end))
        if not homes:
            return

        uncovered = defaultdict(dict)
        for name, path, at in self.references(homes, declarations):
            if not self.sees(path, at, homes[name]):
                member = self.inline_member(path, at)
                key = path, member
                uncovered[name][key] = min(at, uncovered[name].get(key, at))
        for name, sites in copies.items():
            if self.connect_prototype_users(name, homes[name], sites, uncovered[name]):
                self.edits.extend(Edit(name, site, homes[name].path, '') for site in sites)

    def references(self, names, declarations):
        """Yield uses outside the supplied declaration spans, including preprocessor uses."""
        names = set(names)
        for path in self.source_paths:
            scan = self.corpus.scan(path)
            spans = declarations.get(path, {})
            for hit in cscan.IDENT.finditer(scan.masked):
                if hit[0] in names and not any(a <= hit.start() < b for a, b in spans.get(hit[0], ())):
                    yield hit[0], path, hit.start()
            for directive in scan.directives:
                if directive.kind not in ('include', 'include_next', 'import'):
                    for name in cscan.IDENT.findall(cscan.mask(directive.arg)):
                        if name in names:
                            yield name, path, directive.start

    def connect_prototype_users(self, name, home, copies, uncovered):
        pending = {}
        for (path, _), at in uncovered.items():
            if not self.connect or not path.endswith('.c'):
                self.open.append((name, path, 'reference lacks the retained prototype'))
                return False
            if not any(self.sees(path, at, site) for site in copies):
                self.open.append((name, path, 'reference has no visible equivalent declaration'))
                return False
            pending[path] = min(at, pending.get(path, at))

        connections = []
        for path, at in sorted(pending.items()):
            prefix = self.prototype_include_prefix(path)
            if prefix is None or prefix > at:
                self.open.append((name, path, 'no safe include prefix before the reference'))
                return False
            if home.path in self.added_edges[path]:
                continue
            if (home.path in self.corpus.closure(path) or
                    not self.can_connect(name, path, home.path)):
                self.open.append((name, path, 'owning header cannot be introduced safely'))
                return False
            connections.append((path, prefix))
        for path, at in connections:
            self.added_edges[path].add(home.path)
            self.additions[path].append((at, name, home.path, self.include_line(home.path)))
        return True

    @cache
    def prototype_include_prefix(self, path):
        scan = self.corpus.scan(path)
        first_item = scan.items[0].start if scan.items else len(scan.text)
        members = self.inline_members().get(path, ())
        first_member = min((start for start, _ in members), default=None)
        for directive in reversed(scan.directives):
            if (directive.kind == 'include' and directive.depth == 0 and directive.end <= first_item
                    and (first_member is None or
                         len(scan.text[:directive.start].encode('utf-8', 'surrogateescape')) < first_member)):
                if first_member is None or len(scan.text[:directive.end].encode(
                        'utf-8', 'surrogateescape')) < first_member:
                    return directive.end
                # Keep the insertion strictly inside the shared prefix. A line
                # inserted at the boundary can become part of the first member.
                return directive.start
        # All production members receive the owner's prefix, including when it was empty.
        # If the prefix has other directives, their ordering needs separate review.
        return 0 if not scan.directives or first_member == 0 else None

    def screen_promotions(self):
        arities = {}
        blocked = set()
        floors = self.blocking_prototype_sites()
        for edit in self.edits:
            if (edit.symbol, edit.site.path) in floors:
                self.open.append((edit.symbol, edit.site.path, 'declaration is cited by an open prototype floor'))
                blocked.add(edit.symbol)
            missing = missing_declaration_types(edit.replacement, self.visible_typedefs(edit.site.path, edit.site.start))
            if missing:
                self.open.append((edit.symbol, edit.site.path, 'types unavailable at declaration: ' + ', '.join(sorted(missing))))
                blocked.add(edit.symbol)
            params = cscan.scan(edit.replacement).items[0].decls[0].params
            if params and ['...'] not in params:
                arities[edit.symbol] = len(model.proto_params(params))
        risks = promotion_call_risks(self.corpus, arities)
        blocked.update(name for name, _, _ in risks)
        self.open.extend(risks)
        self.edits = [edit for edit in self.edits if edit.symbol not in blocked]

    def blocking_prototype_sites(self):
        floors = self.corpus.root / 'ledger/prototype_floors.jsonl'
        if not floors.is_file():
            return set()
        with floors.open() as source:
            rows = (json.loads(line) for line in source if line.strip())
            return {(row['name'], site['path']) for row in rows if row.get('status') != 'resolved'
                    for site in row.get('blocking', ()) if 'path' in site}

    @cache
    def region_model(self):
        return decl_agreement.RegionModel.load(self.corpus.root)

    @cache
    def address_index(self):
        functions, _, _ = model.collect(self.corpus, self.type_index())
        return AddressIndex(self.corpus, functions)

    @cache
    def type_index(self):
        return model.TypeIndex(self.corpus)

    @cache
    def common_types(self):
        if 'include/common.h' not in self.corpus.h_files:
            return set()
        paths = self.corpus.closure('include/common.h')
        return {name for path in paths for name in model.file_typedefs(self.corpus, path)}

    def prototype_text(self, definition):
        scan = self.corpus.scan(definition.path)
        item = next(i for i in scan.items if i.start == definition.start)
        text = model.proto_text_from(scan.masked[item.start:item.body[0]])
        return re.sub(r'\bregister\s+', '', text) + ';'

    def publish_prototype(self, name, definition, sites):
        lead = self.leads.get(name)
        if lead and not {definition.path, *(site.path for site in sites)} <= lead[1]:
            return False
        home = lead[0] if lead else plan.header_for(definition.path)
        if home not in self.corpus.h_files or self.depth(home) != 1 or definition.depth:
            return False
        floors = self.blocking_prototype_sites()
        if any(not self.editable(site) or (name, site.path) in floors for site in sites):
            return False
        prototype = self.prototype_text(definition)
        if has_volatile(prototype):
            return False
        scan = self.corpus.scan(definition.path)
        item = next(i for i in scan.items if i.start == definition.start)
        decl = item.decls[0]
        types = [item.spec]
        for tokens in decl.params:
            spec, _, _, complex_, ellipsis = model.param_parts(tokens)
            if complex_ or ellipsis:
                return False
            types.append(spec)
        tokens = {token for spec in types for token in spec}
        allowed = cscan.BASE_TYPES | cscan.QUALIFIERS | self.common_types()
        required = tokens - allowed
        home_scan = self.corpus.scan(home)
        at = home_scan.directives[-1].start
        if required and (not lead or not all(
                self.shared_typedef_visible(token, sites + [definition], home, at) for token in required)):
            return False
        if tokens & self.common_types() and \
                'include/common.h' not in self.connected_files(home):
            return False
        if any(name in self.surface(path) for path in self.connected_files(home)):
            return False
        edges = {}
        for path, start in [(definition.path, definition.start)] + [(s.path, s.start) for s in sites]:
            if not self.reaches(path, home, start):
                prefix = self.prototype_include_prefix(path)
                if prefix is None or prefix > start or not self.can_connect(name, path, home):
                    return False
                edges[path] = prefix
        self.additions[home].append((at, name, home, prototype))
        self.edits.extend(Edit(name, site, home, '') for site in sites)
        for path, prefix in sorted(edges.items()):
            self.additions[path].append((prefix, name, home, self.include_line(home)))
            self.added_edges[path].add(home)
        return True

    @cache
    def typedef_owners(self):
        """Find typedefs with one unconditional header definition and no macro of that name."""
        owners = defaultdict(list)
        macros = set()
        for path in self.source_paths:
            scan = self.corpus.scan(path)
            for item in scan.items:
                if 'typedef' in item.storage:
                    for decl in item.decls:
                        if decl.name:
                            owners[decl.name].append((path, item.end, item.cond_depth))
            for directive in scan.directives:
                if directive.kind == 'define':
                    match = cscan.IDENT.match(directive.arg)
                    if match:
                        macros.add(match[0])
        return {name: (path, end) for name, entries in owners.items()
                if len(entries) == 1 and name not in macros and not GENERATED.fullmatch(name)
                for path, end, depth in entries if path.startswith('include/') and depth == self.depth(path)}

    def shared_typedef_visible(self, name, sites, target, at):
        definition = self.typedef_owners().get(name)
        if definition is None:
            return False
        header, end = definition
        if target == header:
            if end > at:
                return False
        elif not self.reaches(target, header, at):
            return False
        return all(not site.block and (end <= site.start if site.path == header else
                                       self.reaches(site.path, header, site.start)) for site in sites)

    def publish_data(self, name, sites, defs):
        """Publish an extern or explain which condition prevents publication."""
        if any(site.header or not self.editable(site) for site in sites):
            return 'extern site is conditional, annotated or already in a header'
        # Only straightforward objects with types already visible to the home.
        # In particular, never export a C-local record or an image-local bound.
        spec, suffix, prefix = sites[0].key
        allowed = cscan.BASE_TYPES | cscan.QUALIFIERS | self.common_types()
        required = set(spec) - allowed
        if required and (not self.shared_data_types or len(required) != 1):
            return 'extern uses types outside the publication policy'
        if not LITERAL_ARRAY_EXTENTS.fullmatch(suffix):
            return 'extern array extent is not a literal'
        if any(token != '*' for token in prefix):
            return 'extern has a nontrivial declarator'
        containers = {model.container_of(s.path) for s in sites + defs}
        if len(containers) != 1:
            return 'extern family spans several containers'
        container = next(iter(containers))
        address = decl_agreement.name_address(name)
        if address is not None:
            regions = self.one_region(name, address, sites + defs)
            if regions is None:
                return 'address lacks a single verified data placement'
        else:
            regions = None
        lead = self.leads.get(name)
        if lead and set(s.path for s in sites) <= lead[1]:
            target = lead[0]
        elif len(defs) == 1:
            target = plan.header_for(defs[0].path)
        elif regions is None or all(r[0] in ('program', 'resident', 'slus') for r in regions):
            target = f'include/{container}/data.h'
        else:
            owners = {plan.header_for(site.path) for site in sites}
            if len(owners) != 1:
                return 'extern family spans several owning folders'
            target = next(iter(owners))
        if self.homes and target not in self.homes:
            return 'no eligible home in the selected proof scope'
        if target not in self.corpus.h_files or self.depth(target) != 1:
            return 'owning header is absent or not guarded'
        if 'include/common.h' not in self.connected_files(target):
            return 'owning header does not include common types'
        at = self.corpus.scan(target).directives[-1].start
        if any(not self.shared_typedef_visible(word, sites + defs, target, at) for word in required):
            return 'shared typedef lacks one visible definition at each declaration and its home'
        if regions is not None:
            model_ = self.region_model()
            users = (p for p in self.consumers(target) if p.endswith('.c') and model_.uses(p, name))
            if any(tuple(model_.regions(p, address)) != regions for p in users):
                return 'owning header has a user in another data placement'
        for consumer in self.consumers(target):
            if any(s.path == consumer for s in sites + defs):
                continue
            if name in self.surface(consumer):
                return 'owning header has a consumer with a conflicting binding'
        if not self.move_to_header(name, sites, target):
            return 'cannot preserve visibility at each extern anchor'
        return None

    def publish_record(self, name, sites):
        paths = {site.path for site in sites}
        if any(not path.endswith('.c') for path in paths):
            return False
        lead = self.leads.get(name)
        if lead:
            target, confirmed = lead
            if paths != confirmed:
                return False
        else:
            owners = {plan.header_for(path) for path in paths}
            if len(owners) != 1:
                return False
            target = next(iter(owners))
        if target not in self.corpus.h_files or self.depth(target) != 1:
            return False
        _, _, tokens = sites[0].key
        allowed = cscan.BASE_TYPES | cscan.QUALIFIERS
        if 'include/common.h' in self.connected_files(target):
            allowed |= self.common_types()
        if any(not set(member.spec) <= allowed or member.has_body_braces
               or any(re.search(r'\b[A-Za-z_]\w*', decl.suffix) for decl in member.decls)
               for member in cscan.scan(' '.join(tokens)).items):
            return False
        return self.move_to_header(name, sites, target)

    def move_to_header(self, name, sites, target, publication=None):
        if publication is None:
            publication = sites[0].text
        if has_volatile(publication):
            return False
        replacements = []
        for site in sites:
            if not self.editable(site):
                return False
            replacement = ''
            if not self.reaches(site.path, target, site.start):
                if site.block or not self.can_connect(name, site.path, target):
                    return False
                replacement = self.include_line(target)
            replacements.append((site, replacement))
        if publication:
            scan = self.corpus.scan(target)
            self.additions[target].append((scan.directives[-1].start, name, target, publication))
        for site, replacement in replacements:
            if replacement:
                self.added_edges[site.path].add(target)
            self.edits.append(Edit(name, site, target, replacement))
        return True

    def relocate_data(self, assignments):
        """Replay reviewed whole extern families, keeping a witnessed complete declaration."""
        families = defaultdict(list)
        for row in assignments:
            families[row['symbol']].append(row)
        pinned = self.pinned_data_imports()
        for name, rows in sorted(families.items()):
            reason = ('extern is pinned to a checked import source or header' if name in pinned
                      else self.relocate_data_family(name, rows))
            if reason:
                self.open.append((name, rows[0]['file'], reason))
        self.prune_includes()

    def relocate_data_family(self, name, rows):
        target = rows[0]['home']
        if (any(row['home'] != target for row in rows) or target not in self.corpus.h_files
                or self.depth(target) != 1):
            return 'expected one existing guarded feature header'
        sites = self.declarations.get(name, [])
        former = [site for site in sites if site.path != target]
        retained = [site for site in sites if site.path == target]
        review = [(row['file'], normalize(row['declaration'])) for row in rows]
        expected = Counter((path, text) for path, text in review if path != target)
        current = Counter((site.path, normalize(site.text)) for site in former)
        witnessed = {text for _, text in review}
        complete = {text for text in witnessed if re.search(r'\[ [1-9][0-9]* \] ;$', text)}
        chosen = {normalize(row['publish']) for row in rows if row.get('publish')}
        if len(chosen) > 1 or not chosen <= witnessed:
            return 'expected one publication spelling from the reviewed declarations'
        if (current - expected or len(retained) > 1 or not sites
                or (not retained and current != expected)
                or any(normalize(site.text) not in (chosen or complete or witnessed) for site in retained)):
            return 'extern anchors changed since review'
        defs = self.definitions.get(name, [])
        extent = self.existing_array_extent(name, sites, defs)
        if self.record_or_data_problem(sites, defs) and extent is None:
            return 'declaration shape, type, extent or record body differs'
        if chosen:
            seed = next((site for site in sites if normalize(site.text) in chosen), None)
            if seed is None:
                return 'reviewed publication spelling is missing'
        else:
            seed = next(site for site in sites if extent is None or site.key == extent)
        if retained and retained[0].key != seed.key:
            return 'home already has an incomplete declaration'
        if not former:
            return ''
        at = self.corpus.scan(target).directives[-1].start
        spec, suffix, prefix = seed.key
        allowed = cscan.BASE_TYPES | cscan.QUALIFIERS | self.visible_typedefs(target, at)
        dependency = {row.get('dependency') or '' for row in rows}
        if len(dependency) != 1:
            return 'expected one reviewed type header'
        dependency = dependency.pop()
        connect = bool(dependency) and dependency not in self.connected_files(target)
        if dependency:
            # The reviewed header that defines the object's type; the home includes it.
            if dependency not in self.corpus.h_files or self.depth(dependency) != 1:
                return 'reviewed type header is not a guarded header'
            if connect and not self.can_connect(name, target, dependency):
                return 'reviewed type header would introduce a conflicting binding'
            allowed = allowed | {type_name for path in self.connected_files(dependency)
                                 for _, type_name in self.typedef_anchors(path)}
        if (set(spec) - allowed or has_volatile(seed.text) or not self.editable(seed)
                or any(token != '*' for token in prefix)
                or not LITERAL_ARRAY_EXTENTS.fullmatch(suffix)):
            return 'extern type or declaration is unavailable in the selected header'
        if connect:
            self.added_edges[target].add(dependency)
        mark = len(self.additions.get(target, ()))
        if not self.move_to_header(name, former, target, '' if retained else seed.text):
            if connect:
                self.added_edges[target].discard(dependency)
            return 'cannot preserve visibility at each extern anchor'
        if connect:
            self.additions[target].insert(mark, (at, name, target, self.include_line(dependency)))
        return ''

    def one_region(self, name, address, sites):
        regions = self.region_model()
        if regions is None:
            return None
        bound = {tuple(regions.regions(site.path, address)) for site in sites}
        if len(bound) != 1:
            return None
        region = next(iter(bound))
        if len(region) != 1 or region[0][0] == 'unplaced':
            return None
        if any(self.address_index().targets(site.path, name) for site in sites):
            return None
        return region

    def relocate_records(self, assignments):
        for row in assignments:
            name, origin, home, dependency = (row[k] for k in ('symbol', 'file', 'home', 'dependency'))
            sites = self.declarations.get(name, [])
            if not home:
                self.retire_unused_record(name, origin, sites)
                continue
            if len(sites) == 1 and sites[0].path == home:
                continue
            if len(sites) != 1 or sites[0].path != origin or home not in self.corpus.h_files:
                raise ValueError(f'{name}: expected one definition in {origin}')
            site = sites[0]
            if site.depth != self.depth(origin) or self.depth(home) != 1 or not self.reaches(origin, home, site.start):
                raise ValueError(f'{name}: the home must already be visible at the old definition')
            scan = self.corpus.scan(origin)
            before = scan.text[:site.start]
            comment = re.search(r'/\*(?:(?!\*/).)*\*/[ \t]*\n[ \t]*$', before, re.S)
            if comment and not scan.masked[comment.start():site.start].strip():
                site = replace(site, start=comment.start(), text=scan.text[comment.start():site.end])
            at = self.corpus.scan(home).directives[-1].start
            if dependency and dependency not in self.connected_files(home):
                if dependency not in self.corpus.h_files or not self.can_connect(name, home, dependency):
                    raise ValueError(f'{name}: required header would introduce a conflicting binding')
                self.added_edges[home].add(dependency)
                self.additions[home].append((at, name, home, self.include_line(dependency)))
            self.additions[home].append((at, name, home, site.text))
            self.edits.append(Edit(name, site, home, ''))
        assigned = {row['symbol'] for row in assignments}
        self.open = [row for row in self.open if row[0] not in assigned]
        self.prune_includes()

    def retire_unused_record(self, name, origin, sites):
        if not sites:
            return
        if (not any(site.path == origin for site in sites) or len({site.key for site in sites}) != 1
                or any(not self.editable(site) for site in sites)):
            raise ValueError(f'{name}: unused record definitions changed')
        spellings = {word for word in sites[0].key[:2] if word}
        pattern = re.compile(r'\b(?:' + '|'.join(map(re.escape, sorted(spellings))) + r')\b')
        spans = defaultdict(list)
        for site in sites:
            spans[site.path].append((site.start, site.end))
        for path in self.source_paths:
            scan = self.corpus.scan(path)
            if any(not any(start <= hit.start() < end for start, end in spans[path])
                   for hit in pattern.finditer(scan.masked)) or any(
                    pattern.search(directive.arg) for directive in scan.directives):
                raise ValueError(f'{name}: still referenced in {path}')
        self.edits.extend(Edit(name, site, '', '') for site in sites)

    def prune_includes(self):
        """Emit one include per compilation unit and home."""
        first = set()
        edits = []
        for edit in sorted(self.edits, key=lambda e: (e.site.path, e.site.start)):
            replacement = edit.replacement
            if replacement.startswith('#include '):
                key = edit.site.path, self.inline_member(edit.site.path, edit.site.start), edit.home
                if key in first:
                    replacement = ''
                first.add(key)
            edits.append(Edit(edit.symbol, edit.site, edit.home, replacement))
        self.edits = edits

    def render(self):
        by_path = defaultdict(list)
        for edit in self.edits:
            by_path[edit.site.path].append(edit)
        new = {}
        for path in sorted(by_path.keys() | self.additions.keys()):
            original = self.corpus.text(path)
            changes = []
            for edit in by_path[path]:
                start, end = edit.site.start, edit.site.end
                if not edit.replacement:
                    start = original.rfind('\n', 0, start) + 1
                    newline = original.find('\n', end)
                    end = len(original) if newline < 0 else newline + 1
                elif self.allow_extern_marker and edit.replacement.startswith('#include '):
                    newline = original.find('\n', end)
                    stop = len(original) if newline < 0 else newline
                    if original[end:stop].strip() == '/* extern */':
                        end = stop
                changes.append((start, end, edit.replacement))
            additions = defaultdict(dict)
            for start, _, home, line in self.additions[path]:
                additions[home].setdefault(line, start)
            insertions = defaultdict(dict)
            for home in additions:
                for line, start in additions[home].items():
                    insertions[start][line] = None
            for start, lines in insertions.items():
                changes.append((start, start, ''.join(line + '\n' for line in lines) + '\n'))
            text = original
            for start, end, replacement in sorted(changes, reverse=True):
                text = text[:start] + replacement + text[end:]
            new[path] = text
        return new


RECORD_BODY = re.compile(
    r'\s*(?P<typedef>typedef\s+)?struct\s*(?P<tag>[A-Za-z_]\w*)?\s*\{(?P<body>.*)\}'
    r'\s*(?P<alias>[A-Za-z_]\w*)?\s*;', re.S)


def record_body(scan, item):
    if not item.has_body_braces or item.kind == 'def':
        return None
    match = RECORD_BODY.fullmatch(scan.masked[item.start:item.end])
    if not match:
        return None
    typedef, tag, body, alias = match.groups()
    if bool(typedef) != bool(alias) or not (alias or tag):
        return None
    return alias or tag, (tag, alias, tuple(cscan.tokens(body)))


def data_key(item, decl):
    if len(item.decls) != 1 or item.has_body_braces:
        return None
    return tuple(item.spec), normalize(decl.suffix), declarator_prefix(decl)


def projected_data_prefixes(root, assignments):
    """Relocate reviewed member includes to their shared projection prefix."""
    selected = defaultdict(set)
    for row in assignments:
        file = Path(row['file'])
        if not file.is_relative_to('src') or '..' in file.parts or file.suffix != '.c':
            raise ValueError(f'{file}: expected a source path')
        selected[file.as_posix()].add((row['member'], row['home']))
    ledger = defaultdict(dict)
    with (root / refresh_layout_inline.LEDGER).open() as source:
        for line in source:
            row = json.loads(line)
            if row['tu_new'] in selected:
                members = ledger[row['tu_new']]
                if row['member_id'] in members:
                    raise ValueError(f"{row['tu_new']}: duplicate member {row['member_id']}")
                members[row['member_id']] = row

    changed, moves = {}, []
    for file, targets in sorted(selected.items()):
        source = root / file
        data = source.read_bytes()
        members = ledger[file]
        if not members or any(not refresh_layout_inline.verifies(row, data)
                              or not refresh_layout_inline.line_starts_ok(row, data)
                              for row in members.values()):
            raise ValueError(f'{file}: missing or stale member extents')
        first = min(row['offset'] for row in members.values())
        prefix = data[:first]
        anchor = re.search(rb'^#include ', prefix, re.M)
        if not anchor or any(not refresh_layout_inline.INCLUDE.match(line)
                             for line in prefix.splitlines()
                             if re.match(rb'^[ \t]*#', line)):
            raise ValueError(f'{file}: owner prefix needs an unconditional include anchor')
        insertions, drops = set(), []
        for member, home in sorted(targets):
            if member not in members:
                raise ValueError(f'{file}: unknown member {member}')
            token = Path(home)
            if (not token.is_relative_to('include') or '..' in token.parts
                    or token.suffix != '.h' or not (root / token).is_file()
                    or (source.parent / token.relative_to('include')).exists()):
                raise ValueError(f'{file}: invalid projected include {home}')
            include = (Sweep.include_line(home) + '\n').encode()
            present = include in prefix.splitlines(keepends=True)
            row = members[member]
            start, end = row['offset'], row['offset'] + row['inlined_bytes']
            piece = data[start:end].decode('utf-8', 'surrogateescape')
            quoted_token = f'"{token.relative_to("include")}"'
            includes = [directive for directive in cscan.scan(piece).directives
                        if directive.kind == 'include' and directive.arg == quoted_token]
            if not includes and present:
                continue
            if len(includes) != 1 or includes[0].depth:
                raise ValueError(f'{file}: expected one unconditional include of {home} in {member}')
            offset = start + len(piece[:includes[0].start].encode('utf-8', 'surrogateescape'))
            if not data.startswith(include, offset):
                raise ValueError(f'{file}: include of {home} changed spelling in {member}')
            drops.append((offset, offset + len(include)))
            if not present:
                insertions.add(include)
            moves.append(('data-prefix', member, file, home, include.decode().rstrip(),
                          'owner prefix'))
        if drops:
            for start, end in sorted(drops, reverse=True):
                data = data[:start] + data[end:]
            at = anchor.start()
            changed[file] = (data[:at] + b''.join(sorted(insertions)) + data[at:]).decode(
                'utf-8', 'surrogateescape')
    return changed, moves


def read_leads(paths):
    result = {}
    for path in paths:
        with path.open(newline='') as src:
            for row in csv.DictReader(src, delimiter='\t'):
                name, home = row['symbol'], row['home']
                if name not in result:
                    result[name] = home, set()
                current, origins = result[name]
                if current == home:
                    origins.add(row['file'])
    return result


def write_tsv(path, header, rows):
    with path.open('w', newline='') as dest:
        writer = csv.writer(dest, delimiter='\t', lineterminator='\n')
        writer.writerow(header)
        writer.writerows(rows)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('kind', choices=('prototypes', 'prototype-redundant', 'prototype-visibility',
                                         'prototype-visible-copies', 'prototype-unprototyped', 'data',
                                         'data-prefix', 'records'))
    parser.add_argument('--root', type=Path, default=Path('.'))
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--leads', type=Path, action='append', default=[])
    parser.add_argument('--exclude', type=Path, help='one symbol per line')
    parser.add_argument('--names', type=Path, help='restrict prototype-visible-copies to these symbols')
    parser.add_argument('--connect', action='store_true', help='consider additional include edges')
    parser.add_argument('--home', action='append', default=[], help='restrict the data sweep to an owning header')
    parser.add_argument('--complete-existing-arrays', action='store_true',
                        help='prefer an existing fixed extern over compatible incomplete declarations')
    parser.add_argument('--check-compat-imports', action='store_true',
                        help='screen include changes against local compatibility typedefs')
    parser.add_argument('--shared-data-types', action='store_true',
                        help='move data externs using unique shared typedefs already visible at every site')
    parser.add_argument('--publish', type=Path, help='names eligible for a first prototype in their owning header')
    parser.add_argument('--only-publish', action='store_true', help='limit visibility checks to names in --publish')
    parser.add_argument('--relocate', type=Path,
                        help='TSV of reviewed extern families, record homes, or projected includes')
    parser.add_argument('--canonical-typedefs', action='store_true', help='compare globally consistent typedefs')
    parser.add_argument('--apply', action='store_true')
    args = parser.parse_args(argv)
    exclude = set(args.exclude.read_text().split()) if args.exclude else set()
    if args.names and args.kind != 'prototype-visible-copies':
        parser.error('--names requires prototype-visible-copies')
    if args.connect and args.kind == 'prototype-visible-copies':
        parser.error('prototype-visible-copies uses existing include edges')
    if args.publish and args.kind != 'prototype-visibility':
        parser.error('--publish requires prototype-visibility')
    if args.only_publish and not args.publish:
        parser.error('--only-publish requires --publish')
    if (args.home or args.complete_existing_arrays or args.shared_data_types) and args.kind != 'data':
        parser.error('--home, --complete-existing-arrays and --shared-data-types require data')
    if args.relocate and args.kind not in ('data', 'data-prefix', 'records'):
        parser.error('--relocate requires data, data-prefix or records')
    if args.kind == 'data-prefix' and not args.relocate:
        parser.error('data-prefix requires --relocate')
    assignments = []
    if args.relocate:
        with args.relocate.open(newline='') as source:
            assignments = list(csv.DictReader(source, delimiter='\t'))
    if args.kind == 'data-prefix':
        changed, rows = projected_data_prefixes(args.root, assignments)
        open_sites = []
    else:
        publish = args.publish.read_text().split() if args.publish else ()
        sweep = Sweep(args.root, args.kind, read_leads(args.leads), args.connect, publish,
                      args.canonical_typedefs, args.home, args.complete_existing_arrays, args.check_compat_imports,
                      args.shared_data_types)
        if args.only_publish:
            exclude.update(sweep.declarations.keys() - sweep.publish)
        if args.names:
            exclude.update(sweep.declarations.keys() - set(args.names.read_text().split()))
        assignments = [row for row in assignments if row['symbol'] not in exclude]
        if args.kind == 'data' and args.relocate:
            sweep.relocate_data(assignments)
        else:
            sweep.collect(exclude | {row['symbol'] for row in assignments})
            sweep.relocate_records(assignments)
        changed = sweep.render()
        rows = [(args.kind, e.symbol, e.site.path, e.home, e.site.text, e.replacement) for e in sweep.edits]
        for rel, additions in sorted(sweep.additions.items()):
            for _, name, home, line in additions:
                rows.append((args.kind, name, rel, home, '', line))
        open_sites = sweep.open
    args.out.mkdir(parents=True, exist_ok=True)
    write_tsv(args.out / 'moves.tsv', ('class', 'symbol', 'file', 'home', 'from', 'to'), rows)
    write_tsv(args.out / 'open.tsv', ('symbol', 'file', 'reason'), sorted(set(open_sites)))
    (args.out / 'paths.txt').write_text(''.join(f'{p}\n' for p in changed))
    if args.apply:
        for path, text in changed.items():
            (args.root / path).write_bytes(text.encode('utf-8', 'surrogateescape'))
    counts = Counter(reason for _, _, reason in open_sites)
    print(f'{args.kind}: {len(rows)} edits in {len(changed)} files, '
          f'{len({row[1] for row in rows})} symbols')
    for reason, count in sorted(counts.items()):
        print(f'{count:5} {reason}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
