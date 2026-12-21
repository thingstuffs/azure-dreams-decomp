#!/usr/bin/env python3
"""Check proposed rename evidence, overlay ownership and retained declarations."""
from __future__ import annotations

import argparse
from collections import defaultdict
from difflib import SequenceMatcher
import csv
import json
from pathlib import Path
import posixpath
import re

from apply_names_data import NONCODE
from build import slus_partitions
from gate import linklist
from headers import cscan
from layout_apply import resolve_staged, scan_files
from layout_dependencies import consumer_paths
from lint import decl_agreement, evidence_values
from name_scope import Geometry, Location, NameTable, Sources, parse_scope, symbol_address


def check_evidence(old, new, evidence):
    rules = {item.split(':', 1)[0] for item in evidence_values.findings(evidence)}
    if rules:
        raise ValueError(f'{old} -> {new}: evidence quotes values ({", ".join(sorted(rules))})')


class CalleeSweep:
    """Resolve names in the placement owning the reference, then in its engine."""

    def __init__(self, root):
        self.root = root
        self.geometry = Geometry(root)
        self.sources = Sources(root, self.geometry.rows)
        self.links = linklist.load(root)
        self.views, _, self.entries, _ = self.links
        self.homes_by_name = defaultdict(set)
        self.placements_by_file = defaultdict(dict)
        self.rows_by_file = defaultdict(list)
        self.names = NameTable.read(root) if (root / 'config/names.tsv').is_file() else NameTable([])
        for rid, row in self.geometry.rows.items():
            if not row.get('source_row'):
                for name in set(row.get('defs') or ()) | {row.get('true_name'), row.get('func')}:
                    if name:
                        self.homes_by_name[name].add(rid)
            if row.get('foff') is not None:
                for file in self.sources.paths_of(self.geometry.home(rid)['id']):
                    self.rows_by_file[file].append(row)
        for entry in self.entries.values():
            if linklist.is_load_view(entry['image'], self.views[entry['image']]['vma']):
                for source in self.sources.paths_of(entry['home']) | {entry['tu']}:
                    self.placements_by_file[source][entry['row']] = entry

    def expected(self, address, old, new, evidence, scope, identity):
        if scope:
            return {self.geometry.normalise(loc) for loc in parse_scope(scope)}
        configured = {self.geometry.normalise(loc)
                      for row in self.names.by_addr[address] if row.old == old and row.new == new
                      for loc in row.scope}
        if configured:
            return configured
        if old.startswith('D_'):
            # The evidence file supplies context for data with no defining row.
            file = re.search(r'(?:^|\s)(src/[\w./-]+\.c)\b', evidence)
            if not file:
                return set()
            literal = list(self.targets(file[1], address, rebind=False))
            candidates = {location for _, location in literal if location}
            if len(candidates) > 1:
                # The evidence file is placed in several images at one load address, each reading its own copy:
                # the object is each copy only when every placement binds the address (as its link entry
                # rebinds it) to exactly one location inside its image.
                bound = defaultdict(set)
                for view, location in self.targets(file[1], address):
                    bound[view].add(location)
                if all(len(found) == 1 and None not in found for found in bound.values()):
                    return {location for found in bound.values() for location in found}
                return set()
            if len(candidates) != 1:
                return set()
            # A placement whose view does not hold the literal address is a copy of the evidence file linked
            # elsewhere (a monster bank): its rebound address holds the copy of the same object.
            copies = {view for view, location in literal if location is None} - {view for view, location in literal
                                                                                 if location}
            return candidates | {location for view, location in self.targets(file[1], address)
                                 if location and view in copies}
        rows = {identity} if identity else self.homes_by_name[old] | self.homes_by_name[new]
        return {self.geometry.normalise(location) for row in rows if row in self.geometry.rows
                and (location := self.geometry.location_of(row, address)) is not None}

    def targets(self, file, address, *, rebind=True):
        registered = self.placements_by_file[file]
        placements = [(entry['image'], linklist._binding(self.links, entry, address) if rebind else address)
                      for entry in registered.values()]
        for row in self.rows_by_file[file]:
            if row['id'] not in registered:
                placements.extend((view, address) for view in
                                  linklist.caller_images(self.links, row['container'], row['foff']))
        for name, target in placements:
            view = self.views[name]
            engine = self.views.get(f'{view["container"]}/engine')
            for candidate in (view, engine):
                if candidate and candidate['vma'] <= target < candidate['vma'] + candidate['size']:
                    loc = Location(candidate['container'], candidate['foff'] + target - candidate['vma'])
                    yield name, self.geometry.normalise(loc)
                    break
            else:
                yield name, None

    def reader_home(self, source, address):
        """One physical reader copied inside its own image. Only its literal home identifies
        the data symbol. Rebindings are valid only within that same image and same family."""
        entries = self.placements_by_file[source]
        homes = {e['home'] for e in entries.values()}
        views = {e['image'] for e in entries.values()}
        if (len(homes) != 1 or len(views) != 1 or len(entries) < 2 or not homes <= entries.keys()
                or any(row['id'] not in entries for row in self.rows_by_file[source])):
            raise ValueError('need one fully registered reader family in one image: ' + source)
        image = self.views[next(iter(views))]
        def location(target):
            if not image['vma'] <= target < image['vma'] + image['size']:
                raise ValueError('reader target outside its image: ' + source)
            loc = Location(image['container'], image['foff'] + target - image['vma'])
            if self.geometry.in_placement(loc):
                raise ValueError('reader target inside a code copy: ' + source)
            return loc
        home = location(address)
        targets = {location(linklist._binding(self.links, e, address)) for e in entries.values()}
        if home not in targets or len(targets) < 2:
            raise ValueError('need a home reference and a rebound copy: ' + source)
        return home, targets

    def reviewed_region(self, source, address, consumers):
        """A non-production view can identify data only within its own load region.

        Require a single physical reader, no placed copies and one raw location
        in every enclosing image. A smaller link slice of a complete registered
        image with the same load delta is the same placement. Normalising a copy
        would hide an alternative binding. Check the other header consumers
        against both the region ledger and the usual production views.
        """
        rows = self.rows_by_file[source]
        if not rows or any(self.targets(source, address)):
            raise ValueError('region needs a reader outside production views: ' + source)
        locations = set()
        for row in rows:
            images = self.geometry.images.with_foff(row['container'], row['foff'])
            base = self.geometry.base_of(row)
            if not images or row.get('source_row') or not row.get('size') or base is None:
                raise ValueError('missing or copied region reader: ' + source)
            for image in images:
                if image.delta != base - row['foff'] or not image.has_foff(row['foff'] + row['size'] - 1):
                    raise ValueError('unresolved region for reader: ' + source)
                if not image.has_vma(address):
                    # Only a contained link slice may borrow the extent of a larger
                    # registered view. Never extend a loader region or cross deltas.
                    if image.source != 'link' or not any(
                            full.delta == image.delta and full.has_foff(image.foff)
                            and full.has_foff(image.foff + image.size - 1) and full.has_vma(address)
                            for full in images):
                        raise ValueError('unresolved region for reader: ' + source)
                    continue
                if self.geometry.in_placement(image.location(address)):
                    raise ValueError('unresolved region for reader: ' + source)
                locations.add(image.location(address))
        if len(locations) != 1:
            raise ValueError('conflicting reader regions: ' + source)
        for file in sorted(consumers):
            targets = set(self.targets(file, address))
            if any(location and location not in locations for _, location in targets):
                raise ValueError('different production owner: ' + file)
            if not targets:
                for row in self.rows_by_file[file]:
                    for image in self.geometry.images.with_foff(row['container'], row['foff']):
                        if image.has_vma(address) and image.location(address) not in locations:
                            raise ValueError('different region owner: ' + file)
        return locations

    def disagreements(self, old, address, expected, files):
        """Report differences with an actual loaded owner; preserve unresolved cases."""
        data = old.startswith('D_')
        for file in sorted(files):
            for view, actual in sorted(set(self.targets(file, address)), key=lambda item: (item[0], str(item[1]))):
                if actual is None or actual in expected:
                    continue
                owner = self.geometry.owner(actual)
                # Data outside a carved row is still a distinct object when a scope pins its home.
                if data or owner:
                    label = f'{actual} ({owner[1]})' if owner else str(actual)
                    yield f'{file}: {view} resolves {old} to {label}; evidence gives {", ".join(map(str, sorted(expected)))}'


