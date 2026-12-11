#!/usr/bin/env python3
"""Try one plain C spelling at a time at the census's BYTES sites.

--dry-run compiles and reverses every trial. --apply keeps identical changes that
pass the debt check and appends measured differences to the census TSV. Provide
the census bytes_sites.tsv[.gz] to replay a fixed worklist, or omit it to use
the current tree. The report always covers the selected worklist.
"""
from __future__ import annotations

import argparse
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
from contextlib import contextmanager
import csv
from dataclasses import dataclass
from datetime import date
import difflib
import gzip
import json
import os
from pathlib import Path
import re
import signal
import subprocess
import sys
import tempfile

import cast_ast as ast
import cast_fold as fold
import tu_identity as identity

TOOLS = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS / 'lint'))
sys.path.insert(0, str(TOOLS / 'build'))
import affected
import debt_check as debt
import layout_compile_identity as compiler

TRIAL_COLUMNS = ('file', 'routine', 'occurrence', 'site_text', 'plain_spelling',
                 'unit_result', 'date', 'trial_id', 'method')
REPORT_COLUMNS = ('site', 'result', 'reason')
ADDRESS_LITERAL = re.compile(r'(?i)\b0x[89ab][0-9a-f]{7}[ul]*\b')
ADDRESS_IN_NAME = re.compile(r'(?i)(?<![0-9a-f])[89ab][0-9a-f]{7}(?![0-9a-f])')
SCALAR = re.compile(r'(?:(?:un)?signed )?(?:char|short|int|long)$')
UNSIGNED = {1: 'unsigned char', 2: 'unsigned short', 4: 'unsigned int'}


def normalize(text):
    return re.sub(r'\s+', '', text)


@dataclass(frozen=True)
class Site:
    file: str
    routine: str
    line: int
    occurrence: int
    statement: str

    @property
    def key(self):
        return self.file, normalize(self.statement), self.occurrence

    @property
    def label(self):
        file = ADDRESS_IN_NAME.sub('[address]', self.file)
        return f'{file}:{self.line}#{self.occurrence}'


@dataclass(frozen=True)
class Marker:
    site: Site
    start: int
    end: int
    comment: tuple[int, int]
    tokens: tuple


def markers(file, text):
    tokens = debt.c.lex(text)
    pairs, _ = debt.c.pairs_of(tokens)
    spans, _ = debt.exemption_markers(text, tokens, pairs)
    owners = {}
    for _, name, body, end, _ in debt.c.definitions(tokens, pairs):
        owners.update(dict.fromkeys(range(body, end + 1), tokens[name].value))
    occurrences = Counter()
    for comment, start, stop in spans:
        statement = ' '.join(token.value for token in tokens[start:stop])
        key = normalize(statement)
        occurrences[key] += 1
        lo = tokens[start].pos
        hi = tokens[stop - 1].pos + len(tokens[stop - 1].value)
        site = Site(file, owners.get(start, ''), text.count('\n', 0, lo) + 1, occurrences[key], statement)
        yield Marker(site, lo, hi, comment.span(), tuple(tokens[start:stop]))


def read_rows(path):
    op = gzip.open if path.suffix == '.gz' else open
    with op(path, 'rt', encoding='utf-8', newline='') as f:
        yield from csv.DictReader((line for line in f if not line.startswith('#')), delimiter='\t')


def from_row(row):
    return Site(row['file'], row.get('routine') or '', int(row.get('line') or 0),
                int(row.get('occurrence') or 1), row['site_text'])


def sources(root):
    paths = identity._git(root, 'ls-files', '-z', '--', 'src').decode().split('\0')
    return (file for file in paths if file.endswith('.c'))


def source_path(root, file):
    path = root / file
    if not file.startswith('src/') or '..' in Path(file).parts or path.suffix != '.c' \
            or path.resolve() != path:
        raise ValueError('expected a regular C source under src/')
    return path


def worklist(root, catalog):
    if catalog:
        return [from_row(row) for row in read_rows(catalog) if row['class'] == 'bytes_tag_untried']
    return [m.site for file in sources(root) for m in markers(file, source_path(root, file).read_text())]


