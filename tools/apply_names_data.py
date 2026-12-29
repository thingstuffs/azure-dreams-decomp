"""Atomic, explicitly unverified staging for data naming cohorts.

The caller must bind complete physical TUs, actual -M header consumers,
allocated object identity, row measurements and final image/window gates.
Staging never claims exactness and never supplies fabricated verifier results.
"""
import csv
from difflib import SequenceMatcher
import hashlib
import json
from pathlib import Path
import re
import time
import atomic_io

NONCODE = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', re.S)
INCLUDE = re.compile(r'(?m)^([ \t]*#[ \t]*include[ \t]*[<"])([^">\n]+)([>"])')
DATA_SPELLING = re.compile(r'D_([0-9A-Fa-f]{8})(?:_[A-Za-z0-9]+)*')


def data_address(symbol):
    """A second C symbol may carry a suffix. Keep the whole symbol as the lowering key."""
    match = DATA_SPELLING.fullmatch(symbol)
    if not match:
        raise ValueError('data address mismatch: ' + symbol)
    return '0x' + match[1]

def identifiers(text):
    return re.findall(r'\b[A-Za-z_]\w*\b', NONCODE.sub(' ', text))

def rewrite(text, pattern, mapping):
    parts = []
    offset = 0
    for m in NONCODE.finditer(text):
        parts.append(pattern.sub(lambda h: mapping[h[0]], text[offset:m.start()]))
        parts.append(m[0])
        offset = m.end()
    parts.append(pattern.sub(lambda h: mapping[h[0]], text[offset:]))
    return ''.join(parts)

def inline_plan(root, texts, changed, pattern, mapping, file_rules=None, path_mappings=None, file_mappings=None,
                rewrite_fragment=rewrite):
    """Rebind reviewed inline fragments to the same lines after a spelling edit.

    Original include spellings and the optional inlining newline are restored
    before hashing. A stale original fragment or any edit beyond this map
    refuses; ownership, member order and include provenance stay fixed.
    """
    if file_mappings is not None:
        if path_mappings is not None:raise ValueError("choose one inline scope representation")
        path_mappings=file_mappings
    if path_mappings is not None:
        if file_rules is not None:raise ValueError('choose one inline scope representation')
        file_rules = {p.relative_to(root).as_posix():(re.compile(r'\b(?:'+'|'.join(map(re.escape,local))+r')\b'),local) for p,local in path_mappings.items()}
    path = root / 'ledger/layout_inline.jsonl'
    if not path.exists() or not changed:
        return {}, []
    before = path.read_bytes()
    sources = {p.relative_to(root).as_posix(): (texts[p].encode(), text.encode())
               for p, text in changed.items()}
    offsets, updates, output = {}, [], []
    def line_offsets(data):
        return [0] + [m.end() for m in re.finditer(b'\n', data)]
    def restore(piece, tokens):
        text = piece.decode('utf-8')
        if len(INCLUDE.findall(text)) != len(tokens):
            raise ValueError('inline include provenance differs')
        original = iter(tokens)
        return INCLUDE.sub(lambda m: m[1] + next(original) + m[3], text).encode()
    fields = ('offset', 'inlined_bytes', 'bytes', 'source_sha256')
    for raw in before.splitlines(keepends=True):
        if not raw.strip():
            output.append(raw)
            continue
        rec = json.loads(raw)
        name = rec['tu_new']
        if name not in sources:
            output.append(raw)
            continue
        old, new = sources[name]
        if name not in offsets:
            a, b = line_offsets(old), line_offsets(new)
            if len(a) == len(b):
                offsets[name] = dict(zip(a, b))
            else:
                # Lines added or removed outside the reviewed fragments (an include line): only the boundaries
                # of unchanged lines map, so a fragment boundary inside an edit stays unmapped and refuses.
                offsets[name] = {}
                for tag, i1, i2, j1, j2 in SequenceMatcher(None, old.splitlines(keepends=True),
                                                           new.splitlines(keepends=True), autojunk=False).get_opcodes():
                    if tag == 'equal':
                        offsets[name].update(zip(a[i1:i2 + 1], b[j1:j2 + 1]))
        start, end = rec['offset'], rec['offset'] + rec['inlined_bytes']
        if start not in offsets[name] or end not in offsets[name] or end > len(old):
            raise ValueError('stale inline line boundary: ' + rec['member_id'])
        original = restore(old[start:end], rec['original_includes'])
        suffix = original[rec['bytes']:]
        if suffix not in (b'', b'\n') or hashlib.sha256(original[:rec['bytes']]).hexdigest() != rec['source_sha256']:
            raise ValueError('stale inline original hash: ' + rec['member_id'])
        new_start, new_end = offsets[name][start], offsets[name][end]
        current = restore(new[new_start:new_end], rec['original_includes'])
        local_pattern, local_mapping = (file_rules or {}).get(name, (pattern, mapping))
        expected = rewrite_fragment(original.decode(), local_pattern, local_mapping).encode()
        if current != expected:
            raise ValueError('inline fragment differs beyond the spelling map: ' + rec['member_id'])
        size = len(current) - len(suffix)
        fresh = dict(rec, offset=new_start, inlined_bytes=new_end-new_start,
            bytes=size, source_sha256=hashlib.sha256(current[:size]).hexdigest())
        if fresh == rec:
            output.append(raw)
        else:
            output.append((json.dumps(fresh, separators=(',', ':')) + '\n').encode())
            updates.append(dict(member_id=rec['member_id'], tu=name,
                before={k: rec[k] for k in fields}, after={k: fresh[k] for k in fields}))
    after = b''.join(output)
    return ({path: (before, after)} if after != before else {}), updates