MISSING_DECLARATION = 'has a use without a visible declaration'
UNRESOLVED_DECLARATION = 'declaration visibility needs preprocessing with the build flags'
INCLUDE_TARGET = re.compile(r'(?:"([^"\n]+)"|<([^>\n]+)>)')
INCLUDE_DIRECTIVES = {'include', 'include_next', 'import'}
MACRO = re.compile(r'([A-Za-z_][A-Za-z_0-9]*)(\([^()]*\))?\s*(.*)')


def splice(text):
    return re.sub(r'\\\r?\n', '', text)


def directive_arg(directive):
    return NONCODE.sub(lambda hit: ' ' if hit[0].startswith('/') else hit[0], directive.arg).strip()


def literal_condition(directive):
    return {'0': False, '1': True}.get(directive_arg(directive))


def intersect(outer, branch):
    if outer is False or branch is False:
        return False
    return None if outer is None or branch is None else True


def branches(scan, condition, active=True):
    """Yield each directive with the branch state immediately before it."""
    stack = []
    for directive in scan.directives:
        yield directive, active
        kind = directive.kind
        if kind in ('if', 'ifdef', 'ifndef'):
            branch = condition(directive)
            stack.append((active, branch))
            active = intersect(active, branch)
        elif kind in ('elif', 'else') and stack:
            outer, taken = stack[-1]
            branch = True if kind == 'else' else condition(directive)
            available = None if taken is None else not taken
            active = intersect(outer, intersect(available, branch))
            stack[-1] = (outer, True if taken is True or branch is True else
                         None if taken is None or branch is None else False)
        elif kind == 'endif' and stack:
            active, _ = stack.pop()
    yield None, active


