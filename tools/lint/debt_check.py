#!/usr/bin/env python3
"""Per-function lexical readability debt ratchet; no compiler or game build needed."""
from __future__ import annotations

import argparse
from collections import Counter, defaultdict
import csv
import hashlib
import json
import os
from pathlib import Path
import re
import sys

TOOLS = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS / 'readability'))
import score as c
sys.path.insert(0, str(TOOLS / 'typing'))
from union_census import aggregates, after_brace

SCHEMA = 3
CLASSES = ('local_externs', 'generated_layouts', 'm2c_macros', 'goto',
           'volatile', 'pointer_casts', 'sign_views')
GENERATED = re.compile(r'^S_(?:func_)?[0-9A-Fa-f]{8}(?:_\w+)?$')
# A marker annotates one adjacent statement or declaration; on a control statement it exempts only the
# condition, not the braced arm. It never exempts the enclosing function just because it contains a marker.
MARKER = re.compile(r'^/\* BYTES: [^\n]+ \*/$')
OTHER_VIEW = {'whole', 'halves', 'signed_bytes'}
GENERIC_INDEX = re.compile(r'(?:(?:->|\.)\s*(?:b|sb|h|sh|w|sw|bytes|signed_bytes|signed_halves|Ints)|\bInts)\s*\[')
# Named signedness member views (unsigned_parts, signed_halves, ...) that pointer puns turn into.
NAMED_SIGN_VIEW = re.compile(r'(?:un)?signed_\w+')
ADDRESS_NAME = re.compile(r'[0-9A-Fa-f]{8}')
# Report-only split of local_externs (--summary): what waits on naming (address-named D_/func_ symbols) and
# what waits on headers (named data and functions).
ADDRESS_SYMBOL = re.compile(r'^(?:D|func)_[0-9A-Fa-f]{8}')
# Fixed-width copy lines (report only): the lines of code (comments and preprocessor lines blanked) in src/ and
# include/ that name memcpy or __builtin_memcpy before a parenthesis, calls and declarations alike. A fixed-width copy
# between objects of different declared types is a pun carrier (ruling of 4 Dec); the declared types are not resolved,
# so the count is an upper bound of pun carriers.
FIXED_WIDTH_COPY = re.compile(r'\b(?:__builtin_)?memcpy\s*\(')


def fixed_width_copy_lines(text):
    """Line numbers of code lines that call or declare memcpy/__builtin_memcpy (comments and # lines blanked, lines kept)."""
    code = re.sub(r'/\*.*?\*/', lambda m: '\n' * m.group(0).count('\n'), text, flags=re.S)
    code = re.sub(r'//[^\n]*', '', code)
    return [n for n, line in enumerate(code.splitlines(), 1)
            if not line.lstrip().startswith('#') and FIXED_WIDTH_COPY.search(line)]


EXTERN_SPLIT = ('named_data', 'named_functions', 'D_data', 'func_functions', 'mixed')
INTEGER_TYPES = {
    's8': ('signed', 8), 'u8': ('unsigned', 8),
    's16': ('signed', 16), 'u16': ('unsigned', 16),
    's32': ('signed', 32), 'u32': ('unsigned', 32),
    's64': ('signed', 64), 'u64': ('unsigned', 64),
    'int8_t': ('signed', 8), 'uint8_t': ('unsigned', 8),
    'int16_t': ('signed', 16), 'uint16_t': ('unsigned', 16),
    'int32_t': ('signed', 32), 'uint32_t': ('unsigned', 32),
    'int64_t': ('signed', 64), 'uint64_t': ('unsigned', 64),
    'char': ('signed', 8), 'signed char': ('signed', 8), 'unsigned char': ('unsigned', 8),
    'short': ('signed', 16), 'int': ('signed', 32),
    'unsigned short': ('unsigned', 16), 'unsigned int': ('unsigned', 32),
    'signed short': ('signed', 16), 'signed int': ('signed', 32),
}


def union_fields(tokens, pairs, opening):
    """Simple immediate members of one union; nested records are separate sites."""
    close = pairs[opening]
    fields, start, i = [], opening + 1, opening + 1
    while i < close:
        if tokens[i].value in {'{', '(', '['} and i in pairs:
            i = pairs[i] + 1
            continue
        if tokens[i].value == ';':
            part = tokens[start:i]
            declarator_end = next((j for j, t in enumerate(part) if t.value == '['), len(part))
            ids = [j for j, token in enumerate(part[:declarator_end]) if token.kind == 'id']
            function_pointer = next((j + 2 for j in range(len(part) - 3)
                                     if [t.value for t in part[j:j + 4]] == ['(', '*', part[j + 2].value, ')']
                                     and part[j + 2].kind == 'id'), None)
            simple = not any(t.value in {'{', '}', '(', ')', ','} for t in part)
            if len(ids) >= 2 and (simple or function_pointer is not None):
                name_index = function_pointer if function_pointer is not None else ids[-1]
                name = part[name_index].value
                type_words = [t.value for t in part[:name_index] if t.kind == 'id'
                              and t.value not in {'const', 'volatile', 'restrict'}]
                if type_words:
                    fields.append((name, ' '.join(type_words),
                                   tuple(t.value for t in part[:name_index] + part[name_index + 1:])))
            start = i + 1
        i += 1
    return fields


def union_definition_count(tokens, pairs):
    """Count braced union definitions, including pointer and nested unions."""
    count = 0
    for i, token in enumerate(tokens):
        if token.value != 'union':
            continue
        opening = i + 1
        if opening < len(tokens) and tokens[opening].kind == 'id':
            opening += 1
        if opening < len(tokens) and tokens[opening].value == '{' and opening in pairs:
            count += 1
    return count


def generic_index_views(text):
    """Count indexed anonymous scratch/record views in code, not comments or literals."""
    clean = c.LEX.sub(lambda m: re.sub(r'[^\n]', ' ', m.group())
                      if m.lastgroup in {'comment', 'directive', 'literal'} else m.group(), text)
    return len(GENERIC_INDEX.findall(clean))


def check_union_inventory(current, tracked, baseline):
    """Validate physical definitions, ledger history, and the no-growth baseline."""
    current_ids = [row['id'] for row in current]
    tracked_ids = [row['id'] for row in tracked]
    baseline_ids = baseline.get('ids')
    problems = []
    if len(set(current_ids)) != len(current_ids):
        problems.append('census contains duplicate ids')
    if len(set(tracked_ids)) != len(tracked_ids):
        problems.append('ledger contains duplicate ids')
    if (type(baseline.get('count')) is not int or baseline['count'] < 0
            or not isinstance(baseline_ids, list)
            or any(not isinstance(id_, str) for id_ in baseline_ids)):
        return problems + ['invalid union baseline count or ids']
    if len(baseline_ids) != baseline['count']:
        problems.append(f'union baseline ids length {len(baseline_ids)} != count {baseline["count"]}')
    if len(set(baseline_ids)) != len(baseline_ids):
        problems.append('union baseline contains duplicate ids')
    live = set(current_ids)
    baseline_set = set(baseline_ids)
    tracked_by_id = {row['id']: row for row in tracked}
    for missing in sorted(live - set(tracked_ids)):
        problems.append(f'untracked union: {missing}')
    for row in current:
        old = tracked_by_id.get(row['id'])
        if old and old.get('members') != row['members']:
            problems.append(f'stale union members: {row["id"]}')
        if old and old.get('status') == 'retired':
            problems.append(f'retired union definition still present: {row["id"]}' if row['id'] in baseline_set
                            else f'retired union reintroduced: {row["id"]}')
    if len(current) > baseline['count']:
        problems.append(f'union count {len(current)} > baseline {baseline["count"]}')
    for row in current:
        if row['id'] not in baseline_set:
            old = tracked_by_id.get(row['id'], {})
            if old.get('status') != 'proven' or 'UNION:' not in old.get('evidence', ''):
                problems.append(f'new union lacks same-object proof: {row["id"]}')
    for row in tracked:
        status = row.get('status')
        if status not in {'proven', 'unproven', 'retire_candidate', 'retired'}:
            problems.append(f'bad union status: {row["id"]}')
        if row['id'] not in live and status != 'retired':
            problems.append(f'orphan non-retired ledger row: {row["id"]} (its union definition is gone: '
                            f'{RETIRE_ABSENT_FIELD})')
    return problems


# the ledger tool that retires the row of a union whose definition is gone (never a hand edit of the ledger)
RETIRE_ABSENT_FIELD = ("python3 tools/typing/union_census.py --out ledger/unions.jsonl --retire-absent-field ID "
                       "'what replaced it'")


def orphan_summary(problems):
    """One closing line for the orphan rows of check_union_inventory: the command first (the preflight shows only
    a failing step's last line, cut at 300 characters), then the first row's id; None without orphans."""
    orphans = [p.split(': ', 1)[1].split(' (', 1)[0] for p in problems if p.startswith('orphan non-retired')]
    if not orphans:
        return None
    return (f'{len(orphans)} orphan union ledger row(s) whose union definition is gone: retire each with '
            f'`{RETIRE_ABSENT_FIELD}`; first ID: {orphans[0]}')


def points(type_tokens):
    """A star outside square brackets: `s16 v[2 * 4]` is an array."""
    depth = 0
    for value in type_tokens:
        depth += (value == '[') - (value == ']')
        if value == '*' and not depth:
            return True
    return False