def comment_edit(text, marker):
    lo, hi = marker.comment
    bol = text.rfind('\n', 0, lo) + 1
    eol = text.find('\n', hi)
    if eol >= 0 and not text[bol:lo].strip() and not text[hi:eol].strip():
        return bol, eol + 1, ''
    if eol >= 0 and not text[hi:eol].strip():
        return bol + len(text[bol:lo].rstrip()), eol, ''
    return lo, hi, ' '


# Words that open a declaration, and words that open a statement while looking like an identifier.
DECLARATION_WORDS = frozenset({'auto', 'char', 'const', 'double', 'enum', 'extern', 'float', 'int', 'long',
                               'register', 'short', 'signed', 'static', 'struct', 'typedef', 'union',
                               'unsigned', 'void', 'volatile'})
STATEMENT_WORDS = frozenset({'break', 'case', 'continue', 'default', 'do', 'else', 'for', 'goto', 'if',
                             'return', 'sizeof', 'switch', 'while'})


def declares(tokens):
    """True when a statement at the block's own level may declare a name.

    Conservative: a statement that opens with a declaration word, or with an identifier
    followed by another identifier or by '*', counts as a declaration."""
    depth, start = 0, True
    for i, token in enumerate(tokens):
        value = token.value
        if start and depth == 0 and value not in STATEMENT_WORDS:
            following = tokens[i + 1] if i + 1 < len(tokens) else None
            if value in DECLARATION_WORDS or (token.kind == 'id' and following is not None
                                              and (following.kind == 'id' or following.value == '*')):
                return True
        start = False
        if value in '([{':
            depth += 1
        elif value in ')]}':
            depth -= 1
        if depth == 0 and value in (';', '}', ':'):
            start = True
    return False


def holds_statements(text, pos):
    """True when the statement at `pos` sits in a statement list, not as the body of if/else/loops."""
    before = debt.c.lex(text[:pos])
    return not before or before[-1].value in (';', '{', '}', ':')


def unbraced(text, marker, lo, hi):
    """The block's statements without its braces, re-indented to the wrapper's column, or None."""
    body = text[lo + 1:hi]
    if not body.strip():
        return None
    lines = body.split('\n')
    if len(lines) == 1:
        return body.strip()
    bol = text.rfind('\n', 0, marker.start) + 1
    indent = text[bol:marker.start]
    content = lines[1:-1]
    if indent.strip() or lines[0].strip() or lines[-1].strip() or '\t' in body:
        return None
    filled = [line for line in content if line.strip()]
    cut = min(len(line) - len(line.lstrip(' ')) for line in filled)
    if cut < len(indent):
        return None
    return '\n'.join(indent + line[cut:] if line.strip() else '' for line in content)[len(indent):]


def unwrap_do(marker, text):
    """Replace `do { ... } while (0);` with its body.

    The braces go too when the block declares nothing and the wrapper stands in a statement
    list; otherwise (a declaration, an if/else/loop body, an empty block) the block keeps them."""
    tokens = marker.tokens
    values = [t.value for t in tokens]
    if values[:2] != ['do', '{'] or values[-6:] != ['}', 'while', '(', '0', ')', ';']:
        return None
    if {'break', 'continue'} & set(values):
        return None
    start, end = tokens[1].pos, tokens[-6].pos + 1
    if text[marker.start + 2:start].strip() or text[end:tokens[-5].pos].strip() \
            or '/*' in text[tokens[-5].pos:marker.end] or '//' in text[tokens[-5].pos:marker.end]:
        return None
    if not declares(tokens[2:-6]) and holds_statements(text, marker.start):
        plain = unbraced(text, marker, start, end - 1)
        if plain is not None:
            return plain
    return text[start:end]


def require_build_graph(root):
    """Refuse to compare without the build graph: the registry recipe lacks the linked assembler flags."""
    if compiler.production_recipes(root) is None:
        raise SystemExit(f'missing build graph {Path(root) / "build/.state/index.json"}: '
                         'build the tree first; the registry recipe lacks the linked assembler flags')