class IncludeView:
    """Resolve project includes against staged source and generated SLUS fragments."""

    def __init__(self, root, changes):
        self.root = root
        self.changes = {path.relative_to(root).as_posix(): text for path, text in changes.items()}
        self.virtual = {}
        self.partitions = None

    def text(self, file):
        if file in self.virtual:
            return self.virtual[file]
        if file in self.changes:
            return self.changes[file] or ''
        path = self.root / file
        return path.read_text(errors='replace') if path.is_file() else ''

    def resolve(self, file, directive):
        if directive.kind != 'include':
            return None
        match = INCLUDE_TARGET.fullmatch(directive_arg(directive))
        if not match:
            return None
        token = match[1] or match[2]
        target = resolve_staged(self.root, file, token, self.changes, angled=match[2] is not None)
        generated = posixpath.normpath(posixpath.join('include', token))
        if generated.startswith('build/partition_sources/') and target in (None, generated):
            return generated if self.partition(generated) else None
        return target

    def partition(self, file):
        if self.partitions is None:
            self.partitions = {}
            plan = self.root / 'config/slus_partitions.json'
            if plan.is_file():
                parents = slus_partitions.load_plan(plan)
                paths = slus_partitions.output_paths(parents)['parts']
                self.partitions = {path: (parent, module) for parent in parents
                                   for module, path in paths[parent['id']].items()}
                self.layout = Sources(self.root).layout
                self.aliases = slus_partitions.read_aliases(self.root / 'config/names.tsv')
        if file not in self.virtual and file in self.partitions:
            parent, _ = self.partitions[file]
            source = self.layout.get(parent['id'], parent['source'])
            try:
                rendered = slus_partitions.render_parent(parent, self.text(source), self.aliases)
            except slus_partitions.PartitionError:
                return False
            for path, (owner, name) in self.partitions.items():
                if owner is parent:
                    self.virtual[path] = rendered['parts'][name]
        return file in self.virtual


def registered_units(root):
    """Return known production roots, or None when no registry is available."""
    shards = sorted((root / 'config/link_graph').glob('tus.*.jsonl'))
    if not shards:
        return None
    units = set()
    for shard in shards:
        with shard.open() as stream:
            units.update(json.loads(line)['source'] for line in stream if line.strip())
    for manifest in sorted((root / 'config/decoded').glob('*.json')):
        units.update(unit['source'] for unit in json.loads(manifest.read_text())['units'])
    return units