def proposals(path):
    raw = Path(path).read_text()
    first = raw.splitlines()[0].split('\t') if raw else []
    if 'symbol' in first and 'evidence' in first:
        for row in csv.DictReader(raw.splitlines(), delimiter='\t'):
            symbol = row['symbol']
            yield (data_address(symbol), symbol, row.get('new_name') or row.get('new name'), row['evidence'])
    else:
        for line in raw.splitlines():
            cols = [c.strip() for c in line.split('#', 1)[0].rstrip().split('\t')]
            if len(cols) >= 4 and cols[1]:
                yield tuple(cols[:4])

def scoped_mappings(root, texts, proposed, scopes):
    """Bind each data object to explicit files, permitting overlay address reuse.

    A new-name key identifies one object when several proposals share an old
    address. Old-name keys are accepted only for a unique proposal. An omitted
    key retains the legacy global rewrite, also only for a unique proposal.
    No file may assign two meanings to the same original identifier.
    """
    if not isinstance(scopes, dict):
        raise ValueError('data scope map must be an object')
    counts = {}
    for _, old, _, _ in proposed:
        counts[old] = counts.get(old, 0) + 1
    known = {r[1] for r in proposed} | {r[2] for r in proposed}
    if set(scopes) - known:
        raise ValueError('data scope does not name a proposal')
    per_path = {}
    present = {}
    def consumes(path, text, old, new):
        if old not in text and new not in text:
            return False
        if path not in present:
            present[path] = set(identifiers(text))
        return old in present[path] or new in present[path]
    for _, old, new, _ in proposed:
        if old in scopes and new in scopes:
            raise ValueError('choose one data scope key: ' + new)
        if old in scopes and counts[old] != 1:
            raise ValueError('reused data address needs new-name scope keys: ' + old)
        paths = scopes.get(new, scopes.get(old))
        if paths is None:
            if counts[old] != 1:
                raise ValueError('reused data address needs explicit scopes: ' + old)
            selected = texts
        else:
            if not isinstance(paths, list) or not paths or not all(isinstance(p, str) for p in paths):
                raise ValueError('data scope needs nonempty path lists: ' + new)
            selected = {}
            for rel in paths:
                p = Path(rel)
                if (p.is_absolute() or '..' in p.parts or not p.parts or
                        p.parts[0] not in ('src', 'include') or p.as_posix() != rel):
                    raise ValueError('invalid data scope path: ' + rel)
                p = root / p
                if p not in texts:
                    raise ValueError('unknown data scope source/header: ' + rel)
                selected[p] = texts[p]
        if not any(consumes(p, t, old, new) for p, t in selected.items()):
            raise ValueError('data scope has no source consumer: ' + new)
        for p, text in selected.items():
            if old not in text and new not in text:
                continue
            local = per_path.setdefault(p, {})
            if old in local and local[old] != new:
                raise ValueError('overlapping data scopes: ' + old + ': ' + p.relative_to(root).as_posix())
            local[old] = new
    return per_path

SLOT_REGISTER = 'register_object_slot_with_tables'
SLOT_SOURCE = 'src/town/person/object/register_object_slot_with_tables.c'
SLOT_FIELDS = ('state_handlers', 'indexed_handlers', 'animation_tables.as_pps32', 'descriptor')