def desugared(node):
    info = node.get('type') or {}
    return info.get('desugaredQualType', info.get('qualType', ''))


def plain_type(unit, node):
    raw = desugared(node)
    if not raw or '(*' in raw or re.search(r'\b(?:const|volatile|restrict)\b', raw):
        return raw
    return unit.canon(raw)


def real_operand(node):
    """Peel value reads/parentheses, preserving real implicit conversions."""
    while ast.kids(node) and (node['kind'] == 'ParenExpr' or
                              node['kind'] == 'ImplicitCastExpr' and node.get('castKind') == 'LValueToRValue'):
        node = ast.kids(node)[0]
    return node


def replace_expr(unit, node, parents, text):
    """Scalar value casts in their declared conversion context, and exact pointer casts."""
    kind = node.get('kind')
    children = ast.kids(node)
    if kind == 'CStyleCastExpr' and children:
        child = real_operand(children[0])
        dest, src = plain_type(unit, node), plain_type(unit, child)
        scalar = SCALAR.fullmatch(dest) and SCALAR.fullmatch(src)
        # For (T)array the decay is part of the explicit cast in the AST.
        decayed = child['kind'] == 'ImplicitCastExpr' and child.get('castKind') in (
            'ArrayToPointerDecay', 'FunctionToPointerDecay')
        if decayed:
            child = ast.kids(child)[0]
            outer = node
            while (holder := parents.get(id(outer))) and holder['kind'] == 'ParenExpr':
                outer = holder
            if not holder or holder['kind'] in ('UnaryExprOrTypeTraitExpr', 'GenericSelectionExpr'):
                return None
        exact = dest and (scalar or '*' in dest) and dest == src and node.get('castKind') in (
            'NoOp', 'ArrayToPointerDecay', 'FunctionToPointerDecay')
        if not exact:
            outer = node
            while (parent := parents.get(id(outer))) and parent['kind'] in ('ImplicitCastExpr', 'ParenExpr'):
                outer = parent
            same_initializer = parent and parent['kind'] == 'VarDecl' and plain_type(unit, parent) == dest
            same_assignment = parent and parent['kind'] == 'BinaryOperator' and parent.get('opcode') == '=' \
                and ast.kids(parent)[1] is outer and plain_type(unit, ast.kids(parent)[0]) == dest
            if not scalar or not (same_initializer or same_assignment):
                return None
    elif kind == 'UnaryOperator' and node.get('opcode') == '*' and children:
        address = ast.strip_implicit(children[0])
        if address.get('kind') != 'UnaryOperator' or address.get('opcode') != '&':
            return None
        child = ast.kids(address)[0]
    else:
        return None
    outer_range, inner_range = ast.node_range(node, text), ast.node_range(child, text)
    if not outer_range or not inner_range or '/*' in text[outer_range[0]:inner_range[0]] \
            or '//' in text[outer_range[0]:inner_range[0]]:
        return None
    expression = text[slice(*inner_range)]
    if child['kind'] not in ast.POSTFIX_KINDS | {'ParenExpr'}:
        expression = '(' + expression + ')'
    return (*outer_range, expression)