def staged_include_graph(root, changes):
    """Potential quoted and angled include edges, including undecided branches."""
    staged = IncludeView(root, changes)
    paths = {p.relative_to(root).as_posix() for p in scan_files(root, ('src', 'include'), {'.c', '.h'})}
    paths.update(staged.changes)
    parents, unresolved = defaultdict(set), set()
    pending = sorted(paths, reverse=True)
    while pending:
        file = pending.pop()
        text = splice(staged.text(file))
        if '#' not in text and '%:' not in text:
            continue
        scan = cscan.scan_directives(text)
        for directive, active in branches(scan, literal_condition):
            if directive is None or directive.kind not in INCLUDE_DIRECTIVES or active is False:
                continue
            target = staged.resolve(file, directive)
            if target:
                parents[target].add(file)
                if target not in paths:
                    paths.add(target)
                    pending.append(target)
            else:
                unresolved.add((file, directive.line))
    return parents, unresolved


def macro_use(code, symbol, macros):
    """Find possible replacement-text uses without simulating macro expansion."""
    def references(name, code, end, seen):
        for replacement in macros.get(name, ()):
            if replacement is None:
                continue
            function_like, body = replacement
            if function_like and not invocation.match(code, end):
                continue
            if symbol.search(body) or '##' in body:
                return True
            expansion = body + code[end:]
            for token in cscan.IDENT.finditer(body):
                if (token[0] in macros and token[0] not in seen
                        and references(token[0], expansion, token.end(), seen | {token[0]})):
                    return True
        return False

    invocation = re.compile(r'\s*\(')
    return bool(macros) and any(references(token[0], code, token.end(), {token[0]})
                                for token in cscan.IDENT.finditer(code) if token[0] in macros)