def union_sites(rel, text, tokens=None, pairs=None):
    """Signedness unions and bad-label sites in one physical C/header file."""
    tokens = c.lex(text) if tokens is None else tokens
    pairs = c.pairs_of(tokens)[0] if pairs is None else pairs
    signedness, bad = [], []
    identities = Counter()
    definitions = aggregates(tokens, pairs)
    by_start = {row['start']: row for row in definitions}
    for i, token in enumerate(tokens):
        if token.value != 'union':
            continue
        opening = i + 1
        if opening < len(tokens) and tokens[opening].kind == 'id':
            opening += 1
        if opening >= len(tokens) or tokens[opening].value != '{' or opening not in pairs:
            continue
        fields = union_fields(tokens, pairs, opening)
        if not fields:
            continue
        typed = [(name, INTEGER_TYPES.get(type_name), type_tokens)
                 for name, type_name, type_tokens in fields]
        # A pointer has no signedness: `char *text` beside `u8 bytes[4]` is no signed and unsigned view of one value.
        widths = {pair for _, pair, type_tokens in typed if pair and not points(type_tokens)}
        if any(('signed', width) in widths and ('unsigned', width) in widths
               for _, width in widths):
            signedness.append(text.count('\n', 0, token.pos) + 1)
        reasons = []
        for name, pair, type_tokens in typed:
            if name == 's' and pair and pair[0] == 'unsigned':
                reasons.append('unsigned_s')
            if name == 'u' and pair and pair[0] == 'signed':
                reasons.append('signed_u')
            if name in {'s', 'u'} and '*' in type_tokens and pair is None:
                reasons.append('pointer_' + name)
        types = [type_tokens for _, _, type_tokens in typed]
        if len(types) != len(set(types)):
            reasons.append('duplicate_type')
        pointer_types = [type_tokens for _, _, type_tokens in typed if '*' in type_tokens]
        if len(pointer_types) > 1 and len(set(pointer_types)) > 1:
            reasons.append('pointer_pun')
        aggregate = by_start[i]
        ancestors = []
        parent = min((row for row in definitions if row['body'] < i < row['end']),
                     key=lambda row: row['end'] - row['body'], default=None)
        while parent is not None:
            ancestors.append(parent)
            parent = min((row for row in definitions
                          if row['body'] < parent['start'] < row['end']),
                         key=lambda row: row['end'] - row['body'], default=None)
        ancestors.reverse()
        standalone_type = i > 0 and tokens[i - 1].value == 'typedef'
        owner = next((row['name'] for row in ancestors if row['name']),
                     (aggregate['name'] if standalone_type else None) or Path(rel).stem)
        field_name = after_brace(tokens, aggregate['end']) or aggregate['name'] or '<anonymous>'
        path = '.'.join([after_brace(tokens, row['end']) or row['name']
                         for row in ancestors[1:] if after_brace(tokens, row['end']) or row['name']]
                        + [field_name])
        # Owner and member path survive retirements of unrelated same-named fields.
        identity = f'{owner}.{path}'
        identities[identity] += 1
        if reasons:
            site = f'{rel}::{identity}#{identities[identity]}'
            bad.append(dict(site=site, file=rel, line=text.count('\n', 0, token.pos) + 1,
                            reasons=sorted(set(reasons))))
    return signedness, bad


def typedef_view_sites(tokens, pairs):
    """Simple braced struct/union typedefs; return alias and declaration span."""
    out = []
    for i, token in enumerate(tokens):
        if token.value != 'typedef' or i + 1 >= len(tokens) or tokens[i + 1].value not in {'struct', 'union'}:
            continue
        opening = i + 2
        if opening < len(tokens) and tokens[opening].kind == 'id':
            opening += 1
        if opening >= len(tokens) or tokens[opening].value != '{' or opening not in pairs:
            continue
        after = c.suffix_end(tokens, pairs, pairs[opening] + 1)
        if after + 1 < len(tokens) and tokens[after].kind == 'id' and tokens[after + 1].value == ';':
            out.append((tokens[after].value, tokens[i + 1].value, i, after + 2))
    return out


def end_of_site(tokens, pairs, start):
    """Exclusive end of the following statement, declaration, or control arm.

    A marker above an if/while/for/switch names a site in its condition: the span ends with the condition, so the
    body's own debt (casts, gotos, externs) is still counted."""
    i = start
    if tokens[start].value in {'if', 'while', 'for', 'switch'} and start + 1 in pairs and tokens[start + 1].value == '(':
        return pairs[start + 1] + 1
    while i < len(tokens):
        v = tokens[i].value
        if v == '{' and i in pairs:
            i = pairs[i] + 1
            # Include the condition of a do/while(0) statement, or struct alias.
            if tokens[start].value != 'do' and tokens[start].value not in {'typedef', 'struct', 'union', 'enum'}:
                return i
        elif v in {'(', '['} and i in pairs:
            i = pairs[i] + 1
        elif v == ';':
            return i + 1
        elif v == '}':
            return i
        else:
            i += 1
    return i


def exemption_markers(text, tokens, pairs):
    """Map exact BYTES comment matches to token spans; trailing comments bind backwards."""
    spans, errors = [], []
    positions = [t.pos for t in tokens]
    from bisect import bisect_left
    for m in c.LEX.finditer(text):
        if m.lastgroup != 'comment' or not re.search(r'\bBYTES:', m[0]):
            continue
        if not MARKER.fullmatch(m[0]):
            errors.append('BYTES marker must be /* BYTES: <one-line reason> */')
            continue
        following = bisect_left(positions, m.end())
        line_start = text.rfind('\n', 0, m.start()) + 1
        previous = following - 1
        if previous >= 0 and tokens[previous].pos >= line_start and tokens[previous].value == ':':
            # A trailing case/default marker describes the label value itself.
            start = previous
            while start > 0 and tokens[start].value not in {'case', 'default', ';', '{', '}'}:
                start -= 1
            end = following
        elif previous >= 0 and tokens[previous].pos >= line_start and tokens[previous].value == ';':
            # Locate the start of this complete preceding statement. The marker
            # is on its line; declarations/expressions may begin on earlier lines.
            start = previous
            while start > 0:
                v = tokens[start - 1].value
                if v in {';', '{', '}'}:
                    break
                if v in {')', ']'} and start - 1 in pairs:
                    start = pairs[start - 1]
                else:
                    start -= 1
            end = following
        else:
            start = following
            end = end_of_site(tokens, pairs, start) if start < len(tokens) else start
        if start == end:
            errors.append('BYTES marker has no adjacent code site')
        else:
            spans.append((m, start, end))
    return spans, errors


def exemptions(text, tokens, pairs):
    """Return the token spans covered by BYTES comments."""
    markers, errors = exemption_markers(text, tokens, pairs)
    return [(start, end) for _, start, end in markers], errors


def declaration_sites(tokens, pairs, definitions):
    """TU-local extern declarations, including unqualified file-scope prototypes.

    Explicit externs at block scope also count. Static/typedef declarations and
    actual definitions are excluded. This is a lexical ownership candidate,
    not proof of which folder owns the declaration.
    """
    sites = set()
    headers = {i for start, name, body, end, style in definitions for i in range(start, body)}
    for i, t in enumerate(tokens):
        if t.value != 'extern' or i in headers:
            continue
        # An initialized extern object is a definition, as is an extern
        # function body. Mixed declarations count once if any declarator
        # still needs a header declaration: extern int declared, defined = 1;
        j, initialized, candidate = i + 1, False, False
        while j < len(tokens):
            value = tokens[j].value
            if value in {',', ';'}:
                candidate |= not initialized
                initialized = False
                if value == ';':
                    break
            elif value == '=':
                initialized = True
            elif value in {'(', '[', '{'} and j in pairs:
                j = pairs[j]
            j += 1
        if candidate:
            sites.add(i)
    function_ranges = {start: end for start, name, body, end, style in definitions}
    i, start = 0, 0
    while i < len(tokens):
        if i in function_ranges:
            i = function_ranges[i] + 1
            start = i
            continue
        value = tokens[i].value
        if value == '{' and i in pairs:
            i = pairs[i] + 1
            continue
        if value == ';':
            statement = tokens[start:i]
            values = {t.value for t in statement}
            if not values & {'static', 'typedef', 'extern', '='}:
                for j in range(start + 2, i):
                    if (tokens[j].value == '(' and tokens[j - 1].kind == 'id'
                            and tokens[j - 1].value not in c.NONCALL
                            and tokens[j + 1].value != '*'
                            and j in pairs and pairs[j] < i):
                        sites.add(start)
                        break
            start = i + 1
        i += 1
    return sorted(sites)


def site_declarators(tokens, pairs, start):
    """[(name, is_function, initialised)] of the declaration statement starting at token `start`: a
    declarator whose identifier is followed by a parameter list is a function; `(*name)(...)`, arrays and
    plain objects are data."""
    out, j = [], start
    while j < len(tokens):
        last_id, name, function, initialised = None, None, False, False
        while j < len(tokens) and tokens[j].value not in {',', ';'}:
            value = tokens[j].value
            if value == '(' and j in pairs and last_id in {'__attribute__', '__asm__', 'asm'}:
                j = pairs[j] + 1
                continue
            if name is None and value == '(' and j in pairs:
                inner = tokens[j + 1:pairs[j]]
                if inner and inner[0].value == '*':
                    ids = [t.value for t in inner if t.kind == 'id']
                    name = ids[-1] if ids else None
                else:
                    name, function = last_id, last_id is not None
                j = pairs[j] + 1
                continue
            if name is None and value in {'[', '='}:
                name = last_id
            if value == '=':
                initialised = True
            if value in {'(', '[', '{'} and j in pairs:
                j = pairs[j] + 1
                continue
            if tokens[j].kind == 'id' and value != 'extern':
                last_id = value
            j += 1
        if name is None:
            name = last_id
        if name:
            out.append((name, function, initialised))
        if j >= len(tokens) or tokens[j].value == ';':
            break
        j += 1
    return out


def extern_split_kind(tokens, pairs, start):
    """EXTERN_SPLIT class of one local_externs site (its uninitialised declarators; several kinds: mixed)."""
    kinds = set()
    for name, function, initialised in site_declarators(tokens, pairs, start):
        if initialised:
            continue
        address = bool(ADDRESS_SYMBOL.match(name))
        kinds.add(('func_functions' if address else 'named_functions') if function else
                  ('D_data' if address else 'named_data'))
    return kinds.pop() if len(kinds) == 1 else 'mixed'