def reader_body(scan, function):
    matches = [item for item in scan.items if item.kind == 'def' and item.decls[0].name == function]
    if len(matches) != 1 or matches[0].cond_depth:
        raise ValueError('need one unconditional reader definition: ' + function)
    item = matches[0]
    start, end = item.body
    if any(start <= directive.start < end for directive in scan.directives):
        raise ValueError('reader contains preprocessor directives: ' + function)
    return item.decls[0], scan.masked[start:end]


def reader_table(scan, name):
    """A file-scope data definition whose initializer cites the object: the reader of an object that only
    appears in placed tables (its pointer is stored in a table entry, and a consumer reads it from there).
    Returns the masked initializer text, or None when the file has no such definition of that name."""
    matches = [item for item in scan.items if item.kind == 'decl' and 'extern' not in item.storage
               and len(item.decls) == 1 and not item.decls[0].is_function and item.decls[0].name == name]
    if not matches:
        return None
    if len(matches) != 1 or matches[0].cond_depth:
        raise ValueError('need one unconditional reader definition: ' + name)
    item = matches[0]
    if any(item.start <= directive.start < item.end for directive in scan.directives):
        raise ValueError('reader contains preprocessor directives: ' + name)
    text = scan.masked[item.start:item.end]
    if '=' not in text:
        raise ValueError('reader table has no initializer: ' + name)
    return text[text.index('=') + 1:]


def table_uses_object(initializer, symbol):
    """An initializer credits the global only as a value, never as a designator or member name."""
    if symbol not in identifiers(initializer):
        return False
    return not re.search(r'(?:\.|->)\s*' + re.escape(symbol) + r'\b', initializer)


def check_slot_fields(scan):
    """Check the formal positions against the stores before naming any caller's tables."""
    decl, body = reader_body(scan, SLOT_REGISTER)
    params = decl.params or []
    if len(params) != 6 or not all(params):
        raise ValueError('unexpected registration signature')
    compact = re.sub(r'\s+', '', body)
    for param, field in zip(params[2:], SLOT_FIELDS):
        store = params[0][-1] + '->' + field + '=' + param[-1] + ';'
        if not re.search(r'(?:^|[;{])' + re.escape(store), compact) or len(re.findall(
                r'\b' + re.escape(param[-1]) + r'\b', body)) != 1:
            raise ValueError('registration store changed: ' + field)


def slot_role(body, symbol, stem):
    """Accept only a direct argument to a single registration, never a computed table."""
    from headers import cscan
    tokens = cscan.tokens(body)
    if tokens.count(SLOT_REGISTER) != 1 or tokens.count(symbol) != 1:
        raise ValueError('ambiguous registration: ' + symbol)
    start = tokens.index(SLOT_REGISTER) + 1
    if tokens[start:start+1] != ['(']:
        raise ValueError('expected registration call')
    args = cscan._split_top(tokens[start+1:cscan._close(tokens, start)])
    if len(args) == 6:
        for field, arg in zip(SLOT_FIELDS, args[2:]):
            if arg in ([symbol], ['&', symbol]):
                return stem + '_' + field.split('.')[0], field
    raise ValueError('not a direct table argument: ' + symbol)


def reader_uses_object(decl, body, symbol):
    """Do not credit a formal, local declaration or field as a reference to a global."""
    from headers import cscan

    if symbol in identifiers(decl.text) or symbol not in identifiers(body):
        return False
    if re.search(r'(?:(?:\.|->)\s*|\bextern\b[^;{}]*\b)' + re.escape(symbol) + r'\b', body):
        return False
    for statement in re.split(r'[;{}]', body):
        if symbol not in statement:
            continue
        tokens = cscan.tokens(statement)
        if not tokens or tokens[0] in ('return', 'case', 'if', 'while', 'switch'):
            continue
        if tokens[:2] == ['for', '(']:
            tokens = tokens[2:]
        _, spec, parts = cscan.split_specifiers(tokens)
        if spec and any(d and d.name == symbol for d in map(cscan.parse_declarator, parts)):
            return False
    return True