def packed_member_access(unit, node, parents, text, temporary):
    """Replace a wider scalar access at a declared member with adjacent member accesses."""
    if node.get('kind') != 'UnaryOperator' or node.get('opcode') != '*':
        return None
    cast = ast.strip_implicit(ast.kids(node)[0])
    if cast['kind'] != 'CStyleCastExpr' or cast.get('castKind') != 'BitCast':
        return None
    address = ast.strip_implicit(ast.kids(cast)[0])
    if address['kind'] != 'UnaryOperator' or address.get('opcode') != '&':
        return None
    member = ast.strip_parens(ast.kids(address)[0])
    if member['kind'] != 'MemberExpr':
        return None
    base = ast.kids(member)[0]
    base_type = ast.C.qtype(base)
    arrow = member.get('isArrow')
    record = unit.record_of_pointer(base_type) if arrow else unit.T.record(base_type)
    if not record or unit.layouts.get(record, {}).get('kind') != 'struct' or not ast.pure(base) \
            or re.search(r'\bvolatile\b', desugared(base)):
        return None
    if record == 'SpriteFrameState' and member['name'] in {'tile_x', 'frame_index'}:
        return None
    start = ast.member_offset(unit, record, member['name'])
    narrow, wide = plain_type(unit, member), plain_type(unit, node)
    size, total = unit.size(narrow), unit.size(wide)
    if start is None or not SCALAR.fullmatch(narrow) or not SCALAR.fullmatch(wide) \
            or size not in UNSIGNED or total not in UNSIGNED or total < size \
            or fold.PAD.search(member['name']):
        return None
    # Every covered byte must belong to declared scalar members of this
    # aggregate. Include explicit reserved fields written by the old store.
    fields = []
    offset = start
    while offset < start + total:
        matches = [part for part in unit.layouts[record]['kids']
                   if part['off'] == offset and part['name'] and not part['bits']]
        if len(matches) != 1:
            return None
        field = matches[0]
        typ = field['type']
        width = unit.size(typ)
        if re.search(r'\b(?:const|volatile)\b', typ) or unit.volatile(typ) \
                or not SCALAR.fullmatch(unit.canon(typ)) or width not in UNSIGNED or offset + width > start + total:
            return None
        fields.append((field, offset - start, width))
        offset += width
    if fields[0][0]['name'] != member['name']:
        return None
    paths = [fold.member_text(unit, base, not arrow, field['name'], text) for field, _, _ in fields]
    span = ast.node_range(node, text)
    if not span or not all(paths):
        return None
    outer = node
    while (holder := parents.get(id(outer))) and holder['kind'] == 'ParenExpr':
        outer = holder
    if holder and holder['kind'] == 'ImplicitCastExpr' and holder.get('castKind') == 'LValueToRValue':
        parts = []
        for (field, offset, width), path in zip(fields, paths):
            if not unit.canon(field['type']).startswith('unsigned '):
                path = f'({UNSIGNED[width]}){path}'
            parts.append(f'(({UNSIGNED[total]}){path} << {8 * offset})' if offset else path)
        return (*span, f'(({wide})(' + ' | '.join(parts) + '))')
    if not holder or holder['kind'] != 'BinaryOperator' or holder.get('opcode') != '=':
        return None
    lhs, rhs = ast.kids(holder)
    above = parents.get(id(holder))
    if lhs is not outer or not above or above['kind'] != 'CompoundStmt':
        return None
    if any(x['kind'] in ('CallExpr', 'CompoundAssignOperator') or x.get('opcode') in ('=', '++', '--')
           for x, _ in ast.walk(rhs)):
        return None
    rhs_range, full = ast.node_range(rhs, text), ast.node_range(holder, text)
    if not rhs_range or not full:
        return None
    end = full[1]
    while end < len(text) and text[end] in ' \t':
        end += 1
    if text[end:end + 1] != ';':
        return None
    start = full[0]
    indent = ' ' * (start - text.rfind('\n', 0, start) - 1)
    value = text[slice(*rhs_range)]
    if len(fields) == 1:
        return start, end + 1, f'{paths[0]} = {value};'
    body = [f'{UNSIGNED[total]} {temporary} = {value};']
    body.extend(f'{path} = {temporary}' + (f' >> {offset * 8}' if offset else '') + ';'
                for (_, offset, _), path in zip(fields, paths))
    return start, end + 1, '{\n' + ''.join(indent + '    ' + line + '\n' for line in body) + indent + '}'