# ------------------------------------------------------------------ opt-in: casts hidden in file-local macros
# Report only (--macro-casts): never part of CLASSES, the ratchet or the baseline.  score.lex drops
# preprocessor directives, so a cast written in a #define body is counted nowhere; this mode expands every
# use of a file-local macro (parameters substituted by the argument text, nested file-local macros followed
# to MACRO_DEPTH) and counts the pointer casts the body contributes at that use site.  Casts spelled in the
# arguments are not counted again (the argument text is already counted at the use site).
DEFINE = re.compile(r'^[ \t]*#[ \t]*define[ \t]+([A-Za-z_]\w*)(\(([^)]*)\))?(.*)$', re.S)
UNDEF = re.compile(r'^[ \t]*#[ \t]*undef[ \t]+([A-Za-z_]\w*)')
INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]+[<"]([^>"]+)[>"]')
MACRO_DEPTH = 8


def macro_events(text):
    """[(position, name, params or None, body)] in file order; body None for #undef."""
    events = []
    for m in c.LEX.finditer(text):
        if m.lastgroup != 'directive':
            continue
        d = DEFINE.match(m[0])
        if d:
            params = None if d.group(2) is None else [p.strip() for p in d.group(3).split(',') if p.strip()]
            events.append((m.start(), d.group(1), params, d.group(4).replace('\\\n', ' ').strip()))
        else:
            u = UNDEF.match(m[0])
            if u:
                events.append((m.start(), u.group(1), None, None))
    return events


def directive_events(text):
    """Macro and include directives in lexical order (without evaluating #if)."""
    for m in c.LEX.finditer(text):
        if m.lastgroup != 'directive':
            continue
        directive = m[0]
        match = DEFINE.match(directive)
        if match:
            params = None if match.group(2) is None else [p.strip() for p in match.group(3).split(',') if p.strip()]
            yield m.start(), 'define', match.group(1), params, match.group(4).replace('\\\n', ' ').strip()
            continue
        match = UNDEF.match(directive)
        if match:
            yield m.start(), 'undef', match.group(1), None, None
            continue
        match = INCLUDE.match(directive)
        if match:
            yield m.start(), 'include', match.group(1), None, None


def include_macro_events(root, source, text, cache):
    """Header and local macro events at source positions, following reachable include/ headers.

    Conditional compilation is not evaluated: this is a lexical exposure report. Include
    guards and repeated includes are handled by visiting each header once per translation unit.
    Headers outside include/ and headers over 4 MiB are never read.
    """
    include_root = (root / 'include').resolve()
    seen, events = set(), []
    # An include leads to the same file from every source and header of a folder, so it is looked up once.
    found = cache.setdefault('resolved', {})

    def resolve_header(current, name):
        key = os.path.dirname(current), name
        if key not in found:
            paths = ((folder / name).resolve() for folder in (current.parent, include_root))
            found[key] = next((p for p in paths if p.is_relative_to(include_root) and p.is_file()), None)
        return found[key]

    def visit(path, source_pos):
        if path in seen:
            return
        seen.add(path)
        if path not in cache:
            if path.stat().st_size > 4 * 1024 * 1024:
                raise ValueError('header over 4 MiB: ' + str(path))
            cache[path] = list(directive_events(path.read_text()))
        for _, kind, name, params, body in cache[path]:
            if kind == 'include':
                nested = resolve_header(path, name)
                if nested is not None:
                    visit(nested, source_pos)
            else:
                events.append((source_pos, name, params, body, True))

    for pos, kind, name, params, body in directive_events(text):
        if kind == 'include':
            header = resolve_header(source, name)
            if header is not None:
                visit(header, pos)
        else:
            events.append((pos, name, params, body, False))
    return events


# A cast spelled through a pointer typedef name, `(Handler)x` or `(BytePtr)x`, is a pointer cast (owner 15 Dec 2026,
# measure v8 rule R11; amendment 12-15h: object pointers too): score.cast_sites sees only parentheses holding a `*`,
# so the typedef spelling would hide a counted cast.  Names: the pointer typedefs of the census root's headers
# (include/ and src/) and of the file itself, with every declarator of a typedef, `(* const N)`, declarators after a
# struct / union / enum body, and typedefs of such a typedef (chains followed); line and block comments declare
# nothing.  The measure (finish_line R11) reads them with the same code.
TYPEDEF_WORD = re.compile(r'\btypedef\b')
FN_DECLARATOR = re.compile(r'\s*(.*?)\(\s*\*\s*(?:(?:const|volatile)\s+)*(\w+)\s*\)\s*\((.*)\)\s*$', re.S)
ARRAY_POINTER_DECLARATOR = re.compile(r'\s*(.*?)\(\s*\*\s*(?:(?:const|volatile)\s+)*(\w+)\s*\)\s*(\[[^()]*\])\s*$', re.S)
OBJECT_POINTER_DECLARATOR = re.compile(r'\s*([^*()\[\]]*?)\s*((?:\*\s*(?:(?:const|volatile)\s+)*)+)(\w+)\s*$', re.S)
PLAIN_DECLARATOR = re.compile(r'\s*((?:[A-Za-z_]\w*\s+)*)([A-Za-z_]\w*)\s*$')
CAST_TYPE_WORDS = {'void', 'char', 'short', 'int', 'long', 'signed', 'unsigned', 'float', 'double', 'const', 'volatile',
                   'u8', 's8', 'u16', 's16', 'u32', 's32', 'u64', 's64', 'uptr', 'u_char', 'u_short', 'u_int', 'u_long',
                   '*'}


def top_commas(text):
    """text split at its top-level commas (outside parentheses and brackets)."""
    parts, depth, start = [], 0, 0
    for k, ch in enumerate(text):
        if ch in '([':
            depth += 1
        elif ch in ')]':
            depth -= 1
        elif ch == ',' and depth == 0:
            parts.append(text[start:k])
            start = k + 1
    return parts + [text[start:]]


def typedef_statements(text):
    """[(head, declarators)] of the typedefs of text (comments removed): head is the `struct|union|enum [Tag]` of a
    typedef with a body (declarators: the text after the body), else None (declarators: base type and declarators)."""
    out, pos = [], 0
    while True:
        m = TYPEDEF_WORD.search(text, pos)
        if not m:
            return out
        k = m.end()
        while k < len(text) and text[k] not in ';{':
            k += 1
        if k >= len(text):
            return out
        if text[k] == ';':
            out.append((None, text[m.end():k]))
            pos = k + 1
            continue
        depth, q = 0, k
        while q < len(text):
            if text[q] == '{':
                depth += 1
            elif text[q] == '}':
                depth -= 1
                if depth == 0:
                    break
            q += 1
        e = text.find(';', q)
        if e < 0:
            return out
        out.append((' '.join(text[m.end():k].split()) or 'struct', text[q + 1:e]))
        pos = e + 1


def pointer_typedef_decls(text):
    """The typedefs of text that name a pointer type (measure v8 R11, rulings 12-15d/h): [('fn', name, 'R (*)(P)')]
    for a declarator `(*N)(P)` / `(* const N)(P)`, [('ptr', name, 'T *')] for `*N` / `* const N` / `(*N)[k]` (an object
    pointer, also after a struct / union / enum body), and [('alias', name, base)] for a plain declarator whose base
    is one type name (`typedef Handler Handler2;`: a typedef of another typedef).  Every declarator of a typedef is
    read; block and line comments are ignored."""
    if 'typedef' not in text:
        return []
    text = re.sub(r'/\*.*?\*/', ' ', text, flags=re.S)
    text = re.sub(r'//[^\n]*', ' ', text)
    out = []
    for head, body in typedef_statements(text):
        decls = top_commas(body)
        base = None
        if head is not None:
            plain = [PLAIN_DECLARATOR.match(d) for d in decls]
            plain = [p.group(2) for p in plain if p and not p.group(1).strip()]
            base = head if len(head.split()) > 1 else (plain[0] if plain else 'anonymous ' + head)
        for k, d in enumerate(decls):
            first = head is None and k == 0
            f = FN_DECLARATOR.match(d)
            a = ARRAY_POINTER_DECLARATOR.match(d)
            o = OBJECT_POINTER_DECLARATOR.match(d)
            p = PLAIN_DECLARATOR.match(d)
            if f and (first or (base and not f.group(1).strip())):
                base = ' '.join(f.group(1).split()) if first else base
                out.append(('fn', f.group(2), '%s (*)(%s)' % (base, ' '.join(f.group(3).split()))))
            elif a and (first or (base and not a.group(1).strip())):
                base = ' '.join(a.group(1).split()) if first else base
                out.append(('ptr', a.group(2), '%s (*)%s' % (base, ''.join(a.group(3).split()))))
            elif o and (first or (base and not o.group(1).strip())):
                base = ' '.join(o.group(1).split()) if first else base
                if base:
                    out.append(('ptr', o.group(3), '%s %s' % (base, '*' * o.group(2).count('*'))))
            elif p:
                words = [w for w in p.group(1).split() if w not in ('const', 'volatile')]
                base = ' '.join(words) if first else base
                if base and re.fullmatch(r'[A-Za-z_]\w*', base) and p.group(2) != base and (first or not words):
                    out.append(('alias', p.group(2), base))
    return out


def resolve_pointer_typedefs(decls, known=None):
    """{name: set of spellings} of the pointer typedefs in `decls` (pointer_typedef_decls), alias chains followed to
    a fixpoint through `decls` and `known` ({name: spellings} declared elsewhere, e.g. the headers)."""
    known = known or {}
    out = defaultdict(set)
    for kind, name, x in decls:
        if kind in ('fn', 'ptr'):
            out[name].add(x)
    aliases = [(name, x) for kind, name, x in decls if kind == 'alias']
    changed = True
    while changed:
        changed = False
        for name, base in aliases:
            got = out.get(base, set()) | set(known.get(base, ()))
            if got - out[name]:
                out[name] |= got
                changed = True
    return {n: v for n, v in out.items() if v}



_HEADER_FN_TYPEDEFS = {}


def fn_pointer_typedef_names(text, known=frozenset()):
    """Names of the pointer typedefs declared in text (pointer_typedef_decls), its aliases of a name in `known`
    included."""
    return set(resolve_pointer_typedefs(pointer_typedef_decls(text), {n: {n} for n in known}))


def header_fn_typedefs(root=None):
    """Pointer typedef names of the headers of root (include/**/*.h, src/**/*.h; default: the tree holding this
    tool), resolved together; read once per root."""
    root = Path(root) if root is not None else TOOLS.parent
    key = str(root)
    if key not in _HEADER_FN_TYPEDEFS:
        decls = []
        for base in ('include', 'src'):
            for path in sorted((root / base).rglob('*.h')):
                decls += pointer_typedef_decls(path.read_text(errors='replace'))
        _HEADER_FN_TYPEDEFS[key] = frozenset(resolve_pointer_typedefs(decls))
    return _HEADER_FN_TYPEDEFS[key]


def fn_typedef_cast_sites(tokens, pairs, names, casts=()):
    """(open, close) of the casts `(N)operand` (N a function-pointer typedef name, optionally const / volatile): the
    casts score.cast_sites leaves out.  Same operand and sizeof filters; a parenthesised name after a word or `]` is
    a call or a declarator, not a cast, and after `)` it is one only when that `)` closes a cast: one of `casts`
    (score's [(open, close)]), a typedef cast found here, or parentheses holding only type words."""
    out = []
    if not names:
        return out
    opens = {a for a, _ in casts}
    close_of = {e: o for o, e in pairs.items()}
    for i, token in enumerate(tokens):
        if token.value != '(' or i not in pairs:
            continue
        end = pairs[i]
        inner = [t.value for t in tokens[i + 1:end] if t.value not in ('const', 'volatile')]
        if len(inner) != 1 or inner[0] not in names or end + 1 >= len(tokens):
            continue
        after = tokens[end + 1]
        if after.kind not in {'id', 'number', 'literal'} and after.value not in {'(', '*', '&', '+', '-', '~', '!'}:
            continue
        if i and tokens[i - 1].value in {'sizeof', '_Alignof', '__alignof__', 'typeof', '__typeof__'}:
            continue
        if i and ((tokens[i - 1].kind == 'id' and tokens[i - 1].value not in ('return', 'case', 'else'))
                  or tokens[i - 1].value == ']'):
            continue
        if i and tokens[i - 1].value == ')':
            o = close_of.get(i - 1)
            group = [t.value for t in tokens[o + 1:i - 1]] if o is not None else []
            if not (o in opens or (group and all(v in CAST_TYPE_WORDS or v in names for v in group))):
                continue
        opens.add(i)
        out.append((i, end))
    return out


def lexical_casts(text):
    tokens = c.lex(text)
    pairs, _ = c.pairs_of(tokens)
    return len(c.cast_sites(tokens, pairs))


def call_args(tokens, pairs, open_i, text):
    """Argument texts of the call whose '(' is tokens[open_i] (top-level commas)."""
    close = pairs[open_i]
    args, start, depth = [], open_i + 1, 0
    for i in range(open_i + 1, close + 1):
        v = tokens[i].value
        if i == close or (v == ',' and depth == 0):
            args.append(text[tokens[start].pos:tokens[i - 1].pos + len(tokens[i - 1].value)] if i > start else '')
            start = i + 1
        elif v in '([{':
            depth += 1
        elif v in ')]}':
            depth -= 1
    return args


def macro_use_casts(name, args, table, depth=0, active=()):
    """Pointer casts the body of `name` contributes at one use with argument texts `args`."""
    params, body = table[name]
    tokens = c.lex(body)
    pairs, _ = c.pairs_of(tokens)
    params = params or []

    def subst(lo, hi):
        out, arg_casts = [], 0
        for t in tokens[lo:hi]:
            if t.kind == 'id' and t.value in params:
                k = params.index(t.value)
                a = args[k] if k < len(args) else ''
                out.append(a)
                arg_casts += lexical_casts(a)
            else:
                out.append(t.value)
        return ' '.join(out), arg_casts

    expanded, from_args = subst(0, len(tokens))
    count = lexical_casts(expanded) - from_args
    if depth >= MACRO_DEPTH:
        return count
    # nested file-local macros used by the body (C does not re-expand a macro inside itself)
    for i, t in enumerate(tokens):
        if t.kind != 'id' or t.value not in table or t.value == name or t.value in active:
            continue
        if i and tokens[i - 1].value in ('.', '->'):
            continue
        inner_params = table[t.value][0]
        if inner_params is None:
            count += macro_use_casts(t.value, [], table, depth + 1, active + (name,))
        elif i + 1 < len(tokens) and tokens[i + 1].value == '(' and i + 1 in pairs:
            inner = []
            for a in call_args(tokens, pairs, i + 1, body):
                sub = c.lex(a)
                inner.append(' '.join(args[params.index(x.value)] if x.kind == 'id' and x.value in params
                                      and params.index(x.value) < len(args) else x.value for x in sub))
            count += macro_use_casts(t.value, inner, table, depth + 1, active + (name,))
    return count


def macro_use_casts_by_origin(name, args, table, header_origin, depth=0, active=()):
    """(file-local, header) casts contributed by one expansion and nested macros."""
    params, body = table[name]
    tokens = c.lex(body)
    pairs, _ = c.pairs_of(tokens)
    params = params or []
    expanded, from_args = [], 0
    for token in tokens:
        if token.kind == 'id' and token.value in params:
            index = params.index(token.value)
            argument = args[index] if index < len(args) else ''
            expanded.append(argument)
            from_args += lexical_casts(argument)
        else:
            expanded.append(token.value)
    direct = max(0, lexical_casts(' '.join(expanded)) - from_args)
    counts = [0, 0]
    counts[int(header_origin[name])] += direct
    if depth >= MACRO_DEPTH:
        return counts
    for i, token in enumerate(tokens):
        if (token.kind != 'id' or token.value not in table or token.value == name
                or token.value in active or (i and tokens[i - 1].value in ('.', '->'))):
            continue
        inner_params = table[token.value][0]
        if inner_params is None:
            inner_args = []
        elif i + 1 < len(tokens) and tokens[i + 1].value == '(' and i + 1 in pairs:
            inner_args = []
            for argument in call_args(tokens, pairs, i + 1, body):
                substituted = c.lex(argument)
                inner_args.append(' '.join(
                    args[params.index(t.value)] if t.kind == 'id' and t.value in params
                    and params.index(t.value) < len(args) else t.value for t in substituted))
        else:
            continue
        nested = macro_use_casts_by_origin(token.value, inner_args, table, header_origin,
                                           depth + 1, active + (name,))
        counts[0] += nested[0]
        counts[1] += nested[1]
    return counts


def macro_cast_sites(text, tokens, pairs):
    """[(token index, macro name, casts)] for every use of a file-local macro whose body adds pointer casts."""
    events = macro_events(text)
    if not events:
        return []
    table, out, ev = {}, [], 0
    for i, t in enumerate(tokens):
        while ev < len(events) and events[ev][0] <= t.pos:
            pos, name, params, body = events[ev]
            if body is None:
                table.pop(name, None)
            else:
                table[name] = (params, body)
            ev += 1
        if t.kind != 'id' or t.value not in table:
            continue
        if i and tokens[i - 1].value in ('.', '->'):
            continue
        params = table[t.value][0]
        if params is None:
            args = []
        elif i + 1 < len(tokens) and tokens[i + 1].value == '(' and i + 1 in pairs:
            args = call_args(tokens, pairs, i + 1, text)
        else:
            continue
        n = macro_use_casts(t.value, args, table)
        if n > 0:
            out.append((i, t.value, n))
    return out


def header_macro_cast_sites(text, tokens, pairs, events):
    """[(token index, macro name, casts)] for header-origin casts at expanded use sites."""
    table, origin, out, ev = {}, {}, [], 0
    for i, token in enumerate(tokens):
        while ev < len(events) and events[ev][0] <= token.pos:
            _, name, params, body, is_header = events[ev]
            if body is None:
                table.pop(name, None)
                origin.pop(name, None)
            else:
                table[name] = (params, body)
                origin[name] = is_header
            ev += 1
        if (token.kind != 'id' or token.value not in table
                or (i and tokens[i - 1].value in ('.', '->'))):
            continue
        params = table[token.value][0]
        if params is None:
            args = []
        elif i + 1 < len(tokens) and tokens[i + 1].value == '(' and i + 1 in pairs:
            args = call_args(tokens, pairs, i + 1, text)
        else:
            continue
        n = macro_use_casts_by_origin(token.value, args, table, origin)[1]
        if n:
            out.append((i, token.value, n))
    return out


# Report-only class: integer casts of pointers, (unsigned long)/(u32)/(s32)... applied to a pointer expression.
# Lexical and per file: a pointer expression is an address-of, a string, a spelled pointer cast, or a name declared
# in the same file with more pointer or array levels than the operand strips (indexes and dereferences). Names
# reached through members, calls and macros are not seen, so the count is a lower bound.
INTEGER_POINTER_CAST_TYPES = frozenset({
    'unsigned long', 'long', 'signed long', 'unsigned long int', 'long int', 'u32', 's32', 'uptr', 'uintptr_t',
    'intptr_t', 'unsigned int', 'int', 'size_t', 'u64', 's64', 'uint32_t', 'int32_t'})
STATEMENT_KEYWORDS = frozenset({'return', 'goto', 'case', 'else', 'if', 'while', 'for', 'do', 'switch',
                                'break', 'continue', 'default', 'sizeof', 'typedef'})
DECLARATION_WORDS = frozenset(c.QUALIFIERS | {'static', 'extern', 'register', 'struct', 'union', 'enum',
                                              'unsigned', 'signed', 'inline'})


def split_at_depth_zero(tokens, pairs, lo, hi, separators):
    """Yield (a, b) token ranges of [lo, hi) cut at depth-zero separator tokens."""
    a = i = lo
    while i < hi:
        value = tokens[i].value
        if value in {'(', '[', '{'} and i in pairs:
            i = pairs[i] + 1
            continue
        if value in separators:
            yield a, i
            a = i + 1
        i += 1
    if a < hi:
        yield a, hi


def declarator(tokens, pairs, a, b, first, pointer_typedefs):
    """(name, pointer depth, is function) of one declarator range, or None when the range is not one."""
    i = a
    while i < b:
        if tokens[i].value in {'(', '[', '{'} and i in pairs:
            i = pairs[i] + 1
            continue
        if tokens[i].value == '=':
            b = i
            break
        i += 1
    flat, i = [], a
    while i < b:
        value = tokens[i].value
        if value in {'(', '['} and i in pairs:
            flat.append((value, i))
            i = pairs[i] + 1
            continue
        if tokens[i].kind != 'id' and value != '*':
            return None
        flat.append((value, i))
        i += 1
    if not flat:
        return None
    ids = [(v, k) for v, k in flat if tokens[k].kind == 'id']
    if first and (not ids or ids[0][0] in STATEMENT_KEYWORDS):
        return None
    names = [(v, k) for v, k in ids if v not in DECLARATION_WORDS]
    if first and len(names) < 2:
        return None
    if not first and (len(ids) != 1 or ids[0][0] in DECLARATION_WORDS):
        return None
    # Function pointer declarator: ( * name ) ( ... )
    for n, (v, k) in enumerate(flat):
        if v == '(' and n + 1 < len(flat) and flat[n + 1][0] == '(' and tokens[k + 1].value == '*':
            inner = [t for t in tokens[k + 1:pairs[k]] if t.kind == 'id']
            if len(inner) == 1:
                return inner[0].value, 1, False
            return None
    for n, (v, k) in enumerate(flat):
        if v == '(' and n and tokens[flat[n - 1][1]].kind == 'id':
            return flat[n - 1][0], 0, True
    if not names:
        return None
    name, position = names[-1]
    stars = sum(1 for v, k in flat if v == '*' and k < position)
    dims = sum(1 for v, k in flat if v == '[' and k > position)
    base = sum(1 for v, k in names[:-1] if v in pointer_typedefs) if first else 0
    return name, stars + dims + min(base, 1), False


def scan_declarations(tokens, pairs, lo, hi, depths, functions, pointer_typedefs, skip_braces):
    """Record the pointer depth of every name declared in statements of [lo, hi)."""

    def statement(start, end):
        if start >= end:
            return
        typedef = tokens[start].value == 'typedef'
        parts = list(split_at_depth_zero(tokens, pairs, start + 1 if typedef else start, end, {','}))
        for n, (a, b) in enumerate(parts):
            found = declarator(tokens, pairs, a, b, n == 0, pointer_typedefs)
            if found is None:
                if n == 0:
                    return
                continue
            name, depth, is_function = found
            if typedef:
                if depth > 0:
                    pointer_typedefs.add(name)
            elif is_function:
                functions.add(name)
            else:
                depths[name] = depth

    i = start = lo
    while i < hi:
        value = tokens[i].value
        if value in {'(', '['} and i in pairs:
            i = pairs[i] + 1
            continue
        if value in {';', '{', '}'}:
            statement(start, i)
            if value == '{' and skip_braces and i in pairs:
                i = pairs[i]
            start = i + 1
        i += 1
    statement(start, hi)


def pointer_operand(tokens, pairs, i, depths, functions):
    """Whether the operand starting at token i is a pointer, by the lexical evidence above."""
    n = len(tokens)
    stars = 0
    while i < n and tokens[i].value == '*':
        stars += 1
        i += 1
    if i >= n:
        return False
    token = tokens[i]
    if token.value == '&':
        return stars == 0
    if token.kind == 'literal':
        return token.value.startswith('"') and stars == 0
    if token.value == '(' and i in pairs:
        close = pairs[i]
        values = [t.value for t in tokens[i + 1:close]]
        if c.pointer_type(values):
            return values.count('*') - stars > 0
        if stars or close == i + 1:
            return False
        if close + 1 < n and tokens[close + 1].value in {'.', '->', '[', '('}:
            return False
        return pointer_operand(tokens, pairs, i + 1, depths, functions)
    if token.kind != 'id' or token.value in STATEMENT_KEYWORDS:
        return False
    j, indexes = i + 1, 0
    while j < n and tokens[j].value == '[' and j in pairs:
        indexes += 1
        j = pairs[j] + 1
    if j < n and tokens[j].value in {'.', '->', '('}:
        return False
    if token.value in depths:
        return depths[token.value] - indexes - stars > 0
    return token.value in functions and not indexes and not stars


def integer_pointer_cast_sites(tokens, pairs, definitions):
    """[(token index of the cast's open paren, cast type, operand text)] for the integer casts of pointers."""
    pointer_typedefs = set()
    global_depths, functions = {}, set()
    spans = sorted((start, end) for start, name, body, end, style in definitions)
    cursor = 0
    for start, end in spans:
        scan_declarations(tokens, pairs, cursor, start, global_depths, functions, pointer_typedefs, True)
        cursor = end + 1
    scan_declarations(tokens, pairs, cursor, len(tokens), global_depths, functions, pointer_typedefs, True)
    for start, name, body, end, style in definitions:
        functions.add(tokens[name].value)
    local = {}
    for start, name, body, end, style in definitions:
        depths = {}
        if name + 1 in pairs:
            close = pairs[name + 1]
            for a, b in split_at_depth_zero(tokens, pairs, name + 2, close, {','}):
                found = declarator(tokens, pairs, a, b, True, pointer_typedefs)
                if found and not found[2]:
                    depths[found[0]] = found[1]
            scan_declarations(tokens, pairs, close + 1, body, depths, functions, pointer_typedefs, False)
        scan_declarations(tokens, pairs, body + 1, end, depths, functions, pointer_typedefs, False)
        local[body] = (body, end, depths)
    bodies = sorted(local.values())
    sites = []
    for i, token in enumerate(tokens):
        if token.value != '(' or i not in pairs or pairs[i] + 1 >= len(tokens):
            continue
        close = pairs[i]
        spelled = ' '.join(t.value for t in tokens[i + 1:close])
        if spelled not in INTEGER_POINTER_CAST_TYPES:
            continue
        before = tokens[i - 1] if i else None
        if before is not None and before.kind == 'id' and before.value not in {'return', 'case', 'else', 'do'}:
            continue
        depths = global_depths
        for body, end, local_depths in bodies:
            if body < i < end:
                depths = {**global_depths, **local_depths}
                break
        if pointer_operand(tokens, pairs, close + 1, depths, functions):
            stop = c.operand_end(tokens, pairs, close + 1)
            sites.append((i, spelled, ' '.join(t.value for t in tokens[close + 1:stop])[:60]))
    return sites


def analyze(path, text, macro_casts=False, header_events=(), fn_typedefs=None):
    tokens = c.lex(text)
    pairs, warnings = c.pairs_of(tokens)
    definitions = list(c.definitions(tokens, pairs))
    spans, errors = exemptions(text, tokens, pairs)
    for a, b in spans:
        if any(a <= name and end < b for start, name, body, end, style in definitions):
            errors.append('BYTES marker cannot exempt a whole function; annotate a specific site')
    errors += [message for pos, message in warnings]
    excluded = set()
    for a, b in spans:
        if tokens[a].value == 'do' and a + 1 in pairs and tokens[a + 1].value == '{':
            # The recorded scheduling constraint is the wrapper shell. Its
            # ordinary body still owns any casts, externs or other debt.
            close = pairs[a + 1]
            excluded.update(range(a, a + 2))
            excluded.update(range(close, b))
        else:
            excluded.update(range(a, b))
    scopes, owners, occurrences = {}, ['<global>'] * len(tokens), Counter()
    for start, name, body, end, style in definitions:
        symbol = tokens[name].value
        occurrences[symbol] += 1
        key = symbol + '#' + str(occurrences[symbol])
        scopes[key] = dict(symbol=symbol, line=text.count('\n', 0, tokens[name].pos) + 1)
        owners[start:end + 1] = [key] * (end + 1 - start)
    scopes['<global>'] = dict(symbol='<global>', line=1)
    typedefs = [dict(name=name, kind=kind, file=path,
                     line=text.count('\n', 0, tokens[start].pos) + 1,
                     users=set(), start=start, end=end)
                for name, kind, start, end in typedef_view_sites(tokens, pairs)]
    typedef_by_name = {}
    declaration_tokens = set()
    for row in typedefs:
        typedef_by_name.setdefault(row['name'], []).append(row)
        declaration_tokens.update(range(row['start'], row['end']))
    for i, token in enumerate(tokens):
        if (i not in declaration_tokens and token.kind == 'id' and owners[i] != '<global>'
                and token.value in typedef_by_name):
            for row in typedef_by_name[token.value]:
                row['users'].add(owners[i])
    for row in typedefs:
        row['users'] = sorted(row['users'])
        del row['start'], row['end']
    counts = {key: Counter() for key in scopes}
    sizes = Counter()
    layouts = {key: set() for key in scopes}
    views = Counter()
    for i, token in enumerate(tokens):
        owner = owners[i]
        if i in excluded:
            continue
        # Literal contents are not identifiers, casts, keywords, or macro calls.
        sizes[owner] += 1
        if token.kind != 'id':
            continue
        value = token.value
        if i and tokens[i - 1].value in {'.', '->'}:
            if value in {'s', 'u'}:
                views['s_u'] += 1
                counts[owner]['sign_views'] += 1
            elif value.startswith('as_') and re.fullmatch(r'as_[su](?:8|16|32)', value):
                views['as_signedness'] += 1
                counts[owner]['sign_views'] += 1
            elif value in {'signed_whole', 'signed_byte'} | OTHER_VIEW:
                views['other_width_views'] += 1
                counts[owner]['sign_views'] += 1
            elif NAMED_SIGN_VIEW.fullmatch(value):
                views['named_sign_views'] += 1
                counts[owner]['sign_views'] += 1
        if value == 'goto':
            counts[owner]['goto'] += 1
        if value == 'volatile':
            counts[owner]['volatile'] += 1
        if value.startswith('M2C_'):
            counts[owner]['m2c_macros'] += 1
        if GENERATED.fullmatch(value):
            layouts[owner].add(value)
    extern_split = Counter()
    for i in declaration_sites(tokens, pairs, definitions):
        if i not in excluded:
            counts[owners[i]]['local_externs'] += 1
            extern_split[extern_split_kind(tokens, pairs, i)] += 1
    head = header_fn_typedefs() if fn_typedefs is None else fn_typedefs
    lexical = c.cast_sites(tokens, pairs)
    for a, b in lexical + fn_typedef_cast_sites(tokens, pairs, head | fn_pointer_typedef_names(text, head), lexical):
        if not any(i in excluded for i in range(a, b + 1)):
            counts[owners[a]]['pointer_casts'] += 1
    integer_casts = []
    for i, cast, operand in integer_pointer_cast_sites(tokens, pairs, definitions):
        if i not in excluded:
            integer_casts.append(dict(line=text.count('\n', 0, tokens[i].pos) + 1, function=owners[i],
                                      cast=cast, operand=operand))
    hidden = {key: Counter() for key in scopes} if macro_casts else None
    header_hidden = {key: Counter() for key in scopes} if macro_casts else None
    if macro_casts:
        for i, name, n in macro_cast_sites(text, tokens, pairs):
            if i not in excluded:
                hidden[owners[i]]['macro_casts'] += n
                hidden[owners[i]]['macro_uses'] += 1
                hidden[owners[i]]['macro:' + name] += n
        for i, name, n in header_macro_cast_sites(text, tokens, pairs, header_events):
            if i not in excluded:
                header_hidden[owners[i]]['casts'] += n
                header_hidden[owners[i]]['uses'] += 1
                header_hidden[owners[i]]['macro:' + name] += n
    # Directives are excluded by the C lexer; count only actual M2C definitions.
    for m in c.LEX.finditer(text):
        if m.lastgroup == 'directive' and re.match(r'\s*#\s*define\s+M2C_\w+\b', m[0]):
            counts['<global>']['m2c_macros'] += 1
    rows = {}
    for key, scope in scopes.items():
        counts[key]['generated_layouts'] = len(layouts[key])
        rows[key] = dict(counts={k: counts[key][k] for k in CLASSES}, tokens=sizes[key], **scope)
        if hidden is not None:
            rows[key]['macro_casts'] = dict(hidden[key])
            rows[key]['header_macro_casts'] = dict(header_hidden[key])
    signedness_unions, bad_label_unions = union_sites(path, text, tokens, pairs)
    return dict(file=path, scopes=rows, markers=len(spans), errors=errors,
                view_counts=dict(views), signedness_unions=signedness_unions,
                bad_label_unions=bad_label_unions, typedef_views=typedefs, extern_split=dict(extern_split),
                integer_pointer_casts=integer_casts,
                union_definitions=union_definition_count(tokens, pairs),
                generic_index_views=generic_index_views(text))


def totals(rows):
    return {key: sum(row['counts'][key] for row in rows) for key in CLASSES}


def cache_value(cache_dir, rel, key, calculate):
    """Content-keyed report cache; never use timestamps as validity proof."""
    cache_dir.mkdir(parents=True, exist_ok=True)
    path = cache_dir / (hashlib.sha256(rel.encode()).hexdigest() + '.json')
    if path.is_file():
        try:
            cached = json.loads(path.read_text())
            if cached.get('key') == key:
                return cached['value']
        except (ValueError, KeyError, TypeError):
            pass
    value = calculate()
    path.write_text(json.dumps({'key': key, 'value': value}, separators=(',', ':')))
    return value


def report_cache_keys(root):
    """Hash tool logic and all relevant headers for source macro reports."""
    h = hashlib.sha256()
    for tool in (Path(__file__), TOOLS / 'readability/score.py', TOOLS / 'typing/union_census.py'):
        h.update(tool.read_bytes())
    tool_hash = h.hexdigest()
    h = hashlib.sha256()
    for base in ('include', 'src'):
        for path in sorted((root / base).rglob('*.h')):
            rel = path.relative_to(root).as_posix()
            if path.is_symlink() or path.stat().st_size > 4 * 1024 * 1024:
                raise ValueError('unsupported symlink or header over 4 MiB: ' + rel)
            h.update(rel.encode())
            h.update(path.read_bytes())
    return tool_hash, h.hexdigest()


def census(root, only=None, macro_casts=False, cache_dir=None, readcounts=False):
    available = sorted(p.relative_to(root).as_posix() for p in (root / 'src').rglob('*.c'))
    if not available:
        raise ValueError('no src/**/*.c files')
    selected = sorted(set(only)) if only else available
    if set(selected) - set(available):
        raise ValueError('--only must name existing src/**/*.c files')
    files, functions, errors, markers = {}, {}, [], 0
    view_counts, signedness_unions, bad_label_unions = Counter(), [], []
    union_definitions = generic_views = 0
    typedef_views, address_names = [], set()
    extern_split = Counter()
    integer_pointer_casts = []
    fixed_width_copies = []
    header_cache = {}
    tool_hash, headers_hash = report_cache_keys(root) if cache_dir is not None else ('', '')
    fn_typedefs = header_fn_typedefs(root)       # the census root's own headers (headers_hash covers them)
    for rel in selected:
        path = root / rel
        # Refuse silently skipped inputs and keep reads bounded in size.
        if path.is_symlink() or path.stat().st_size > 4 * 1024 * 1024:
            raise ValueError('unsupported symlink or source over 4 MiB: ' + rel)
        text = path.read_text()
        if cache_dir is None:
            header_events = include_macro_events(root, path, text, header_cache) if macro_casts else ()
            source = analyze(rel, text, macro_casts, header_events, fn_typedefs)
        else:
            key = hashlib.sha256((tool_hash + headers_hash + str(macro_casts)).encode()
                                 + text.encode()).hexdigest()
            def analyze_source():
                events = include_macro_events(root, path, text, header_cache) if macro_casts else ()
                return analyze(rel, text, macro_casts, events, fn_typedefs)
            source = cache_value(cache_dir / 'sources', rel, key, analyze_source)
        scopes = source['scopes']
        functions[rel] = scopes
        files[rel] = dict(counts=totals(scopes.values()),
                          tokens=sum(r['tokens'] for r in scopes.values()))
        errors += [rel + ': ' + message for message in source['errors']]
        markers += source['markers']
        view_counts.update(source['view_counts'])
        signedness_unions.extend((rel, line) for line in source['signedness_unions'])
        bad_label_unions.extend(source['bad_label_unions'])
        union_definitions += source['union_definitions']
        generic_views += source['generic_index_views']
        typedef_views.extend(source['typedef_views'])
        extern_split.update(source.get('extern_split', {}))
        integer_pointer_casts.extend(dict(row, file=rel) for row in source.get('integer_pointer_casts', []))
        fixed_width_copies.extend((rel, line) for line in fixed_width_copy_lines(text))
        address_names.update(row['name'] for row in source['typedef_views']
                             if ADDRESS_NAME.search(row['name']) and not row['name'].startswith('S_'))
    if not only:
        for base in ('include', 'src'):
            for path in sorted((root / base).rglob('*.h')):
                rel = path.relative_to(root).as_posix()
                if path.is_symlink() or path.stat().st_size > 4 * 1024 * 1024:
                    raise ValueError('unsupported symlink or header over 4 MiB: ' + rel)
                header_text = path.read_text()
                fixed_width_copies.extend((rel, line) for line in fixed_width_copy_lines(header_text))
                def analyze_header():
                    tokens = c.lex(header_text)
                    pairs = c.pairs_of(tokens)[0]
                    sign, bad = union_sites(rel, header_text, tokens, pairs)
                    return dict(sign=sign, bad=bad,
                                unions=union_definition_count(tokens, pairs),
                                generic=generic_index_views(header_text),
                                names=[name for name, _, _, _ in typedef_view_sites(tokens, pairs)
                                       if ADDRESS_NAME.search(name) and not name.startswith('S_')])
                if cache_dir is None:
                    header = analyze_header()
                else:
                    key = hashlib.sha256(tool_hash.encode() + header_text.encode()).hexdigest()
                    header = cache_value(cache_dir / 'headers', rel, key, analyze_header)
                sign, bad = header['sign'], header['bad']
                union_definitions += header['unions']
                generic_views += header['generic']
                address_names.update(header['names'])
                signedness_unions.extend((rel, line) for line in sign)
                bad_label_unions.extend(bad)
    extra = {}
    if macro_casts:
        hidden, header_hidden = Counter(), Counter()
        for scopes in functions.values():
            for row in scopes.values():
                hidden.update({k: v for k, v in row.get('macro_casts', {}).items() if not k.startswith('macro:')})
                header_hidden.update({k: v for k, v in row.get('header_macro_casts', {}).items()
                                      if not k.startswith('macro:')})
        extra['macro_casts_report'] = dict(casts=hidden['macro_casts'], uses=hidden['macro_uses'],
                                           note='report only; baseline records total, no ratchet')
        extra['header_macro_casts_report'] = dict(casts=header_hidden['casts'], uses=header_hidden['uses'],
                                                  note='report only; reachable include/ macros, lexical #if scope')
    if readcounts and not only:
        # Report-only readability and prototype-gap counts (tools/lint/readcounts.py): no baseline, no ratchet.
        sys.path.insert(0, str(Path(__file__).resolve().parent))
        import readcounts as RC
        extra['readcounts'] = RC.report(root, cache_dir, cache_value)
    return dict(**extra, schema_version=SCHEMA, classes=list(CLASSES), limited=bool(only),
                source_files=len(selected), function_count=sum(len(s) - 1 for s in functions.values()),
                by_class=totals(files.values()), by_file=files, by_function=functions,
                exempt_sites=markers, errors=errors,
                sign_views_report=dict(view_counts, total=sum(view_counts.values()),
                                       note='lexical source member accesses; includes width-view candidates'),
                signedness_unions_report=dict(count=len(signedness_unions),
                                              note='same-width signed and unsigned immediate union members in src/ and include/'),
                union_definitions_report=dict(count=union_definitions,
                                              note='all braced union definitions in src/ and include/'),
                generic_index_views_report=dict(count=generic_views,
                                                note='indexed ScratchPad members and record bytes candidates in src/ and include/'),
                local_externs_split_report=dict({k: extern_split.get(k, 0) for k in EXTERN_SPLIT},
                                                note='local_externs sites by declared symbol: named or address-named '
                                                     '(D_/func_<addr>) data and functions; mixed = several kinds'),
                integer_pointer_casts_report=dict(
                    count=len(integer_pointer_casts), files=len({row['file'] for row in integer_pointer_casts}),
                    note='report only; (unsigned long)/(u32)/(s32)... applied to a pointer expression, lexical per file; '
                         'member, call and macro operands are not seen, so this is a lower bound'),
                integer_pointer_cast_sites=integer_pointer_casts,
                fixed_width_copies_report=dict(
                    count=len(fixed_width_copies), files=len({rel for rel, _ in fixed_width_copies}),
                    note='report only; fixed-width copy lines: calls and declarations of memcpy/__builtin_memcpy in '
                         'src/ and include/ (headers only without --only); types are not resolved, so this is an '
                         'upper bound of pun carriers'),
                fixed_width_copy_sites=fixed_width_copies,
                signedness_union_sites=signedness_unions,
                bad_label_unions=bad_label_unions,
                view_inventory_report=dict(address_named_types=len(address_names),
                                           source_local_single_function_types=sum(
                                               len(row['users']) == 1 and not row['name'].startswith('S_')
                                               and not ADDRESS_NAME.search(row['name']) for row in typedef_views),
                                           note='unique address-named aliases in src/include; named .c typedef declarations with one function user'),
                typedef_view_sites=typedef_views)


def baseline_record(summary):
    """Keep only debt-bearing files/scopes; preserve full file denominators."""
    record = {key: summary[key] for key in ('schema_version', 'classes', 'by_class')}
    if 'macro_casts_report' in summary:
        record['report_counts'] = dict(file_local_macro_casts=summary['macro_casts_report']['casts'],
                                       header_macro_casts=summary['header_macro_casts_report']['casts'],
                                       signedness_unions=summary['signedness_unions_report']['count'],
                                       unions_total=summary['union_definitions_report']['count'],
                                       generic_index_views=summary['generic_index_views_report']['count'],
                                       address_named_types=summary['view_inventory_report']['address_named_types'],
                                       source_local_single_function_types=summary['view_inventory_report']['source_local_single_function_types'])
    record['bad_label_sites'] = sorted(row['site'] for row in summary['bad_label_unions'])
    record['by_file'] = {}
    for rel, row in sorted(summary['by_file'].items()):
        if not any(row['counts'].values()):
            continue
        scopes = {}
        for key, scope in sorted(summary['by_function'][rel].items()):
            counts = [scope['counts'][k] for k in CLASSES]
            while counts and counts[-1] == 0:
                counts.pop()
            if counts:
                scopes[key] = [scope['tokens'], *counts]
        directory, name = rel.rsplit('/', 1)
        record['by_file'].setdefault(directory, {})[name] = [row['tokens'], scopes]
    return record


def baseline_text(record):
    """Sorted keys, one physical file per line, and no source line numbers."""
    dump = lambda value: json.dumps(value, separators=(',', ':'), sort_keys=True)
    files = ',\n'.join(dump(directory) + ':{\n' + ',\n'.join(
        dump(name) + ':' + dump(row) for name, row in sorted(rows.items())) + '\n}'
        for directory, rows in sorted(record['by_file'].items()))
    reports = ',"report_counts":' + dump(record['report_counts']) if 'report_counts' in record else ''
    bad_labels = ',"bad_label_sites":' + dump(record['bad_label_sites'])
    return ('{"by_class":' + dump(record['by_class']) + ',"by_file":{\n' + files
            + '\n},"classes":' + dump(record['classes']) + reports + bad_labels
            + ',"schema_version":' + dump(record['schema_version']) + '}\n')



def validate_counts(counts):
    return (isinstance(counts, dict) and set(counts) == set(CLASSES)
            and all(type(n) is int and n >= 0 for n in counts.values()))


def validate_baseline(baseline):
    """Validate sparse storage and expand it for absolute-count comparisons."""
    if not isinstance(baseline, dict) or baseline.get('schema_version') != SCHEMA or baseline.get('classes') != list(CLASSES):
        raise ValueError('baseline schema/classes differ; review before writing a new baseline')
    if not validate_counts(baseline.get('by_class')):
        raise ValueError('baseline must record nonnegative integer counts for every class')
    directories = baseline.get('by_file')
    fields = {'schema_version', 'classes', 'by_class', 'by_file', 'bad_label_sites'}
    if ('report_counts' in baseline and (not isinstance(baseline['report_counts'], dict)
            or set(baseline['report_counts']) != {'file_local_macro_casts', 'header_macro_casts',
                                                  'signedness_unions', 'unions_total', 'generic_index_views', 'address_named_types',
                                                  'source_local_single_function_types'}
            or any(type(n) is not int or n < 0 for n in baseline['report_counts'].values()))):
        raise ValueError('invalid report-only baseline counts')
    sites = baseline.get('bad_label_sites')
    if (not isinstance(sites, list) or any(not isinstance(s, str) or not s.startswith(('src/', 'include/')) for s in sites)
            or len(sites) != len(set(sites))):
        raise ValueError('invalid bad-label union baseline sites')
    if (set(baseline) not in (fields, fields | {'report_counts'})
            or not isinstance(directories, dict)):
        raise ValueError('baseline requires sparse by_file records')
    files, functions = {}, {}
    for directory, entries in directories.items():
        if (not isinstance(directory, str) or (not directory.startswith('src/')
                and directory != 'src') or Path(directory).is_absolute()
                or any(part in {'', '.', '..'} for part in directory.split('/'))
                or not isinstance(entries, dict) or not entries):
            raise ValueError('invalid baseline directory')
        for name, packed in entries.items():
            if not isinstance(name, str) or '/' in name or not name.endswith('.c'):
                raise ValueError('invalid baseline filename')
            rel = directory + '/' + name
            if (not isinstance(packed, list) or len(packed) != 2
                    or type(packed[0]) is not int or packed[0] < 0
                    or not isinstance(packed[1], dict) or not packed[1]):
                raise ValueError('invalid baseline file tokens/scopes in ' + rel)
            scopes = {}
            for key, row in packed[1].items():
                # [tokens, counts in CLASSES order]; trailing zero counts omitted.
                if (not isinstance(key, str) or not key or not isinstance(row, list)
                        or not 2 <= len(row) <= len(CLASSES) + 1
                        or any(type(n) is not int or n < 0 for n in row)
                        or row[-1] == 0):
                    raise ValueError('invalid sparse baseline scope in ' + rel)
                counts = dict.fromkeys(CLASSES, 0)
                counts.update(zip(CLASSES, row[1:]))
                scopes[key] = dict(counts=counts, tokens=row[0])
            if sum(r['tokens'] for r in scopes.values()) > packed[0]:
                raise ValueError('baseline file tokens below retained scope tokens in ' + rel)
            files[rel] = dict(counts=totals(scopes.values()), tokens=packed[0])
            functions[rel] = scopes
    if totals(files.values()) != baseline['by_class']:
        raise ValueError('baseline class totals differ')
    return dict(baseline, by_file=files, by_function=functions)


def compare_row(label, current, previous):
    problems = []
    old = previous['counts'] if previous else dict.fromkeys(CLASSES, 0)
    for key in CLASSES:
        if current['counts'][key] > old[key]:
            problems.append(f'{label}: {key} {current["counts"][key]} > baseline {old[key]}')
    # Density is reported in the census only. Removing declarations or other
    # tokens must not fail the ratchet when no absolute debt count increases.
    return problems


def check_baseline(summary, baseline):
    baseline = validate_baseline(baseline)
    if summary['limited'] or summary['errors']:
        return ['baseline requires a complete census without parse/marker errors']
    problems = []
    for key in CLASSES:
        if summary['by_class'][key] > baseline['by_class'][key]:
            problems.append(f'all: {key} {summary["by_class"][key]} > baseline {baseline["by_class"][key]}')
    if 'report_counts' in baseline:
        current = summary['signedness_unions_report']['count']
        previous = baseline['report_counts']['signedness_unions']
        if current > previous:
            problems.append(f'all: signedness_unions {current} > baseline {previous}')
        current = summary['union_definitions_report']['count']
        previous = baseline['report_counts']['unions_total']
        if current > previous:
            problems.append(f'all: unions_total {current} > baseline {previous}')
        current = summary['generic_index_views_report']['count']
        previous = baseline['report_counts']['generic_index_views']
        if current > previous:
            problems.append(f'all: generic_index_views {current} > baseline {previous}')
    for rel, row in summary['by_file'].items():
        problems += compare_row(rel, row, baseline['by_file'].get(rel))
        old_scopes = baseline['by_function'].get(rel, {})
        for key, scope in summary['by_function'][rel].items():
            problems += compare_row(rel + '::' + key, scope, old_scopes.get(key))
    known = set(baseline['bad_label_sites'])
    for row in summary['bad_label_unions']:
        if row['site'] not in known:
            problems.append(f'{row["site"]}: new bad-label union ({",".join(row["reasons"])})')
    return problems


def write_outputs(out, summary, baseline=None):
    if baseline is not None:
        baseline = validate_baseline(baseline)
    out.mkdir(parents=True, exist_ok=True)
    (out / '.ignore').write_text('*\n')
    with (out / 'debt_functions.tsv').open('w', newline='') as stream:
        fields = ['file', 'function', 'line', *CLASSES, 'tokens', 'pointer_casts_per_1000_tokens', 'status']
        writer = csv.DictWriter(stream, fields, delimiter='\t', lineterminator='\n')
        writer.writeheader()
        for rel, scopes in summary['by_function'].items():
            for key, row in scopes.items():
                old = baseline['by_function'].get(rel, {}).get(key) if baseline else None
                problems = compare_row(rel + '::' + key, row, old) if baseline else []
                writer.writerow(dict(file=rel, function=key, line=row['line'], **row['counts'], tokens=row['tokens'],
                    pointer_casts_per_1000_tokens=round(1000 * row['counts']['pointer_casts'] / max(1, row['tokens']), 3),
                    status='FAIL' if problems else 'PASS' if baseline else 'CENSUS'))
    if 'macro_casts_report' in summary:
        with (out / 'debt_macro_casts.tsv').open('w', newline='') as stream:
            writer = csv.writer(stream, delimiter='\t', lineterminator='\n')
            writer.writerow(['file', 'function', 'line', 'pointer_casts', 'macro_casts', 'macro_uses', 'macros'])
            for rel, scopes in summary['by_function'].items():
                for key, row in scopes.items():
                    hidden = row.get('macro_casts') or {}
                    if hidden.get('macro_casts'):
                        macros = ','.join('%s=%d' % (k[6:], v) for k, v in sorted(hidden.items()) if k.startswith('macro:'))
                        writer.writerow([rel, key, row['line'], row['counts']['pointer_casts'],
                                         hidden['macro_casts'], hidden['macro_uses'], macros])
        with (out / 'debt_header_macro_casts.tsv').open('w', newline='') as stream:
            writer = csv.writer(stream, delimiter='\t', lineterminator='\n')
            writer.writerow(['file', 'function', 'line', 'pointer_casts', 'header_macro_casts',
                             'header_macro_uses', 'macros'])
            for rel, scopes in summary['by_function'].items():
                for key, row in scopes.items():
                    hidden = row.get('header_macro_casts') or {}
                    if hidden.get('casts'):
                        macros = ','.join('%s=%d' % (k[6:], v) for k, v in sorted(hidden.items())
                                          if k.startswith('macro:'))
                        writer.writerow([rel, key, row['line'], row['counts']['pointer_casts'],
                                         hidden['casts'], hidden['uses'], macros])
    compact = {k: v for k, v in summary.items() if k not in ('by_function', 'by_file', 'readcounts')}
    (out / 'debt_summary.json').write_text(json.dumps(compact, indent=2) + '\n')
    with (out / 'debt_bad_label_unions.tsv').open('w', newline='') as stream:
        writer = csv.writer(stream, delimiter='\t', lineterminator='\n')
        writer.writerow(['site', 'file', 'line', 'reasons', 'status'])
        known = set(baseline['bad_label_sites']) if baseline else set()
        for row in summary['bad_label_unions']:
            writer.writerow([row['site'], row['file'], row['line'], ','.join(row['reasons']),
                             'KNOWN' if row['site'] in known else 'FAIL' if baseline else 'CENSUS'])
    with (out / 'debt_signedness_unions.tsv').open('w', newline='') as stream:
        writer = csv.writer(stream, delimiter='\t', lineterminator='\n')
        writer.writerow(['file', 'line'])
        writer.writerows(summary['signedness_union_sites'])
    with (out / 'debt_integer_pointer_casts.tsv').open('w', newline='') as stream:
        writer = csv.writer(stream, delimiter='\t', lineterminator='\n')
        writer.writerow(['file', 'line', 'function', 'cast', 'operand'])
        for row in summary['integer_pointer_cast_sites']:
            writer.writerow([row['file'], row['line'], row['function'], row['cast'], row['operand']])
    with (out / 'debt_fixed_width_copies.tsv').open('w', newline='') as stream:
        writer = csv.writer(stream, delimiter='\t', lineterminator='\n')
        writer.writerow(['file', 'fixed_width_copies', 'lines'])
        per_file = {}
        for rel, line in summary['fixed_width_copy_sites']:
            per_file.setdefault(rel, []).append(line)
        for rel, lines in sorted(per_file.items()):
            writer.writerow([rel, len(lines), ','.join(map(str, lines))])
    with (out / 'debt_view_inventory.tsv').open('w', newline='') as stream:
        writer = csv.writer(stream, delimiter='\t', lineterminator='\n')
        writer.writerow(['file', 'line', 'kind', 'typedef', 'function_users', 'users'])
        for row in summary['typedef_view_sites']:
            writer.writerow([row['file'], row['line'], row['kind'], row['name'],
                             len(row['users']), ','.join(row['users'])])
    with (out / 'debt_files.tsv').open('w', newline='') as stream:
        writer = csv.writer(stream, delimiter='\t', lineterminator='\n')
        writer.writerow(['file', *CLASSES, 'tokens'])
        for rel, row in summary['by_file'].items():
            writer.writerow([rel, *(row['counts'][key] for key in CLASSES), row['tokens']])


def access_report_lines(access):
    """Access accuracy is a sampled report and never changes the debt baseline."""
    mapped = access.get('mapped', 0)
    agreement = access.get('agreement', 0)
    pct = 100 * agreement / mapped if mapped else 0
    lines = [f'access agreement (report only, measured subset)\t{agreement}/{mapped}\t{pct:.2f}%',
             f'access mapping coverage (report only)\t{mapped}/{access.get("source_sites", 0)}']
    lines.extend(f'access base {kind} (report only)\t{count}'
                 for kind, count in sorted(access.get('by_kind', {}).items()))
    lines.extend(f'access base {kind} coverage (report only)\t'
                 f'{access.get("by_kind", {}).get(kind, 0)}/{count}\t'
                 f'{100 * access.get("by_kind", {}).get(kind, 0) / count:.2f}%'
                 for kind, count in sorted(access.get('source_by_kind', {}).items()) if count)
    return lines


TABLE_ROW = re.compile(r'\(\(u8 \*\)[A-Za-z_]\w* \+ 0x[0-9A-Fa-f]+\),?')
TABLE_LINES = (re.compile(r'#include\s+\S+'), re.compile(r'struct\s+\w+\s*;'), re.compile(r'extern\s[^;{}]*;'), TABLE_ROW, re.compile(r'\};'),
               re.compile(r'const\s+void\s*\*\s*const\s+\w+\s*\[\d*\]\s*(?:__attribute__\(\(\w+\(\d+\)\)\)\s*)?=\s*\{'))


def table_row_report(root):
    """Report-only: pointer casts that are switch-table rows ((u8 *)function + offset) in data files that hold
    nothing else; their owner's compiler .rodata can supply them (config/overlays/<container>.switch_tables.jsonl)."""
    casts = files = 0
    for path in sorted((root / 'src').rglob('*.c')):
        text = path.read_text(errors='replace')
        if '((u8 *)' not in text:
            continue
        lines = [line.strip() for line in re.sub(r'/\*.*?\*/', '', text, flags=re.S).splitlines() if line.strip()]
        if lines and all(any(p.fullmatch(line) for p in TABLE_LINES) for line in lines):
            rows = sum(1 for line in lines if TABLE_ROW.fullmatch(line))
            if rows:
                casts += rows
                files += 1
    return casts, files


def access_summary_from_sites(path):
    """Read a cached access census without invoking its compiler or parser."""
    source = mapped = agreement = 0
    by_kind, source_by_kind = Counter(), Counter()
    with path.open(newline='') as stream:
        for row in csv.DictReader(stream, delimiter='\t'):
            source += 1
            kind = row['base_kind']
            source_by_kind[kind] += 1
            if row['status'] == 'mapped':
                mapped += 1
                by_kind[kind] += 1
                agreement += int(row['agreement'])
    return dict(source_sites=source, mapped=mapped, agreement=agreement,
                by_kind=by_kind, source_by_kind=source_by_kind)


def report_cache_dir(root, override=None):
    """Report cache location: --cache-dir, $XDG_CACHE_HOME, else the ignored build/ directory."""
    if override is not None:
        return override.resolve()
    xdg = os.environ.get('XDG_CACHE_HOME')
    if xdg:
        return Path(xdg) / 'debt_check' / hashlib.sha256(str(root).encode()).hexdigest()[:16]
    return root / 'build/debt_report_cache'


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=TOOLS.parent)
    parser.add_argument('--out', type=Path, default=Path('work/debt'))
    parser.add_argument('--baseline', type=Path, default=Path(__file__).with_name('debt_baseline.json'))
    parser.add_argument('--only', nargs='+')
    parser.add_argument('--summary', action='store_true')
    parser.add_argument('--access-summary', type=Path,
                        help='report-only access_census.py access_summary.json; never ratcheted')
    parser.add_argument('--access-sites', type=Path,
                        help='report-only cached access_census.py access_sites.tsv; never ratcheted')
    parser.add_argument('--cache-dir', type=Path,
                        help='report cache directory for --summary (default: $XDG_CACHE_HOME/debt_check/<root hash> '
                             'when set, else <root>/build/debt_report_cache; never inside the tracked tree)')
    parser.add_argument('--readcounts-out', type=Path,
                        help='directory for the --summary readcounts item lists (default: <root>/build/readcounts)')
    parser.add_argument('--no-report-cache', action='store_true',
                        help='recompute all lexical report rows when using --summary')
    parser.add_argument('--macro-casts', action='store_true',
                        help='report pointer casts added by file-local and reachable include/ macro bodies '
                             'at each use site; these report counts do not affect the ratchet')
    parser.add_argument('--bridges', action='store_true',
                        help='check open ledger/bridge_casts.jsonl cast sites; no debt census')
    parser.add_argument('--prototypes', action='store_true',
                        help='definition-inclusive prototype consistency census and ratchet')
    parser.add_argument('--unions', action='store_true',
                        help='check the tracked union inventory and its no-growth baseline')
    actions = parser.add_mutually_exclusive_group()
    actions.add_argument('--check', action='store_true')
    actions.add_argument('--write-baseline', action='store_true')
    args = parser.parse_args(argv)
    if args.prototypes:
        if args.bridges or args.only:
            parser.error('--prototypes cannot be combined with --bridges or --only')
        from proto_check import main as proto_main
        command = ['--root', str(args.root), '--out', str(args.out / 'proto_consistency.json')]
        if args.check:
            command.append('--check')
        if args.write_baseline:
            command.append('--write-baseline')
        return proto_main(command)
    if args.bridges:
        if args.only or args.check or args.write_baseline:
            parser.error('--bridges cannot be combined with --only, --check or --write-baseline')
        from bridge_check import check_bridges
        try:
            counts, problems = check_bridges(args.root.resolve(),
                                             args.root.resolve() / 'ledger/bridge_casts.jsonl')
        except (OSError, ValueError, TypeError, KeyError) as exc:
            parser.error(str(exc))
        print(f'bridge rows: {sum(counts.values())}; open: {counts["open"]}; retired: {counts["retired"]}')
        for problem in problems:
            print(problem, file=sys.stderr)
        return 1 if problems else 0
    if args.unions:
        if args.only or args.write_baseline or args.macro_casts:
            parser.error('--unions does not combine with debt census options')
        sys.path.insert(0, str(TOOLS / 'typing'))
        from union_census import census as union_census
        root = args.root.resolve()
        current = union_census(root)
        ledger_path = root / 'ledger/unions.jsonl'
        union_baseline = root / 'tools/lint/union_baseline.json'
        try:
            tracked = [json.loads(line) for line in ledger_path.read_text().splitlines() if line.strip()]
            baseline = json.loads(union_baseline.read_text())
        except (OSError, ValueError) as exc:
            parser.error(str(exc))
        problems = check_union_inventory(current, tracked, baseline)
        for problem in problems:
            print(problem, file=sys.stderr)
        if orphan_summary(problems):
            print(orphan_summary(problems), file=sys.stderr)
        print(f'{len(current)} unions; baseline {baseline["count"]}; {len(tracked)} ledger rows')
        if not problems:
            print('Union ledger check passed')
        return int(bool(problems))
    if args.only and (args.check or args.write_baseline):
        parser.error('--only cannot check or write a baseline')
    try:
        baseline = json.loads(args.baseline.read_text()) if args.check else None
        if baseline is not None:
            validate_baseline(baseline)
        report_macros = args.macro_casts or args.summary or args.write_baseline
        cache_dir = (report_cache_dir(args.root.resolve(), args.cache_dir)
                     if args.summary and not args.no_report_cache else None)
        summary = census(args.root.resolve(), args.only, report_macros, cache_dir, readcounts=args.summary)
        problems = check_baseline(summary, baseline) if args.check else []
        problems += summary['errors']
        write_outputs(args.out, summary, baseline)
        if args.write_baseline and not problems:
            # Omitted files, scopes and trailing class counts all mean zero debt.
            args.baseline.write_text(baseline_text(baseline_record(summary)))
    except (OSError, ValueError, TypeError, KeyError) as exc:
        parser.error(str(exc))
    print(f'{summary["source_files"]} C files; {summary["function_count"]} functions; '
          f'{summary["exempt_sites"]} BYTES sites exempt')
    if args.summary:
        for key, count in summary['by_class'].items():
            print(f'{key}\t{count}')
        split = summary['local_externs_split_report']
        print('local_externs split (report only)\t' + '\t'.join(f'{k} {split[k]}' for k in EXTERN_SPLIT))
        print('sign_views by form\t' + json.dumps(summary['sign_views_report'], sort_keys=True))
        print(f'signedness_unions (ratchet)\t{summary["signedness_unions_report"]["count"]}')
        print(f'unions_total (ratchet)\t{summary["union_definitions_report"]["count"]}')
        print(f'generic_index_views (ratchet)\t{summary["generic_index_views_report"]["count"]}')
        print(f'bad_label_unions (known sites only)\t{len(summary["bad_label_unions"])}')
        report = summary['integer_pointer_casts_report']
        print(f'integer_pointer_casts (report only)\t{report["count"]}\tin {report["files"]} files; '
              f'(unsigned long)/(u32)/(s32) applied to a pointer expression, a lower bound')
        report = summary['fixed_width_copies_report']
        print(f'fixed_width_copies (report only)\t{report["count"]}\tin {report["files"]} files; '
              f'fixed-width copy lines: calls and declarations, an upper bound of pun carriers')
        for key, value in summary['view_inventory_report'].items():
            if key != 'note':
                print(f'{key} (report only)\t{value}')
        if 'readcounts' in summary:
            import readcounts as RC
            for line in RC.summary_lines(summary['readcounts']):
                print(line)
            RC.write_lists(args.readcounts_out or args.root.resolve() / 'build/readcounts', summary['readcounts'])
        table_casts, table_files = table_row_report(args.root.resolve())
        print(f'jump_table_rows (report only)\t{table_casts}\tin {table_files} data files whose only content is '
              f'switch-table rows ((u8 *)function + offset); counted in pointer_casts')
        import decl_agreement
        data_rows, data_names = decl_agreement.data_census(args.root.resolve())
        print(f'data_decl_disagreements (report only)\t{len(data_rows)}\tof {len(data_names)} data names declared '
              f'with more than one type (tools/lint/decl_agreement.py --data-census)')
        access_path = args.access_summary or args.root / 'out/access_summary.json'
        sites_path = args.access_sites or args.root / 'out/access_sites.tsv'
        if args.access_sites or (not access_path.is_file() and sites_path.is_file()):
            access = access_summary_from_sites(sites_path)
            for line in access_report_lines(access):
                print(line)
        elif access_path.is_file():
            access = json.loads(access_path.read_text())
            for line in access_report_lines(access):
                print(line)
        else:
            print('access agreement (report only)\tunavailable; run tools/typing/access_census.py')
    if report_macros:
        report = summary['macro_casts_report']
        print(f'macro_casts (report only)\t{report["casts"]}\t{report["uses"]} uses')
        report = summary['header_macro_casts_report']
        print(f'header_macro_casts (report only)\t{report["casts"]}\t{report["uses"]} uses')
    for problem in problems:
        print(problem, file=sys.stderr)
    if args.check and not problems:
        print('Baseline check passed')
    return int(bool(problems))


if __name__ == '__main__':
    sys.exit(main())