def reader_proposals(path, root, texts, configured, sweep, scopes=None, *, image_header=False,
                     checked_scopes=None):
    """Join reviewed names to live C bodies and derive the fifth column from their placements."""
    from headers import cscan
    from name_scope import format_scope, parse_scope
    scans = {}
    def scan(rel):
        p = root / rel
        if not rel.startswith('src/') or not rel.endswith('.c') or p not in texts or p.relative_to(root).as_posix() != rel:
            raise ValueError('invalid reader path: ' + rel)
        if rel not in scans:
            scans[rel] = cscan.scan(texts[p])
        return scans[rel]

    proposed, locations = [], {}
    owners = {}
    for (sym, name), scope in configured.items():
        owners.setdefault(sym, {})[name] = scope
    parents = None
    with Path(path).open(newline='') as stream:
        rows = csv.DictReader(stream, delimiter='\t')
        if not {'source', 'function', 'symbol', 'new_name', 'evidence'} <= set(rows.fieldnames or ()):
            raise ValueError('missing reader columns')
        for row in rows:
            if None in row or None in row.values():
                raise ValueError('malformed reader row')
            old, new, evidence = row['symbol'], row['new_name'], row['evidence']
            source, function = row['source'], row['function']
            if not DATA_SPELLING.fullmatch(old) or '#' in evidence or not evidence.strip():
                raise ValueError('invalid reader symbol or evidence: ' + old)
            table = None
            if not any(item.kind == 'def' and item.decls[0].name == function for item in scan(source).items):
                table = reader_table(scan(source), function)
            if table is None:
                decl, body = reader_body(scan(source), function)
            stem = row.get('slot_stem')
            if stem and table is not None:
                raise ValueError('slot roles need a registering function: ' + old)
            if stem:
                if new:
                    raise ValueError('choose a stem or a name: ' + old)
                check_slot_fields(scan(SLOT_SOURCE))
                candidates = [name for sym, name in configured if sym == old and name.startswith(stem + '_')]
                live = [s for s in [old, *candidates] if s in identifiers(body)]
                if len(live) != 1:
                    raise ValueError('missing or ambiguous registration: ' + old)
                new, field = slot_role(body, live[0], stem)
                evidence += f' {SLOT_REGISTER} stores this argument in {field}.'
            if row.get('name', new) != new:
                raise ValueError('derived name differs from review: ' + old)
            paths = (scopes or {}).get(new, (scopes or {}).get(old))
            if paths is not None and source not in paths:
                raise ValueError('rewrite scope omits the cited reader: ' + source)
            current = new if (old, new) in configured else old
            if not (table_uses_object(table, current) if table is not None else reader_uses_object(decl, body, current)):
                raise ValueError('cited reader does not use ' + current + ': ' + function)
            evidence = f'{source}: {function} {evidence}'
            addr = data_address(old)
            uses = {p.relative_to(root).as_posix() for p, text in texts.items()
                    if (old in text or new in text) and {old, new}.intersection(identifiers(text))}
            readers = {p for p in uses if p.endswith('.c')}
            # Derive independently even on replay. An existing alias cannot certify its own scope.
            home_scope = row.get('home_scope')
            if home_scope:
                if (not image_header or checked_scopes is None or row.get('region_scope')
                        or readers != {source} or paths != [source]):
                    raise ValueError('home scope needs one reader and an image data header: ' + old)
                home, expected = sweep.reader_home(source, int(addr, 16))
                if format_scope({home}) != home_scope:
                    raise ValueError('reader home changed: ' + old)
                # Validate every relocation. Only the home is a lookup key for the literal
                # address. In-image copies refer to other addresses via their link entries.
                checked_scopes[new] = format_scope(expected)
            elif row.get('region_scope'):
                from layout_dependencies import consumer_paths, include_parents
                if readers != {source}:
                    raise ValueError('region needs a single reader file: ' + old)
                if image_header:
                    # The old header loses its declaration and the new one gains only
                    # an extern. Never narrow the check for a macro or an inline user.
                    consumers = readers
                else:
                    if parents is None:
                        parents = include_parents(root)
                    consumers = consumer_paths(root, uses, parents=parents)
                expected = sweep.reviewed_region(source, int(addr, 16), {p for p in consumers if p.endswith('.c')})
                if format_scope(expected) != row['region_scope']:
                    raise ValueError('reviewed region changed: ' + old)
            else:
                expected = sweep.expected(int(addr, 16), old, '', evidence, '', None)
                # A file scope limits rewriting, but cannot identify the loaded object.
                # Include already renamed readers, which produce no diff on replay.
                if paths is not None:
                    readers.intersection_update(paths)
                if not expected or source not in readers:
                    raise ValueError('unresolved reader placement: ' + old)
                for rel in sorted(readers):
                    actual = {loc for _, loc in sweep.targets(rel, int(addr, 16))}
                    if not actual or None in actual or not actual <= expected:
                        raise ValueError(f'unresolved or conflicting reader placement: {old} in {rel}')
            if image_header and (home_scope or row.get('region_scope')):
                for rel in uses - readers:
                    text = texts[root / rel]
                    for line in single_declarations(text, current):
                        text = text.replace(line, '', 1)
                    if current in identifiers(text):
                        raise ValueError('header contains a use beyond the declaration: ' + rel)
            scope = home_scope or format_scope(expected)
            if (old, new) in configured and configured[old, new] != scope:
                raise ValueError('reader scope has changed: ' + new)
            if any(name == new and sym != old for sym, name in configured):
                raise ValueError('reader alias has another binding: ' + new)
            # A scoped alias would mask an unscoped sibling in NameTable.name_at.
            for name, other in owners.get(old, {}).items():
                if name != new and (not other or expected.intersection(parse_scope(other))):
                    raise ValueError('conflicting reader owner: ' + name)
            owners.setdefault(old, {})[new] = scope
            locations[new] = scope
            proposed.append((addr, old, new, evidence))
    return proposed, locations