def typed_edits(root, physical_file, file, recipe, text, selected):
    unit, error = ast.clang_unit(root, physical_file, recipe)
    if unit is None or error:
        return None
    functions = {m.site.routine for m in selected}
    identifiers = {t.value for t in debt.c.lex(text) if t.kind == 'id'}
    temporary = 'packed_value'
    while temporary in identifiers:
        temporary += '_'
    result = []
    for rel, fn in unit.functions({file}):
        if fn['name'] not in functions:
            continue
        folds, _ = fold.scan_function(unit, rel, fn, store_width_only=False)
        result.extend((x['start'], x['end'], x['new']) for x in folds)
        nodes = list(ast.walk(fn))
        parents = {id(node): parent for node, parent in nodes}
        result.extend(edit for node, _ in nodes if (edit := replace_expr(unit, node, parents, text)))
        result.extend(edit for node, _ in nodes
                      if (edit := packed_member_access(unit, node, parents, text, temporary)))
    return result


def substitute(text, edits):
    for lo, hi, spelling in sorted(edits, reverse=True):
        text = text[:lo] + spelling + text[hi:]
    return text


def derive(marker, text, edits):
    if ADDRESS_LITERAL.search(marker.site.statement):
        return None, 'literal address requires a named binding and resolved assembly comparison'
    if marker.tokens[0].value == 'do':
        plain = unwrap_do(marker, text)
        if plain is None:
            return None, 'no safe removal of the control wrapper'
        return plain, 'replace single-pass loop with its body'
    if edits is None:
        return None, 'type information unavailable from the source AST'
    candidates = sorted({(lo, hi, new) for lo, hi, new in edits
                         if marker.start <= lo < hi <= marker.end}, key=lambda x: (x[0], -x[1]))
    chosen = []
    for lo, hi, new in candidates:
        if chosen and lo < chosen[-1][1]:
            continue
        chosen.append((lo - marker.start, hi - marker.start, new))
    if not chosen:
        return None, 'no plain spelling derived from the declared types and statement'
    plain = substitute(text[marker.start:marker.end], chosen)
    return plain, 'use declared type or typed member directly'


def trial_text(text, marker, plain):
    lo, hi, spelling = comment_edit(text, marker)
    if lo < marker.end and hi > marker.start:
        return None
    return substitute(text, [(marker.start, marker.end, plain), (lo, hi, spelling)])


@contextmanager
def staged_edit(root, file, old, new, saved):
    path = root / file
    state = path.stat()
    patch = difflib.unified_diff(old.splitlines(keepends=True), new.splitlines(keepends=True),
                                 'a/' + file, 'b/' + file)
    saved.write_text(''.join(patch))
    try:
        identity._git(root, 'apply', '--whitespace=nowarn', str(saved))
        os.chmod(path, state.st_mode)
        yield
    finally:
        if path.read_bytes() == new.encode():
            identity._git(root, 'apply', '-R', '--whitespace=nowarn', str(saved))
        os.chmod(path, state.st_mode)
        os.utime(path, ns=(state.st_atime_ns, state.st_mtime_ns))
        if path.read_bytes() != old.encode():
            raise RuntimeError(f'trial did not restore {file}')


def executable_sections(raw):
    facts = affected.elf_facts(raw)
    return {name: sect['data'] for name, sect in facts['sections'].items() if sect['flags'] & 4}


def capture_tu(root, file, recipe):
    sections = {}
    hashes = compiler.capture_one(root, file, recipe,
                                  observe_object=lambda name, raw: sections.update({name: executable_sections(raw)}))
    return hashes, sections


def instruction_difference(before, after):
    """First differing instruction offset within the first changed executable section."""
    for recipe in sorted(before.keys() | after.keys(), key=lambda key: key or ''):
        left, right = before.get(recipe, {}), after.get(recipe, {})
        for section in sorted(left.keys() | right.keys()):
            a, b = left.get(section, b''), right.get(section, b'')
            if a != b:
                byte = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
                return section, byte - byte % 4
    return None


def compare(root, units, physical, baseline):
    changed, difference = False, None
    for file in units:
        old_hash, old_sections = baseline[file]
        new_hash, new_sections = capture_tu(root, file, physical[file])
        _, identical = identity.verdict(old_hash, new_hash, ignore_local_labels=True)
        changed |= not identical
        if not identical and difference is None:
            offset = instruction_difference(old_sections, new_sections)
            if offset:
                difference = (file, *offset)
    return changed, difference