class DeclarationVisibility:
    """Check staged quoted includes in source order at their lexical scope.

    Whole-file guards and literal zero/one branches are supported. A use under
    any other undecided conditional requires review with the build flags.
    """

    def __init__(self, root, changes):
        self.root = root
        self.staged = IncludeView(root, changes)
        self.scans = {}

    def scan(self, file):
        if file not in self.scans:
            self.scans[file] = cscan.scan_directives(splice(self.staged.text(file)))
        return self.scans[file]

    @staticmethod
    def guard(scan):
        directives = scan.directives
        if len(directives) < 3:
            return None
        first, define, last = directives[0], directives[1], directives[-1]
        if (first.kind == 'ifndef' and define.kind == 'define' and last.kind == 'endif'
                and last.depth == 0 and cscan.IDENT.fullmatch(first.arg)
                and define.arg.split()[:1] == [first.arg] and not scan.masked[:define.start].strip()
                and not scan.masked[last.end:].strip()
                and not any(d.depth == 1 and d.kind in ('elif', 'else') or
                            d.depth == 0 for d in directives[1:-1])):
            return first.arg
        return None

    def expand(self, file, symbol, macros, parents, active=True):
        scan = self.scan(file)
        guard = self.guard(scan)
        if guard in macros and None not in macros[guard]:
            return '', False
        if file in parents:
            return '', True
        parents = parents | {file}
        chunks = []
        cursor = 0
        uncertain = False
        conditional_scope = False

        def condition(directive):
            if directive.kind in ('if', 'elif'):
                return literal_condition(directive)
            if directive.start == scan.directives[0].start and guard:
                return None if guard in macros and len(macros[guard]) > 1 else True
            definitions = macros.get(directive_arg(directive))
            if definitions is None or (None in definitions and len(definitions) > 1):
                return None
            defined = None not in definitions
            return defined if directive.kind == 'ifdef' else not defined

        for directive, state in branches(scan, condition, active):
            end = len(scan.masked) if directive is None else directive.start
            code = scan.masked[cursor:end]
            if state is not False:
                uncertain |= macro_use(code, symbol, macros)
            if state is True:
                chunks.append(code)
            elif state is None:
                uncertain |= bool(symbol.search(code))
                depth = 0
                for brace in re.findall(r'[{}]', code):
                    depth += 1 if brace == '{' else -1
                    conditional_scope |= depth < 0
                conditional_scope |= depth != 0
            if directive is None:
                break
            cursor = directive.end
            kind = directive.kind
            if kind in INCLUDE_DIRECTIVES and state is not False:
                target = self.staged.resolve(file, directive)
                if target:
                    included, unknown = self.expand(target, symbol, macros, parents, state)
                    chunks.extend(('\n', included, '\n'))
                    uncertain |= unknown
                else:
                    uncertain = True
            elif kind in ('define', 'undef') and state is not False:
                match = MACRO.fullmatch(directive_arg(directive))
                if match:
                    replacement = (match[2] is not None, cscan.mask(match[3])) if kind == 'define' else None
                    definitions = {replacement}
                    if state is None:
                        definitions.update(macros.get(match[1], {None}))
                    macros[match[1]] = definitions
        expanded = ''.join(chunks)
        malformed = any(d.depth < 0 for d in scan.directives)
        if scan.directives:
            last = scan.directives[-1]
            malformed |= last.depth > 0 or last.kind in ('if', 'ifdef', 'ifndef')
        return expanded, uncertain or malformed or (conditional_scope and bool(symbol.search(expanded)))

    @staticmethod
    def declarations(text, symbol):
        # Address names are objects; any other name may be a function (its declarator) or named data
        # (a definition line or an extern statement, as for address names).
        sites = set() if symbol.startswith('D_') else {
            row[1] for row in decl_agreement.declarations(text, {symbol}, {}, positions=True)}
        sites |= {m.start(2) for m in decl_agreement.DEFINITION_LINE.finditer(text)
                 if m[2] == symbol and m[1].split()[0] not in decl_agreement.KEYWORD_HEADS}
        # An inline tag body contains semicolons. A simple asm label leaves an empty
        # pair of parentheses after masking. Only credit the outer declarator.
        special = (r'\bextern\s+(?:struct\s+\w+\s*\{[^{}]*\}\s*(' + re.escape(symbol) +
                   r')|\w+\s+(' + re.escape(symbol) + r')\s+__asm__\s*\(\s*\))\s*;')
        for match in re.finditer(special, text):
            sites.add(match.start(match.lastindex))
        for match in decl_agreement.EXTERN_STATEMENT.finditer(text):
            if any(row[0] == symbol for row in decl_agreement.object_declarators(match[1], {})):
                # Require one occurrence so an array extent cannot be credited as the declarator.
                hits = list(re.finditer(r'\b' + re.escape(symbol) + r'\b', match[1]))
                if len(hits) == 1:
                    sites.add(match.start(1) + hits[0].start())
        return sites

    def missing(self, file, symbol):
        return self.issue(file, symbol) is not None

    def issue(self, file, symbol):
        identifier = re.compile(r'\b' + re.escape(symbol) + r'\b')
        clean, uncertain = self.expand(file, identifier, {}, set())
        if uncertain:
            return UNRESOLVED_DECLARATION
        if not identifier.search(clean):
            return None
        declarations = self.declarations(clean, symbol)
        scoped = []
        braces = []
        sites = re.compile(r'[{}]|->\s*' + identifier.pattern + r'|\.\s*' + identifier.pattern
                           + r'|' + identifier.pattern)
        for match in sites.finditer(clean):
            token = match[0]
            if token == '{':
                braces.append(match.start())
            elif token == '}':
                if not braces:
                    return UNRESOLVED_DECLARATION
                braces.pop()
            elif match.start() in declarations:
                scoped.append(tuple(braces))
            elif token == symbol and not any(tuple(braces[:len(scope)]) == scope for scope in scoped):
                return MISSING_DECLARATION
        return UNRESOLVED_DECLARATION if braces else None