def decoded_binding_plan(root, texts, changed, per_path, mapping):
    """Keep source spellings and evidence keys together without changing emitted bindings."""
    manifests = sorted((root / 'config/decoded').glob('*.json'))
    if not manifests:
        return {}
    import decoded_images as decoded
    from build.name_inputs import table

    before = table(root / 'config/names.tsv')
    after = {**before, **mapping}
    # Audit the registry as it will stand after this batch, including on first apply.
    homes = decoded.bindings.external_symbols(root)
    for new, old in mapping.items():
        address = int(data_address(old), 16)
        homes.update(((old, address), (new, address)))
    metadata = {}
    for path in manifests:
        decoded.local(root, path.relative_to(root).as_posix(), 'config/decoded/')
        raw = path.read_bytes()
        image = json.loads(raw)
        edits = {}
        replay = False
        shared = image['symbols']
        emitted_shared = decoded.bindings.emitted_keys(shared, before, decoded.number)
        shared_edits = {}
        for unit in image['units']:
            local = per_path.get(root / unit['source'], {})
            bindings = unit.get('bindings', {})
            emitted = decoded.bindings.emitted_keys(bindings, before, decoded.number)
            for old, new in local.items():
                if old in image['symbols']:
                    if (new in shared or old in bindings or raw.count(json.dumps(old).encode()) != 1
                            or shared_edits.setdefault(old, new) != new):
                        raise ValueError('ambiguous shared decoded binding: ' + old)
                    continue
                replay |= new in shared
                if old not in bindings:
                    replay |= new in bindings
                    continue
                # An import can identify this exact binding by (placement, symbol).
                # It must keep selecting the same unit and the same emitted target.
                refs = [item for item in image.get('import_layout', {}).get('text_placements', [])
                        if item['symbol'] == old]
                if (new in bindings or old in edits or len(refs) > 1
                        or raw.count(json.dumps(old).encode()) != 1 + len(refs)):
                    raise ValueError('ambiguous decoded binding: ' + old)
                if refs:
                    place = unit.get('placement')
                    if (not place or refs[0]['placement'] != place
                            or sum(u.get('placement') == place for u in image['units']) != 1
                            or any(item['placement'] == place and item['symbol'] == new
                                   for item in image['import_layout']['text_placements'])):
                        raise ValueError('ambiguous decoded import placement: ' + old)
                    refs[0]['symbol'] = new
                target = bindings[new] = bindings.pop(old)
                edits[old] = (new, decoded.number(target))
            if decoded.bindings.emitted_keys(bindings, after, decoded.number) != emitted:
                raise ValueError('decoded binding target changed: ' + unit['source'])
        for old, new in shared_edits.items():
            target = shared[new] = shared.pop(old)
            edits[old] = (new, decoded.number(target))
        if decoded.bindings.emitted_keys(shared, after, decoded.number) != emitted_shared:
            raise ValueError('shared decoded binding target changed: ' + image['image'])
        if not edits and not replay:
            continue
        evidence = decoded.local(root, image['binding_evidence'], 'config/decoded/evidence/')
        if evidence in metadata:
            raise ValueError('shared decoded binding evidence')
        rows = decoded.bindings.read_evidence(evidence)
        old_rows = new_rows = evidence.read_bytes()
        updated = raw
        for old, (new, address) in edits.items():
            # Require exactly one evidence key for the original spelling and target.
            if ((old, address) not in rows or any(k == new for k, _ in rows)
                    or sum(k == old for k, _ in rows) != 1):
                raise ValueError('missing or conflicting decoded binding evidence: ' + old)
            extent = rows.pop((old, address))
            if extent == (0, '-') and (new, address) in homes:
                # The new registered name proves this exact external target. A
                # zero-size fallback would now be unused. Keep all real extents.
                new_rows, count = re.subn(b'^' + re.escape(old.encode()) + b'\t[^\n]*(?:\n|$)',
                                          b'', new_rows, flags=re.M)
            else:
                rows[new, address] = extent
                new_rows, count = re.subn(b'^' + re.escape(old.encode()) + b'(?=\\t)', new.encode(), new_rows, flags=re.M)
            if count != 1:
                raise ValueError('ambiguous decoded evidence row: ' + old)
            updated = updated.replace(json.dumps(old).encode(), json.dumps(new).encode())
        if json.loads(updated) != image:
            raise ValueError('unexpected decoded manifest change')
        sources = {u['source'] for u in image['units']}
        tokens = {s: decoded.bindings.called_names(s, lambda name: changed.get(root / name, texts.get(root / name)))
                  for s in sources}
        for old in shared_edits:
            if any(old in words for words in tokens.values()):
                raise ValueError('partial shared decoded binding rewrite: ' + old)
        decoded.bindings.audit(image, homes, rows,
                               number=decoded.number, aliases=after, source_tokens=tokens)
        if edits:
            metadata[path] = (raw, updated)
            metadata[evidence] = (old_rows, new_rows)
    return metadata