def debt_counts(root, file, text, cache):
    macros = debt.include_macro_events(root, root / file, text, cache)
    row = debt.analyze(file, text, macro_casts=True, header_events=macros)
    if row['errors']:
        raise ValueError('source debt scan refused')
    result = {name: Counter(r['counts']) + Counter(file_macro_casts=r['macro_casts'].get('macro_casts', 0),
                                                  header_macro_casts=r['header_macro_casts'].get('casts', 0))
              for name, r in row['scopes'].items()}
    for site in row['integer_pointer_casts']:
        result[site['function']]['integer_casts_of_pointers'] += 1
    result['<global>']['fixed_width_copy_lines'] = len(debt.fixed_width_copy_lines(text))
    return result


def debt_rises(before, after):
    return sorted({kind for scope, counts in after.items() for kind in counts - before.get(scope, Counter())})


def publishable(text):
    return not ADDRESS_IN_NAME.search(text) and not ADDRESS_LITERAL.search(text) and not any(
        t.kind == 'literal' and '"' in t.value for t in debt.c.lex(text))


def compare_site(root, file, original, replacement, units, physical, baseline, saved):
    try:
        for unit in units:
            if unit not in baseline:
                baseline[unit] = capture_tu(root, unit, physical[unit])
    except (OSError, ValueError):
        return 'error', 'registered baseline compile refused'
    with staged_edit(root, file, original, replacement, saved):
        try:
            changed, difference = compare(root, units, physical, baseline)
        except (OSError, ValueError):
            return 'error', 'registered trial compile refused'
    if difference:
        unit, section, offset = difference
        unit = ADDRESS_IN_NAME.sub('[address]', unit)
        section = ADDRESS_IN_NAME.sub('[address]', section)
        return 'upheld', f'{unit} {section}+0x{offset:X}'
    if changed:
        return 'open', 'object or assembly differs without a changed instruction offset'
    return 'identical', f'{len(units)} registered TU(s) identical'


def trial_file(root, file, selected, known, units, physical, saved, apply):
    path = source_path(root, file)
    if not path.is_file():
        return [(site, 'missing', 'catalog source no longer exists', None) for site in selected]
    original = path.read_text()
    live = list(markers(file, original))
    by_key = {m.site.key: m for m in live}
    active = [by_key[s.key] for s in selected if s.key in by_key and s.key not in known]
    typed = [m for m in active if m.tokens[0].value != 'do' and not ADDRESS_LITERAL.search(m.site.statement)]
    # Parse the named source as well as included fragments in its physical consumers.
    # Use the latter when the fragment is not self-contained.
    edits = typed_edits(root, file, file, physical.get(file), original, typed) if typed and units else []
    if not edits and typed and file not in physical:
        for consumer in units:
            edits = typed_edits(root, consumer, file, physical[consumer], original, typed)
            if edits:
                break
    baseline, macro_cache, rows = {}, {}, []
    accepted = []
    duplicate = Counter(normalize(m.site.statement) for m in live)
    # Delete a matching suffix of identical statement keys from the highest
    # occurrence down so no retained census row is renumbered.
    for site in sorted(selected, key=lambda site: -site.occurrence):
        marker = by_key.get(site.key)
        if marker is None:
            rows.append((site, 'absent', 'catalog statement no longer has this tag', None))
            continue
        if site.key in known:
            rows.append((site, 'tried', 'existing upheld census row', None))
            continue
        plain, reason = derive(marker, original, edits)
        if plain is None or not units:
            rows.append((site, 'open', reason if units else 'no registered compilation consumer', None))
            continue
        replacement = trial_text(original, marker, plain)
        if replacement is None or any(
                other is not marker and (marker.start < other.comment[1] and other.comment[0] < marker.end
                or marker.start < other.end and other.start < marker.end) for other in live):
            rows.append((site, 'open', 'overlapping BYTES markers', None))
            continue
        result, detail = compare_site(root, file, original, replacement, units, physical, baseline, saved)
        ledger = None
        if result == 'identical':
            # Removing an earlier duplicate would renumber the later census keys.
            if site.occurrence != duplicate[normalize(site.statement)]:
                result, detail = 'open', 'identical spelling would renumber a remaining duplicate census key'
            else:
                before = debt_counts(root, file, original, macro_cache)
                after = debt_counts(root, file, replacement, macro_cache)
                rises = debt_rises(before, after)
                if rises:
                    result, detail = 'open', 'identical spelling exposes counted debt in ' + ', '.join(rises)
                else:
                    result = 'dropped' if apply else 'would_drop'
                    duplicate[normalize(site.statement)] -= 1
                    accepted.extend([(marker.start, marker.end, plain), comment_edit(original, marker)])
        elif result == 'upheld':
            if all(map(publishable, (site.file, site.routine, site.statement, plain))):
                ledger = (site, ' '.join(t.value for t in debt.c.lex(plain)), detail)
            else:
                result, detail = 'open', 'instruction offset measured. Census row contains restricted source text'
        rows.append((site, result, f'{reason}. {detail}', ledger))
    if accepted:
        combined = substitute(original, accepted)
        with staged_edit(root, file, original, combined, saved):
            try:
                changed, _ = compare(root, units, physical, baseline)
            except (OSError, ValueError):
                changed = True
        if changed:
            return [(s, 'open', 'individually identical edit fails the combined TU check', None)
                    if r in ('dropped', 'would_drop') else (s, r, why, ledger) for s, r, why, ledger in rows]
        if apply:
            mode = path.stat().st_mode
            identity._git(root, 'apply', '--whitespace=nowarn', str(saved))
            os.chmod(path, mode)
    return sorted(rows, key=lambda row: (row[0].line, row[0].occurrence))