def read_restored(path):
    if path is None:
        return set()
    pairs = set()
    with path.open(newline='') as stream:
        rows = csv.DictReader(stream, delimiter='\t')
        if not {'row', 'name_now', 'files'} <= set(rows.fieldnames or ()):
            raise ValueError('restored-use table needs row, name_now and files columns')
        for row in rows:
            symbol = row['name_now']
            if row['row'].startswith('member ') or symbol_address(symbol) is None:
                continue
            for file in row['files'].split():
                file_path = Path(file)
                if not file_path.parts or file_path.parts[0] not in ('src', 'include') or '..' in file_path.parts:
                    raise ValueError('invalid source in restored-use table: ' + file)
                if file_path.suffix == '.c':
                    pairs.add((file, symbol))
    return pairs


def check_restored(root, changes, retained=(), explicit=()):
    before = DeclarationVisibility(root, {})
    after = DeclarationVisibility(root, changes)
    explicit = set(explicit)
    issues = {}
    grouped = defaultdict(list)
    for file, name in sorted(explicit | set(retained)):
        grouped[file].append(name)
    for file, names in grouped.items():
        # A renamed header can remove many declarations from the same TU.
        # expand uses the identifier only to *add* uncertainty. A certain
        # expansion for their union is identical for each identifier, so a
        # miss here is exactly issue()'s early return. If any macro, include
        # or branch is uncertain, retain the individual checks for all names.
        if len(names) > 1:
            pattern = re.compile(r'\b(?:' + '|'.join(map(re.escape, names)) + r')\b')
            clean, uncertain = after.expand(file, pattern, {}, set())
            if not uncertain and not pattern.search(clean):
                continue
        for name in names:
            pair = file, name
            issue = after.issue(*pair)
            if issue and (pair in explicit or issue == UNRESOLVED_DECLARATION or before.issue(*pair) != issue):
                issues[pair] = issue
    return issues


def changed_references(before, after, renamed):
    """Find changed spelling occurrences, even where a target spelling already exists."""
    def spelling_tokens(text):
        return cscan.tokens(NONCODE.sub(' ', splice(text)))

    prior, current = spelling_tokens(before), spelling_tokens(after)
    if len(prior) == len(current) and all(a == b or a in renamed.get(b, ())
                                          for a, b in zip(prior, current)):
        changed = [(a, b) for a, b in zip(prior, current) if a != b]
        gained = {b for _, b in changed}
        removed = {a for a, _ in changed}
    else:
        # Rename plans normally preserve token order. When a plan also folds
        # declarations, inspect the changed hunks without assuming equal counts.
        gained = set()
        removed = set()
        for tag, old_first, old_last, first, last in SequenceMatcher(
                None, prior, current, autojunk=False).get_opcodes():
            if tag in ('insert', 'replace'):
                gained.update(current[first:last])
            if tag in ('delete', 'replace'):
                removed.update(prior[old_first:old_last])
        surviving = set(current)
        gained.update(new for new, old in renamed.items() if new in surviving and removed & old)
    return gained & renamed.keys(), removed


def declaration_only(before, after, name):
    """True when NAME is new to the header and occurs in it only in top-level `extern` declarations."""
    def masked(text):
        return NONCODE.sub(lambda hit: re.sub(r'[^\n]', ' ', hit[0]), splice(text))
    word = re.compile(r'\b' + re.escape(name) + r'\b')
    if word.search(masked(before)):
        return False
    text = masked(after)
    declared = re.compile(r'^[ \t]*extern\b[^;{}()=#]*?\b' + re.escape(name) + r'\b[^;{}()=#]*;', re.M)
    spans = [m.span() for m in declared.finditer(text)]
    return bool(spans) and all(any(a <= hit.start() < b for a, b in spans) for hit in word.finditer(text))