SINGLE_DECLARATION = r'^[ \t]*extern\b[^;{{}}()=#,]*?\b{name}\b(?:[ \t]*\[[^\]\n]*\])*[ \t]*;[ \t]*\n'
INCLUDE_LINE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*"([^"\n]+)"', re.M)


def single_declarations(text, name):
    """Top-level single-declarator `extern` lines of one name (comments and strings masked)."""
    masked = NONCODE.sub(lambda hit: re.sub(r'[^\n]', ' ', hit[0]), text)
    pattern = re.compile(SINGLE_DECLARATION.format(name=re.escape(name)), re.M)
    return [text[m.start():m.end()] for m in pattern.finditer(masked)]


def declaration_view(line):
    view = re.sub(r'\s+', ' ', line).strip()
    return re.sub(r'\[\s*\]', '[]', view)


def include_closure(root, texts, path):
    """The source and every header it reaches by quoted include (project include/ and its own folder)."""
    seen, todo = [], [path]
    while todo:
        cur = todo.pop()
        if cur in seen or cur not in texts:
            continue
        seen.append(cur)
        for name in INCLUDE_LINE.findall(texts[cur]):
            for base in (root / 'include', cur.parent):
                if (base / name) in texts:
                    todo.append(base / name)
                    break
    return seen


def declare_in_image_headers(root, texts, changed, per_path):
    """--image-data-header: a scoped data rename whose address spelling is declared in a header shared with
    images that place another object there.  The shared header keeps its address declaration while any source
    still spells the address (it is removed with the last use); the new name is declared once in the reader image's data header include/<image>/data.h, with the view of
    the old declaration the reader sees (exactly one), and each rewritten source includes that header (a local
    declaration of the new name is removed).  Type visibility is left to the mandatory complete-TU proof."""
    headers = {}
    inline = root / 'ledger/layout_inline.jsonl'
    merged = set()
    if inline.exists():
        with inline.open() as records:
            merged = {json.loads(line)['tu_new'] for line in records if line.strip()}
    for path in sorted(changed):
        parts = path.relative_to(root).parts
        if path.suffix != '.c' or parts[0] != 'src' or len(parts) < 3:
            raise ValueError('--image-data-header rewrites sources under src/<image>/ only, not '
                             + path.relative_to(root).as_posix())
        image = 'main' if parts[1] == 'frontend' else parts[1]
        header = root / 'include' / image / 'data.h'
        if header not in texts:
            raise ValueError(f'no image data header include/{image}/data.h: follow the project convention before creating one')
        text = changed[path]
        visible = include_closure(root, texts, path)
        for old, new in sorted(per_path.get(path, {}).items()):
            if not re.search(r'\b' + re.escape(new) + r'\b', text):
                continue
            views = {declaration_view(line) for p in visible for line in single_declarations(texts[p], old)}
            if len(views) != 1:
                raise ValueError(f'{path.relative_to(root).as_posix()}: {len(views)} visible declaration views of {old}; '
                                 'the image data header needs exactly one')
            view = re.sub(r'\b' + re.escape(old) + r'\b', new, views.pop())
            if headers.setdefault(header, {}).setdefault(new, view) != view:
                raise ValueError(f'{new}: readers see different declarations')
            for line in single_declarations(text, new):
                text = text.replace(line, '', 1)
        include = f'#include "{image}/data.h"'
        if f'{image}/data.h' not in INCLUDE_LINE.findall(text):
            last = list(re.finditer(r'^[ \t]*#[ \t]*include[^\n]*\n', text, re.M))
            if not last:
                raise ValueError(path.relative_to(root).as_posix() + ': no include to place the image data header after')
            # In a merged TU the last include can belong to a recorded member.
            # Keep the new include in the wrapper, outside all member extents.
            at = 0 if path.relative_to(root).as_posix() in merged else last[-1].end()
            text = text[:at] + include + '\n' + text[at:]
        changed[path] = text
    # An address declaration that no source uses any more leaves the headers with the last use.
    for old in sorted({old for local in per_path.values() for old in local}):
        word = re.compile(r'\b' + re.escape(old) + r'\b')

        def undeclared(text):
            for line in single_declarations(text, old):
                text = text.replace(line, '', 1)
            return text
        current = {p: changed.get(p, text) for p, text in texts.items()
                   if old in changed.get(p, text) and word.search(changed.get(p, text))}
        if any(word.search(NONCODE.sub(' ', undeclared(text))) for text in current.values()):
            continue
        for p, text in current.items():
            if p.suffix == '.h':
                changed[p] = undeclared(text)
    for header, views in headers.items():
        text = changed.get(header, texts[header])
        block = ''.join(views[new] + '\n' for new in sorted(views)
                        if not re.search(r'\b' + re.escape(new) + r'\b', text))
        end = text.rfind('\n#endif')
        if end < 0:
            raise ValueError(header.relative_to(root).as_posix() + ': no closing #endif')
        changed[header] = text[:end].rstrip('\n') + '\n' + block + text[end:]
    return changed