def append_trials(path, trials, existing):
    new = [(s, plain, method) for s, plain, method in trials if s.key not in existing]
    today = date.today().isoformat()
    ids = Counter()
    for row in existing.values():
        trial_id = row.get('trial_id', '')
        if trial_id.startswith(f'bytes-{today}-') and trial_id.rsplit('-', 1)[-1].isdigit():
            ids[row['file']] = max(ids[row['file']], int(trial_id.rsplit('-', 1)[-1]))
    with path.open('a', newline='', encoding='utf-8') as stream:
        writer = csv.writer(stream, delimiter='\t', lineterminator='\n')
        if stream.tell() == 0:
            writer.writerow(TRIAL_COLUMNS)
        for site, plain, method in new:
            ids[site.file] += 1
            row = (site.file, site.routine, site.occurrence, site.statement, plain, 'upheld', today,
                   f'bytes-{today}-{ids[site.file]}', 'registered TU. First differing instruction ' + method)
            writer.writerow(row)
            existing[site.key] = dict(zip(TRIAL_COLUMNS, row))


def scope_stamp(root):
    inputs = ('src', 'include', 'config', 'ledger')
    if identity._git(root, 'diff', '--name-only', 'HEAD', '--', *inputs):
        return None
    if identity._git(root, 'ls-files', '--others', '--exclude-standard', '--', *inputs):
        return None
    return identity._git(root, 'rev-parse', *(f'HEAD:{p}' for p in inputs)).decode().splitlines()


def dependency_scope(root, files, physical, workers, cache=None):
    stamp = scope_stamp(root) if cache else None
    if stamp and cache.is_file():
        data = json.loads(cache.read_text())
        if data['stamp'] == stamp and files <= data['scopes'].keys():
            return {file: data['scopes'][file] for file in files}
    quoted, compiled = identity.proof_sets(root, files, physical, workers)
    scopes = {file: sorted(quoted[file] | compiled[file]) for file in files}
    if stamp:
        cache.write_text(json.dumps(dict(stamp=stamp, scopes=scopes)) + '\n')
    return scopes


def run_file(args):
    return trial_file(*args)