def validate_plan(root, rows, before, changes, *, identities=None, restored=None, previous_names=None, sweep=None):
    """Fail before writes for a quoted value, a different loaded object or a lost declaration."""
    rows = list(rows)
    identities = identities or {}
    previous_names = previous_names or {}
    by_new = {}
    for address, old, new, evidence, *scope in rows:
        check_evidence(old, new, evidence)
        by_new[new] = (address, old, new, evidence, scope[0] if scope else '')
    renamed = {new: {old, previous_names.get(old, old)}
               for _, old, new, *_ in rows}
    gained, header_gains, header_losses = defaultdict(set), {}, {}
    old_names = {previous_names.get(old, old) for _, old, *_ in rows}
    for path, after in changes.items():
        rel = path.relative_to(root).as_posix()
        additions, deletions = changed_references(before[path] or '', after or '', renamed)
        if path.suffix == '.h':
            # A header that only gains an extern declaration of a new name (nothing renamed in it) makes the
            # name visible, not used: its users are the sources that spell it, already counted below.
            additions = {name for name in additions
                         if not (not (deletions & renamed[name]) and
                                 declaration_only(before[path] or '', after or '', name))}
            if additions:
                header_gains[rel] = additions
            if deletions & old_names:
                header_losses[rel] = deletions & old_names
        elif path.suffix == '.c':
            for name in additions:
                gained[name].add(rel)
    # Data has no implicit declaration: a rewritten source must see the new data name declared.
    sources = {(file, name) for name, files in gained.items() if by_new[name][1].startswith('D_') for file in files}
    if sources:
        unseen = {pair: issue for pair, issue in check_restored(root, changes, explicit=sources).items()
                  if issue == MISSING_DECLARATION}
        if unseen:
            raise ValueError('rename precheck: a rewritten source would use a name it cannot see declared:\n'
                             + '\n'.join(f'{file}: {name} {issue}' for (file, name), issue in sorted(unseen.items())))
    retained = set()
    if header_gains or header_losses:
        parents, unresolved = staged_include_graph(root, changes)

        def consumers(file, graph):
            return {path for path in consumer_paths(root, {file}, parents=graph) if path.endswith('.c')}

        production = registered_units(root) if unresolved else None
        if production is not None:
            production.update(path.relative_to(root).as_posix() for path in changes if path.suffix == '.c')
        unresolved = [(file, line) for file, line in sorted(unresolved)
                      if (units := consumers(file, parents)) and (production is None or units & production)]
        if unresolved:
            raise ValueError('rename precheck: include consumers need preprocessing with the build flags:\n'
                             + '\n'.join(f'{file}:{line}: unresolved include' for file, line in unresolved))
        for header, names in header_gains.items():
            units = consumers(header, parents)
            for name in names:
                if units:
                    gained[name].update(units)
        if header_losses:
            previous, _ = staged_include_graph(root, before)
            for header, names in header_losses.items():
                units = consumers(header, parents) | consumers(header, previous)
                retained.update((file, name) for file in units for name in names)

    if gained and (root / 'ledger/rows.jsonl').is_file():
        sweep = sweep or CalleeSweep(root)
        problems = []
        unresolved = []
        for name, files in gained.items():
            addr, old, new, evidence, scope = by_new[name]
            address = int(addr, 16)
            identity = identities.get(new) or identities.get(old) or {}
            expected = sweep.expected(address, old, new, evidence, scope, identity.get('row'))
            if expected:
                problems.extend(sweep.disagreements(old, address, expected, files))
            elif any(sweep.placements_by_file[file] or sweep.rows_by_file[file] for file in files):
                unresolved.append(f'{old} ({min(files)})')
        if problems:
            raise ValueError('per-image rename precheck:\n' + '\n'.join(sorted(set(problems))))
        if unresolved:
            print(f'per-image rename precheck: no reference owner for {len(unresolved)} overlay names: '
                  + ', '.join(sorted(unresolved)[:10]))
    missing = check_restored(root, changes, retained, read_restored(restored))
    if missing:
        raise ValueError('restored-use rename precheck:\n' + '\n'.join(
            f'{file}: {symbol} {issue}' for (file, symbol), issue in missing.items()))
    return sweep


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument('--restored-uses', type=Path, required=True)
    args = parser.parse_args()
    pairs = read_restored(args.restored_uses)
    missing = check_restored(args.root.resolve(), {}, explicit=pairs)
    for (file, symbol), issue in missing.items():
        print(f'{file}: {symbol} {issue}')
    unresolved = sum(issue == UNRESOLVED_DECLARATION for issue in missing.values())
    print(f'{len(pairs)} restored file/symbol pairs checked; '
          f'{len(missing) - unresolved} missing declarations, {unresolved} unresolved')
    return bool(missing)


if __name__ == '__main__':
    raise SystemExit(main())