def main(a, N):
    if not a.rewrite or not a.defer_verification:
        raise ValueError('data batches require --rewrite --defer-verification; this path stages only, and an independent complete-TU proof is mandatory')
    root = N.ROOT
    paths = sorted(p for folder in ('src', 'include') for p in (root / folder).rglob('*')
                   if p.suffix in ('.c', '.h') and p.is_file())
    if any(p.is_symlink() or p.stat().st_size > 4 * 1024 * 1024 for p in paths):
        raise ValueError('source symlink or oversized source: refuses incomplete inventory')
    texts = {p: p.read_bytes().decode('utf-8') for p in paths}
    idents = {i for t in texts.values() for i in identifiers(t)}
    configured = {(r[1], r[2]): r[4] if len(r) > 4 else '' for r in N.read_names()}
    scopes_path = getattr(a, 'symbol_scope_map', None) or getattr(a, 'scope_map', None)
    scopes = json.loads(Path(scopes_path).read_text()) if scopes_path else {}
    if not isinstance(scopes, dict):
        raise ValueError('data scope map must be an object')
    sweep, locations, checked_scopes = None, {}, {}
    if getattr(a, 'from_readers', False):
        from rename_precheck import CalleeSweep
        sweep = CalleeSweep(root)
        proposed, locations = reader_proposals(a.tsv, root, texts, configured, sweep, scopes,
                                                image_header=getattr(a, 'image_data_header', False),
                                                checked_scopes=checked_scopes)
    else:
        proposed = list(proposals(a.tsv))
    complete_proposals = proposed[:]
    if a.only:
        proposed = [p for p in proposed if p[1] in set(a.only.split(','))]
    if a.limit:
        proposed = proposed[:a.limit]
    if not proposed:
        raise ValueError('empty data batch')
    taken = {new for _, new in configured}
    per_path = scoped_mappings(root, texts, complete_proposals, scopes)
    selected = {p[2] for p in proposed}
    per_path = {p: {old:new for old,new in local.items() if new in selected}
                for p, local in per_path.items()}
    per_path = {p:local for p,local in per_path.items() if local}
    mapping = {}  # new -> old is injective even when overlay addresses repeat
    additions = []
    for addr, old, new, evidence in proposed:
        if addr.lower() != data_address(old).lower():
            raise ValueError('data address mismatch: ' + old)
        if not new or not re.fullmatch(r'[a-z][a-z0-9_]*', new) or not evidence or '\n' in evidence or '\t' in evidence:
            raise ValueError('invalid snake_case name/evidence: ' + old)
        if new in mapping:
            raise ValueError('duplicate new data name: ' + new)
        if any(o == old and n != new for o, n in configured) and new not in scopes and old not in scopes:
            raise ValueError('existing alias differs; additional object needs explicit scope: ' + old)
        if (old, new) not in configured:
            if new in taken or new in idents:
                raise ValueError('identifier collision: ' + new)
            additions.append((addr, old, new, evidence))
        if old not in idents and new not in idents:
            raise ValueError('symbol has no source consumer: ' + old)
        mapping[new] = old
        taken.add(new)
    pattern = re.compile(r'\b(?:' + '|'.join(map(re.escape, mapping.values())) + r')\b')
    prefixes = getattr(a, 'path_prefix', [])
    scoped = N.scoped_texts(texts, prefixes, root) if prefixes else texts
    per_path = {p: local for p, local in per_path.items() if p in scoped}
    changed = {}
    for p, local in per_path.items():
        if pattern.search(texts[p]):
            pat = re.compile(r'\b(?:' + '|'.join(map(re.escape, local)) + r')\b')
            changed[p] = rewrite(texts[p], pat, local)
    changed = {p: t for p, t in changed.items() if t != texts[p]}
    if getattr(a, 'image_data_header', False):
        if not scopes:
            raise ValueError('--image-data-header requires a scope map that names the reader sources')
        changed = declare_in_image_headers(root, texts, changed, per_path)
    from rename_precheck import validate_plan
    checked = [(*row, checked_scopes.get(row[2], locations[row[2]])) for row in proposed] if locations else proposed
    validate_plan(root, checked, texts, changed, restored=getattr(a, 'restored_uses', None), sweep=sweep)
    if locations:
        plan_scopes = {new: locations[new] for new in selected}
        additions = [(*r, locations[r[2]]) for r in additions]
    else:
        plan_scopes = {}
    guards = [{'path': p.relative_to(root).as_posix(),
               'before_sha256': hashlib.sha256(texts[p].encode()).hexdigest(),
               'after_sha256': hashlib.sha256(t.encode()).hexdigest()}
              for p, t in changed.items()]
    metadata, rebases = inline_plan(root, texts, changed, pattern, {}, path_mappings=per_path)
    decoded_files = decoded_binding_plan(root, texts, changed, per_path, mapping)
    if decoded_files:
        print(f'decoded binding metadata: {len(decoded_files)} files', flush=True)
        metadata.update(decoded_files)
    metadata_guards = [{'path': p.relative_to(root).as_posix(),
        'before_sha256': hashlib.sha256(pair[0]).hexdigest(),
        'after_sha256': hashlib.sha256(pair[1]).hexdigest()}
        for p, pair in metadata.items()]
    # Preserve the legacy receipt map for ordinary batches. Reused addresses
    # cannot be represented by one old -> new map; their aliases and scopes are
    # explicit instead of silently choosing one overlay's name.
    legacy_map = {old: new for _, old, new, _ in proposed}
    if len(legacy_map) != len(proposed):
        legacy_map = None
    plan = {'status': 'UNVERIFIED', 'new_aliases': len(additions), 'files': guards,
            'metadata_files': metadata_guards, 'inline_rebases': rebases,
            'map': legacy_map, 'aliases': mapping, 'scopes': scopes, 'image_scopes': plan_scopes,
            'required': 'complete-TU object and dependency proof, row verification, final scoped gate and SLUS SHA-1'}
    print(f'data batch: {len(additions)} new aliases; {len(changed)} physical files; UNVERIFIED staging', flush=True)
    if a.dry_run:
        return plan
    if not additions and not changed and not metadata:
        if a.proof_log:
            Path(a.proof_log).write_text(json.dumps(plan, indent=2) + '\n')
        return plan
    journal = getattr(a, 'staging_journal', None) or N.JOURNAL
    journal_existed = journal.exists()
    own_names, own_journal = [], []   # exactly the rows this run adds: the undo removes these and nothing else (other tools may append meanwhile)
    try:
        rows = [('\t'.join(r) + '\n').encode() for r in additions]
        atomic_io.append_rows(N.NAMES, rows); own_names = rows
        for p, t in changed.items():
            p.write_bytes(t.encode())
        for p, pair in metadata.items():
            p.write_bytes(pair[1])
        for addr, old, new, evidence, *scope in additions:
            rec = dict(addr=addr, old=old, new=new, evidence=evidence,
                outcome='staged-unverified', data_batch=True,
                at=time.strftime('%Y-%m-%dT%H:%M:%SZ', time.gmtime()))
            N.append_jsonl(journal, rec); own_journal.append((json.dumps(rec, separators=(",", ":")) + "\n").encode())
        if a.proof_log:
            Path(a.proof_log).write_text(json.dumps(plan, indent=2) + '\n')
    except BaseException:
        for p in changed:
            p.write_bytes(texts[p].encode())
        for p, pair in metadata.items():
            p.write_bytes(pair[0])
        atomic_io.remove_rows(N.NAMES, own_names)
        atomic_io.remove_rows(journal, own_journal)
        if not journal_existed and journal.exists() and journal.stat().st_size == 0:
            journal.unlink(missing_ok=True)
        raise
    return plan