@contextmanager
def trial_results(root, selected, scopes, physical, known, args, scratch):
    files = sorted(selected)
    consumers = [tu for file in files for tu in scopes[file]]
    # Simultaneous edits are independent only when their complete TU sets
    # do not intersect. Each worker uses its own reversible patch.
    jobs = [(root, file, selected[file], known, scopes[file],
             {tu: physical[tu] for tu in scopes[file]}, Path(scratch) / f'{i}.patch', args.apply)
            for i, file in enumerate(files)]
    if args.workers == 1 or len(consumers) != len(set(consumers)):
        yield map(run_file, jobs)
        return
    compiler.production_recipes(root)
    with ProcessPoolExecutor(max_workers=args.workers) as pool:
        yield pool.map(run_file, jobs)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument('--dry-run', action='store_true')
    mode.add_argument('--apply', action='store_true')
    parser.add_argument('--root', type=Path, default=TOOLS.parent)
    parser.add_argument('--sites', type=Path, help='v6 bytes_sites.tsv or bytes_sites.tsv.gz')
    parser.add_argument('--known-trials', type=Path, action='append', default=[])
    parser.add_argument('--trial-table', type=Path, required=True, help='append-only TSV of new upheld rows')
    parser.add_argument('--report', type=Path, required=True)
    parser.add_argument('--scratch', type=Path, required=True)
    parser.add_argument('--scope-cache', type=Path, help='reuse the dependency scan of a clean input tree')
    parser.add_argument('--workers', type=int, choices=range(1, 5), default=4)
    args = parser.parse_args(argv)
    root = args.root.resolve()
    if args.report.resolve() == args.trial_table.resolve():
        parser.error('report and trial table must be separate')
    known, needs_removal = {}, set()
    for table in [*args.known_trials, args.trial_table]:
        if table.exists():
            for row in read_rows(table):
                key = from_row(row).key
                if row['unit_result'] == 'upheld':
                    known[key] = row
                elif row['unit_result'] == 'plain_identical':
                    needs_removal.add(key)
        elif table != args.trial_table:
            parser.error(f'missing known trials table: {table}')
    for key in needs_removal:
        known.pop(key, None)
    selected = defaultdict(list)
    for site in worklist(root, args.sites):
        selected[site.file].append(site)
    require_build_graph(root)
    physical, _ = compiler.recipes(root)
    print(f'Scanning dependency closure for {sum(map(len, selected.values()))} sites in {len(selected)} files', flush=True)
    scopes = dependency_scope(root, set(selected), physical, args.workers, args.scope_cache)
    args.scratch.mkdir(parents=True, exist_ok=True)
    args.report.parent.mkdir(parents=True, exist_ok=True)
    if args.apply:
        args.trial_table.parent.mkdir(parents=True, exist_ok=True)
        append_trials(args.trial_table, [], known)
    counts = Counter()
    previous = {row['site']: row for row in read_rows(args.report)} if args.report.exists() else {}
    with tempfile.TemporaryDirectory(prefix='bytes-trials-', dir=args.scratch) as scratch, \
            args.report.open('w', newline='', encoding='utf-8') as stream, \
            trial_results(root, selected, scopes, physical, known, args, scratch) as results:
        out = csv.writer(stream, delimiter='\t', lineterminator='\n')
        out.writerow(REPORT_COLUMNS)
        for i, rows in enumerate(results, 1):
            if args.apply:
                append_trials(args.trial_table, [ledger for _, _, _, ledger in rows if ledger], known)
            for site, result, reason, _ in rows:
                prior = previous.get(site.label)
                if prior and (result, prior['result']) in {('absent', 'dropped'), ('tried', 'upheld')}:
                    result, reason = prior['result'], prior['reason']
                out.writerow((site.label, result, reason))
                counts[result] += 1
            stream.flush()
            if i % 20 == 0:
                print(f'{i}/{len(selected)} files: {dict(counts)}', flush=True)
    print(dict(counts), flush=True)
    return int(bool(counts['error'] or counts['missing']))


def terminate(signum, _frame):
    raise SystemExit(128 + signum)


if __name__ == '__main__':
    signal.signal(signal.SIGTERM, terminate)
    sys.exit(main())
