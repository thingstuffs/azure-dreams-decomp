#!/usr/bin/env python3
"""Bare brace blocks in function bodies: a check, a census and a base/head report; no compiler needed.

    python3 tools/lint/bare_blocks.py [--root .] --check [--base REV] [--write-known]
    python3 tools/lint/bare_blocks.py [--root .] [--rev REV] [--only FILE...] [--tsv OUT] [--summary]
    python3 tools/lint/bare_blocks.py [--root .] --base REV [--head REV] [--list-new]

A block is BARE when its `{` is not the body of a function, if/else/for/while/do/switch, a struct/union/enum
body, an initializer or a statement expression: it opens where a statement may open (after `;`, `{`, `}`
or a label).  Every bare block is one row:

  file, line, function, class, position, shape, decls, justified, macro, note

class
  macro_expansion  the block's tokens are the written-out body of a function-like macro whose body is a block
                   (`{ ... }`), defined in include/ or in the file itself: the macro should be used instead.
                   A macro USE is never a row: macros are not expanded here.  A `do { ... } while (0)` that is
                   written out is a loop and no block, so it is not seen.
  case_block       the block directly follows a `case X:` or `default:` label and is the whole arm (it is followed by
                   another label, `break` or the end of the switch): case-local declarations, normal C.  A block
                   that opens an arm which continues after it is classed by its content like any other.
  scoped_temp      a block that declares a temporary and then stores or reads through it (`*t = v`, `t->m`,
                   `t[i]`) or uses it as a value: the compiler-matching device this lint watches.
  case_plain       a whole arm like case_block that declares nothing: the braces do nothing.
  expression       a statement expression `({ ... })`, an extension of the compiler.
  other            any other bare block (no declaration, a declaration never used, a block after a plain label).

--check is the guard: every class but case_block is refused in src/ and include/.  Move the declaration to the top of the
routine or of the block around it, write a step that stands at several places as a macro or an inline function, and use the
macro that exists (NODE_MARK_REMOVE).  tools/lint/bare_blocks_known.tsv lists the blocks that the compiled bytes need: class,
file, routine, count, reason.  The check fails on more blocks than listed, on a row that lists more than there are, on a row
that stands twice and on one without a reason.  --base REV compares the list with that of REV: a row that it had not, or a
higher count, is refused, so that the list only shrinks.  A REV that has no such list is named, and every row is refused.
--write-known lowers and drops rows and never adds one.  A SCOPE or
BYTES comment does not excuse a block here.
Exit 0: nothing new; 1: new blocks, rows without a block or a list that grew; 2: a tree without sources.
position          `head` (first statement of its enclosing block or case arm) or `mid` (opens after another
                  statement).
shape             a normalized form: the block's temporaries become t0, t1, ...; declarations keep their
                  pointer depth and the `&` of an address initializer; any run of tokens with no temporary and
                  no assignment collapses to E.  Rows with one shape group repeated devices (macro candidates).
justified         `yes` when a `/* SCOPE: <one-line reason> */` comment is adjacent to the block (directly
                  before its `{`, on the line above, or the first thing inside it); the comment's text is
                  copied into note.  A BYTES marker is not accepted here: debt_check exempts the whole site a
                  BYTES marker names (before a `{`, the whole block), so it would also hide the block's casts.

--base REV [--head REV] (head defaults to the working tree of --root) is the monitor: it scans both sides and
exits 1 when HEAD has more `scoped_temp`/`other` rows in a function than BASE has and an extra row is not justified.
Rows are counted per function (case blocks apart), so moved lines, renamed files, edits inside an existing block
and a declaration added to an existing block are not new rows; within a function the rows whose shape BASE lacks
are the ones reported, and a reported row fails when its class is gated.  A macro use
is never a row, so replacing a written block by a named macro always passes.  Revisions are read with
`git archive` (src/ and include/ only); the working tree is never modified.

Also counted (`--summary`, and per function by the monitor, which lists new ones and fails on them only with
--fail-member-temps): member-address pointer temporaries, a pointer that only ever holds a
member's address (`T *t = &E->member;`, or declared and later assigned `t = &E.member;`) and is only used as `*t`,
at any scope: the same store/read-through-pointer device with or without braces, split by whether it sits in a
bare block.

Lexing reuses tools/readability/score.py (comments, strings, character literals and preprocessor lines are
their own tokens; directives are dropped, so `#if` arms are both read).
"""
from __future__ import annotations

import argparse
from collections import Counter
import csv
import io
from pathlib import Path
import re
import subprocess
import sys
import tarfile

TOOLS = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS / 'readability'))
sys.path.insert(0, str(Path(__file__).resolve().parent))
import score as c  # noqa: E402
from bare_ids import grown, list_faults, renamed, text_at  # noqa: E402

SCHEMA = 'bare-blocks.v1'
COLUMNS = ('file', 'line', 'function', 'class', 'position', 'shape', 'same_shape_count', 'decls', 'justified',
           'macro', 'note')
GATED = {'scoped_temp', 'other', 'expression'}
CHECKED = GATED | {'case_plain', 'macro_expansion'}      # what --check refuses; a new class of blocks has to be added here
KNOWN = 'tools/lint/bare_blocks_known.tsv'
MAY_HOLD = re.compile(r'(?:[;{}:(]|\*/|^)\s*\{', re.M)      # no bare block without such a place (a quick look before the lexer)
CONTROL_HEADS = {'if', 'for', 'while', 'switch'}
TAG_KEYWORDS = {'struct', 'union', 'enum'}
TYPE_WORDS = {'void', 'char', 'short', 'int', 'long', 'float', 'double', 'signed', 'unsigned', '_Bool',
              's8', 'u8', 's16', 'u16', 's32', 'u32', 's64', 'u64', 'f32', 'f64', 'size_t',
              'int8_t', 'uint8_t', 'int16_t', 'uint16_t', 'int32_t', 'uint32_t', 'int64_t', 'uint64_t'}
STATEMENT_WORDS = {'return', 'goto', 'break', 'continue', 'case', 'default', 'sizeof', 'else', 'do', 'if', 'for',
                   'while', 'switch', 'asm', '__asm__', '__asm'}
STORAGE = {'register', 'static', 'auto', 'extern', 'const', 'volatile', 'typedef'}
ASSIGN = c.ASSIGN | {'++', '--'}
MARKER = re.compile(r'/\* SCOPE: [^\n]+ \*/')
DEFINE = re.compile(r'^[ \t]*#[ \t]*define[ \t]+([A-Za-z_]\w*)\(([^)]*)\)(.*)$', re.S)
COMMENT = re.compile(r'/\*.*?\*/|//[^\n]*', re.S)


# ----------------------------------------------------------------------------------------------- lexing helpers

def comments(text):
    return [(m.start(), m.end(), m[0]) for m in c.LEX.finditer(text) if m.lastgroup == 'comment']


def line_of(text, pos):
    return text.count('\n', 0, pos) + 1


def statement_start(tokens, pairs, i, lo):
    """First token of the statement or label that contains token i (scanning back to ; { } at depth)."""
    j = i
    while j > lo:
        v = tokens[j - 1].value
        if v in {';', '{', '}'}:
            break
        if v in {')', ']'} and j - 1 in pairs:
            j = pairs[j - 1]
            continue
        j -= 1
    return j


def label_kind(tokens, pairs, colon, lo):
    """'case' for `case X:`/`default:`, 'label' for `name:`, None for a bit-field or `?:` colon."""
    start = statement_start(tokens, pairs, colon, lo)
    # Several labels may stack (`case 1: case 2: {`): the colon's own label starts after the previous colon.
    k = colon - 1
    while k >= start and tokens[k].value != ':':
        k -= 1
    first = k + 1
    head = tokens[first].value if first < colon else None
    if head in {'case', 'default'}:
        return 'case'
    if first == colon - 1 and tokens[first].kind == 'id':
        return 'label'
    return None


def is_declaration(values):
    """Lexical declaration test for one statement's token values (no trailing ;)."""
    i = 0
    while i < len(values) and values[i] in STORAGE:
        i += 1
    if i >= len(values) or values[i] in STATEMENT_WORDS:
        return False
    if values[i] in TAG_KEYWORDS:
        return i + 1 < len(values) and c.IDENT.fullmatch(values[i + 1]) is not None and \
            i + 2 < len(values) and (values[i + 2] in {'*', '('} or c.IDENT.fullmatch(values[i + 2]) is not None)
    if values[i] in TYPE_WORDS:
        return True
    if not c.IDENT.fullmatch(values[i]):
        return False
    j = i + 1
    while j < len(values) and values[j] in STORAGE:
        j += 1
    stars = 0
    while j < len(values) and values[j] == '*':
        stars += 1
        j += 1
    while j < len(values) and values[j] in STORAGE:
        j += 1
    if j < len(values) and values[j] == '(' and stars == 0:
        # `T (*name)(...)` function pointer or `f(x)` call: a call has no identifier right after `(*`.
        return j + 2 < len(values) and values[j + 1] == '*' and c.IDENT.fullmatch(values[j + 2]) is not None
    if j >= len(values) or not c.IDENT.fullmatch(values[j]):
        return False
    rest = values[j + 1:j + 2]
    return not rest or rest[0] in {'=', '[', ',', ';'}


def declared_names(values):
    """[(name, pointer_depth, init_kind)] declared by one declaration statement."""
    out, depth_paren, part = [], 0, []
    parts = []
    for v in values:
        if v in {'(', '[', '{'}:
            depth_paren += 1
        elif v in {')', ']', '}'}:
            depth_paren -= 1
        if v == ',' and depth_paren == 0:
            parts.append(part)
            part = []
        else:
            part.append(v)
    parts.append(part)
    for n, p in enumerate(parts):
        lhs = p[:p.index('=')] if '=' in p else p
        init = p[p.index('=') + 1:] if '=' in p else None
        names = [v for v in lhs if c.IDENT.fullmatch(v) and v not in STORAGE and v not in TYPE_WORDS
                 and v not in TAG_KEYWORDS]
        if not names:
            continue
        name = names[-1] if n == 0 else names[0]
        if n == 0 and len(names) == 1 and lhs and lhs[0] not in TYPE_WORDS and lhs[0] not in TAG_KEYWORDS:
            continue  # only a type name, e.g. a cast-like statement
        stars = lhs.count('*')
        kind = 'none' if init is None else ('addr' if init[:1] == ['&'] else 'expr')
        out.append((name, stars, kind))
    return out


# ----------------------------------------------------------------------------------------------- shapes

def normalize_statement(values, temps):
    """Collapse a statement's tokens to its temporaries, assignments and E runs."""
    out, run = [], False
    i = 0
    while i < len(values):
        v = values[i]
        if v in temps:
            atom = temps[v]
            if out and out[-1] in {'*', '&'} and not run:
                atom = out.pop() + atom
            elif run and i > 0 and values[i - 1] in {'*', '&'} and (i < 2 or values[i - 2] in ASSIGN | {'(', ',', '='}):
                atom = values[i - 1] + atom
            if i + 1 < len(values) and values[i + 1] in {'->', '.', '['}:
                atom += values[i + 1] if values[i + 1] != '[' else '['
                atom += 'E' + (']' if values[i + 1] == '[' else '')
                # skip the member name or the index expression
                if values[i + 1] == '[':
                    depth, j = 0, i + 1
                    while j < len(values):
                        depth += values[j] == '['
                        depth -= values[j] == ']'
                        if depth == 0:
                            break
                        j += 1
                    i = j
                else:
                    i += 2
            out.append(atom)
            run = False
        elif v in ASSIGN:
            out.append(v)
            run = False
        elif v in {'*', '&'} and i + 1 < len(values) and values[i + 1] in temps and not run:
            out.append(v)
        else:
            if not run:
                out.append('E')
                run = True
        i += 1
    return ' '.join(out)


def block_statements(tokens, pairs, open_i, close_i):
    """Top-level statements of a block: (start, end) token spans, end exclusive (a nested block or a
    control statement with its body is one statement)."""
    out, i = [], open_i + 1
    while i < close_i:
        start = i
        v = tokens[i].value
        if v == '{' and i in pairs:
            i = pairs[i] + 1
        elif v in CONTROL_HEADS and i + 1 < close_i and tokens[i + 1].value == '(' and i + 1 in pairs:
            i = pairs[i + 1] + 1
            i = _statement_end(tokens, pairs, i, close_i)
            while i < close_i and tokens[i].value == 'else':
                i = _statement_end(tokens, pairs, i + 1, close_i)
        elif v == 'do':
            i = _statement_end(tokens, pairs, i + 1, close_i)
            i = _statement_end(tokens, pairs, i, close_i)
        else:
            i = _statement_end(tokens, pairs, i, close_i)
        out.append((start, i))
    return out


def _statement_end(tokens, pairs, i, hi):
    if i < hi and tokens[i].value == '{' and i in pairs:
        return pairs[i] + 1
    if i < hi and tokens[i].value in CONTROL_HEADS and i + 1 < hi and i + 1 in pairs:
        j = _statement_end(tokens, pairs, pairs[i + 1] + 1, hi)
        while j < hi and tokens[j].value == 'else':
            j = _statement_end(tokens, pairs, j + 1, hi)
        return j
    while i < hi:
        v = tokens[i].value
        if v in {'(', '[', '{'} and i in pairs:
            i = pairs[i] + 1
            continue
        if v == ';':
            return i + 1
        i += 1
    return i


def block_shape(tokens, pairs, open_i, close_i):
    """(shape, decls, scoped): normalized text, declared temporaries, and whether one is used afterwards."""
    temps, decls, parts, used = {}, [], [], False
    for a, b in block_statements(tokens, pairs, open_i, close_i):
        values = [t.value for t in tokens[a:b]]
        body = values[:-1] if values and values[-1] == ';' else values
        if not used and not parts_after_code(parts) and is_declaration(body):
            names = declared_names(body)
            for name, stars, kind in names:
                temps[name] = 't%d' % len(temps)
                decls.append(name)
                parts.append('T %s%s%s' % ('*' * stars, temps[name], {'none': '', 'addr': ' = &E', 'expr': ' = E'}[kind]))
            if names:
                continue
        if values and values[0] == '{':
            parts.append('{...}')
        elif values and values[0] in CONTROL_HEADS | {'do'}:
            parts.append(values[0] + '(...)')
        else:
            parts.append(normalize_statement(body, temps))
        if any(v in temps for v in values):
            used = True
    return '{ ' + ' ; '.join(parts) + ' }' if parts else '{ }', decls, bool(decls) and used


def parts_after_code(parts):
    return any(not p.startswith('T ') for p in parts)


# ----------------------------------------------------------------------------------------------- macros

def macro_templates(text):
    """Block-bodied function-like macros in `text`: [(name, params, body token values)]."""
    out = []
    for m in c.LEX.finditer(text):
        if m.lastgroup != 'directive':
            continue
        d = DEFINE.match(m[0])
        if not d:
            continue
        body = COMMENT.sub(' ', d.group(3).replace('\\\n', ' ')).strip()
        values = [t.value for t in c.lex(body)]
        if values[:1] == ['do'] and values[1:2] == ['{'] and values[-4:] in (['while', '(', '0', ')'],
                                                                             ['while', '(', '0', ')']):
            values = values[1:-4]
        if len(values) < 3 or values[0] != '{' or values[-1] != '}':
            continue
        pairs, _ = c.pairs_of(c.lex(' '.join(values)))
        if pairs.get(0) != len(values) - 1:
            continue
        params = [p.strip() for p in d.group(2).split(',') if p.strip()]
        out.append((d.group(1), params, values))
    return out


def _balanced(values, i, j):
    depth = 0
    for v in values[i:j]:
        depth += v in {'(', '[', '{'}
        depth -= v in {')', ']', '}'}
        if depth < 0:
            return False
    return depth == 0


def template_matches(template, params, values):
    """Does `values` (a block's token values) spell the macro body with some arguments?  A parameter matches a
    non-empty balanced run (the same run at every use); `( P )` also matches the bare run."""
    params = set(params)
    memo = {}

    def go(ti, vi, bound):
        key = (ti, vi, tuple(sorted(bound.items())))
        if key in memo:
            return memo[key]
        result = False
        if ti == len(template):
            result = vi == len(values)
        else:
            t = template[ti]
            wrapped = (t == '(' and ti + 2 < len(template) and template[ti + 1] in params and template[ti + 2] == ')')
            if wrapped:
                p = template[ti + 1]
                result = _match_param(p, ti + 3, vi, bound, go, allow_paren=True)
            elif t in params:
                result = _match_param(t, ti + 1, vi, bound, go, allow_paren=False)
            else:
                result = vi < len(values) and values[vi] == t and go(ti + 1, vi + 1, bound)
        memo[key] = result
        return result

    def _match_param(p, next_ti, vi, bound, go_, allow_paren):
        if p in bound:
            run = list(bound[p])
            for cand in ([run, ['('] + run + [')']] if allow_paren else [run]):
                if values[vi:vi + len(cand)] == cand and go_(next_ti, vi + len(cand), bound):
                    return True
            return False
        for j in range(vi + 1, len(values) + 1):
            if not _balanced(values, vi, j):
                continue
            run = values[vi:j]
            if allow_paren and run[:1] == ['('] and run[-1:] == [')'] and len(run) > 2:
                inner = tuple(run[1:-1])
            else:
                inner = tuple(run)
            nb = dict(bound)
            nb[p] = inner
            if go_(next_ti, j, nb):
                return True
        return False

    return go(0, 0, {})


class MacroIndex:
    def __init__(self, header_texts):
        self.global_templates = []
        for text in header_texts:
            self.global_templates.extend(macro_templates(text))

    def match(self, values, local):
        for name, params, body in local + self.global_templates:
            if len(body) > 4 * len(values) + 8:
                continue
            if body[:1] == values[:1] and template_matches(body, params, values):
                return name
        return None


# ----------------------------------------------------------------------------------------------- scanning

def classify_open(tokens, pairs, i, fn_open):
    """Kind of the `{` at token i inside a function body: None when it is not a bare block."""
    prev = tokens[i - 1]
    v = prev.value
    if v == ')':
        depth, k = 1, i - 2
        while depth:
            depth += (tokens[k].value == ')') - (tokens[k].value == '(')
            k -= 1
        if tokens[k].kind != 'id' or tokens[k].value == 'return':
            return 'initializer'  # the value (Type) { ... }
        return None  # if/for/while/switch body, or a macro-defined control head
    if v in {'else', 'do'}:
        return None
    if v in {'=', ',', 'return'}:
        return 'initializer'
    if v == '(':
        return 'stmt_expr'
    if v in TAG_KEYWORDS or (prev.kind == 'id' and tokens[i - 2].value in TAG_KEYWORDS):
        return 'tag'
    if v == ':':
        return label_kind(tokens, pairs, i - 1, fn_open + 1) or None
    if v in {';', '{', '}'}:
        return 'bare'
    return None


def justification(text, notes, open_pos, open_line_start, first_inner_pos):
    """Text of an adjacent SCOPE marker, or None."""
    for start, end, body in notes:
        if not MARKER.fullmatch(body):
            continue
        between_before = text[end:open_pos]
        if end <= open_pos and between_before.strip() == '':
            return body
        if open_pos < start and (first_inner_pos is None or end <= first_inner_pos) and \
                text[open_pos + 1:start].strip() == '':
            return body
    return None


def scan_text(rel, text, macros=None):
    """Rows of one source text (shape counts are filled in by census)."""
    tokens = c.lex(text)
    pairs, _ = c.pairs_of(tokens)
    notes = comments(text)
    local = macro_templates(text)
    rows, member_temps = [], []
    for start, name_i, body_open, body_close, _style in c.definitions(tokens, pairs):
        function = tokens[name_i].value
        skip_until = -1
        for i in range(body_open + 1, body_close):
            if i < skip_until:
                continue
            t = tokens[i]
            if t.value != '{' or i not in pairs:
                continue
            kind = classify_open(tokens, pairs, i, body_open)
            if kind in {'initializer', 'tag'}:
                skip_until = pairs[i] + 1
                continue
            if kind is None:
                continue
            close = pairs[i]
            after = tokens[close + 1].value if close + 1 < len(tokens) else '}'
            if kind == 'case' and after not in {'case', 'default', '}', 'break'}:
                # A block that opens a case arm but is not the whole arm is a bare block like any other.
                kind = 'case_head'
            if kind == 'stmt_expr':
                shape, decls, scoped = block_shape(tokens, pairs, i, close)
                klass, position, macro = 'expression', 'expr', None
            else:
                shape, decls, scoped = block_shape(tokens, pairs, i, close)
                prev = tokens[i - 1].value
                if kind in {'case', 'case_head'}:
                    position = 'head'
                elif prev == '{' or kind == 'label':
                    position = 'head'
                elif prev in {';', '}'}:
                    # head of a case arm when the previous statement is `case X:` ... handled by kind; otherwise mid
                    position = 'mid'
                else:
                    position = 'mid'
                values = [x.value for x in tokens[i:close + 1]]
                macro = None
                if kind != 'case':
                    macro = (macros or MacroIndex([])).match(values, local)
                if kind == 'case':
                    klass = 'case_block' if decls else 'case_plain'
                elif macro:
                    klass = 'macro_expansion'
                elif scoped:
                    klass = 'scoped_temp'
                else:
                    klass = 'other'
            line_start = text.rfind('\n', 0, t.pos) + 1
            inner = tokens[i + 1].pos if i + 1 < close else None
            just = justification(text, notes, t.pos, line_start, inner)
            note = []
            if kind == 'label':
                note.append('after a plain label')
            if kind == 'case_head':
                note.append('opens a case arm that continues after it')
            if kind == 'stmt_expr':
                note.append('statement expression')
            if just:
                note.append(just)
            rows.append({
                'file': rel, 'line': line_of(text, t.pos), 'function': function, 'class': klass,
                'position': position, 'shape': shape, 'decls': ','.join(decls), 'justified': 'yes' if just else 'no',
                'macro': macro or '', 'note': '; '.join(note),
            })
        blocks = [(k, pairs[k]) for k in range(body_open + 1, body_close)
                  if tokens[k].value == '{' and k in pairs and classify_open(tokens, pairs, k, body_open) in
                  {'bare', 'case', 'label', 'stmt_expr'}]
        for k, name, inside in member_address_temps(tokens, pairs, body_open, body_close, blocks):
            member_temps.append({'file': rel, 'line': line_of(text, tokens[k].pos), 'function': function,
                                 'name': name, 'in_block': inside})
    return rows, member_temps


def declarations_in(tokens, pairs, open_i, close_i):
    """Declaration statements (start, end, values) in a compound statement and every compound nested in it."""
    out = []
    for a, b in block_statements(tokens, pairs, open_i, close_i):
        values = [t.value for t in tokens[a:b]]
        body = values[:-1] if values and values[-1] == ';' else values
        if is_declaration(body):
            out.append((a, b, body))
        k = a
        while k < b:
            if tokens[k].value == '{' and k in pairs:
                if k == a or tokens[k - 1].value not in {'=', ',', '('}:
                    out.extend(declarations_in(tokens, pairs, k, pairs[k]))
                k = pairs[k] + 1
                continue
            k += 1
    return out


OPERAND_END = {')', ']'}


def member_address_temps(tokens, pairs, body_open, body_close, blocks):
    """Pointer temporaries that only ever hold a member's address (`T *t = &E->m;` or `t = &E.m;`) and are only
    used as `*t`: the store/read-through-pointer device with or without braces.  Returns [(token index of the
    declarator, name, in_bare_block)]."""
    sites = []
    seen = set()
    for a, b, body in declarations_in(tokens, pairs, body_open, body_close):
        if ',' in body or '*' not in body:
            continue
        eq = body.index('=') if '=' in body else len(body)
        lhs = body[:eq]
        if '*' not in lhs or '(' in lhs or '[' in lhs:
            continue
        name = lhs[-1]
        decl_tok = a + eq - 1
        if (name, decl_tok) in seen:
            continue
        seen.add((name, decl_tok))

        def member_address(k):
            """tokens[k] starts an expression ending at the next ; : is it &E->m / &E.m ?"""
            j = k
            while j < body_close and tokens[j].value != ';':
                if tokens[j].value in {'(', '['} and j in pairs:
                    j = pairs[j] + 1
                    continue
                j += 1
            return tokens[k].value == '&' and j - 2 > k and tokens[j - 2].value in {'->', '.'}

        sets = 1 if eq < len(body) and member_address(a + eq + 1) else 0
        if eq < len(body) and not sets:
            continue
        ok, derefs = True, 0
        for k in range(a + eq + 1 if eq < len(body) else b, body_close):
            if tokens[k].value != name or tokens[k - 1].value in {'->', '.'}:
                continue
            if tokens[k + 1].value == '=' and tokens[k - 1].value in {';', '{', '}', ')', 'else'}:
                if not member_address(k + 2):
                    ok = False
                    break
                sets += 1
            elif tokens[k - 1].value == '*' and tokens[k - 2].kind != 'id' and tokens[k - 2].kind != 'number' \
                    and tokens[k - 2].value not in OPERAND_END and tokens[k + 1].value not in {'->', '.', '['}:
                derefs += 1
            else:
                ok = False
                break
        if ok and sets and derefs:
            sites.append((decl_tok, name, any(o < decl_tok < cl for o, cl in blocks)))
    return sites


def temp_counts(sites):
    """(in bare blocks, elsewhere) of member-address temporary sites."""
    inside = sum(1 for t in sites if t['in_block'])
    return inside, len(sites) - inside


def source_files(base):
    src = base / 'src'
    return sorted(p for p in src.rglob('*') if p.suffix in {'.c', '.h'} and p.is_file())


def header_texts(base):
    inc = base / 'include'
    return [p.read_text(errors='replace') for p in sorted(inc.rglob('*.h')) if p.stat().st_size <= 4 * 1024 * 1024]


def census(base, only=None):
    """(rows, member_temps) over src/ of a tree directory."""
    base = Path(base)
    macros = MacroIndex(header_texts(base))
    rows, member_temps = [], []
    files = [base / f for f in only] if only else source_files(base)
    for path in files:
        if path.stat().st_size > 4 * 1024 * 1024:
            continue
        rel = path.relative_to(base).as_posix()
        r, m = scan_text(rel, path.read_text(errors='replace'), macros)
        rows.extend(r)
        member_temps.extend(m)
    counts = Counter(r['shape'] for r in rows if r['class'] in GATED | {'macro_expansion'})
    for r in rows:
        r['same_shape_count'] = counts[r['shape']] if r['class'] in GATED | {'macro_expansion'} else 1
    return rows, member_temps


def extract_rev(root, rev, dest):
    """src/ and include/ of a revision into dest (git archive; the working tree is not touched)."""
    data = subprocess.run(['git', '-C', str(root), 'archive', '--format=tar', rev, 'src', 'include'],
                          check=True, capture_output=True).stdout
    with tarfile.open(fileobj=io.BytesIO(data)) as tar:
        tar.extractall(dest, filter='data')


def tree_census(root, rev=None, only=None):
    if rev is None:
        return census(root, only)
    import tempfile
    with tempfile.TemporaryDirectory(prefix='bare-blocks-') as td:
        extract_rev(root, rev, td)
        return census(td, only)


def known_rows(text):
    """[(class, file, routine, count, reason)] of the list"""
    out = []
    for line in text.splitlines():
        if line and not line.startswith(('#', 'class\t')):
            klass, file, routine, count, reason = line.split('\t')
            out.append((klass, file, routine, int(count), reason))
    return out


def check(root, base=None, write=False):
    """The guard: 0 when every block is listed and every row still has its blocks"""
    texts = {p.relative_to(root).as_posix(): p.read_text(errors='surrogateescape')
             for d in ('src', 'include') for p in sorted((root / d).rglob('*.[ch]'))}
    if not any(n.startswith('src/') and n.endswith('.c') for n in texts):
        print('%s holds no source under src/' % root, file=sys.stderr)
        return 2
    macros = MacroIndex([t for n, t in texts.items() if n.startswith('include/')])
    found = [r for n, t in texts.items() if MAY_HOLD.search(t) for r in scan_text(n, t, macros)[0] if r['class'] in CHECKED]
    path = root / KNOWN
    rows = known_rows(path.read_text() if path.exists() else '')
    faults = list_faults(rows, 3)
    if base:
        before = text_at(root, base, KNOWN)
        if not before:
            print('%s: %s has no such list, so no row of it is accepted' % (KNOWN, base))
        faults += grown(rows, known_rows(before), 3, renamed(root, 1, 2, base))
    key = lambda r: (r['class'], r['file'], r['function'])
    have, allowed = Counter(map(key, found)), {r[:3]: r[3] for r in rows}
    new = [r for r in found if have[key(r)] > allowed.get(key(r), 0)]
    gone = [r for r in rows if have[r[:3]] < r[3]]
    if write and gone:
        head = [x for x in path.read_text().splitlines() if x.startswith(('#', 'class\t'))]
        keep = ['\t'.join((*r[:3], str(min(r[3], have[r[:3]])), r[4])) for r in rows if have[r[:3]]]
        path.write_text('\n'.join(head + keep) + '\n')
        gone = []
    for r in new:
        print('%s:%d: %s: %s%s: %s' % (r['file'], r['line'], r['function'], r['class'],
                                       ' of ' + r['macro'] if r['macro'] else '', r['shape'][:100]))
    for r in gone:
        print('%s: %s: %s is listed %d time(s) and found %d: run --write-known' % (r[1], r[2], r[0], r[3], have[r[:3]]))
    for fault in faults:
        print('%s: %s' % (KNOWN, fault))
    print('bare blocks: %d places, %d listed, %d new, %d rows without a place' % (len(found), sum(allowed.values()), len(new), len(gone)))
    return 1 if new or gone or faults else 0


def summary_lines(rows, member_temps):
    by_class = Counter(r['class'] for r in rows)
    lines = ['bare blocks: %d rows in %d files (%s)' % (
        len(rows), len({r['file'] for r in rows}),
        ', '.join('%s %d' % (k, by_class.get(k, 0)) for k in ('scoped_temp', 'other', 'expression', 'macro_expansion', 'case_block', 'case_plain')))]
    unjust = sum(1 for r in rows if r['class'] in GATED and r['justified'] != 'yes')
    lines.append('gated classes without a SCOPE marker: %d' % unjust)
    shapes = Counter(r['shape'] for r in rows if r['class'] in GATED)
    for shape, n in shapes.most_common(8):
        lines.append('  %4d  %s' % (n, shape))
    lines.append('report-only: member-address pointer temporaries used only through *t: %d in bare blocks, %d elsewhere'
                 % temp_counts(member_temps))
    return lines


def key_of(row):
    """Monitor key: the function, and case block or not (adding a declaration to an existing plain block, or
    editing a block's statements so that it no longer spells a macro body, must not read as a new block)."""
    return (row['function'], 'case_block' if row['class'] in {'case_block', 'case_plain'} else 'bare')


def new_rows(base_rows, head_rows):
    """HEAD rows beyond BASE's count of their (function, class) key.  Within one key, HEAD rows whose exact shape
    BASE also has are matched first, so the rows reported are the ones that look new."""
    have = Counter(key_of(r) for r in base_rows)
    base_shapes = Counter((key_of(r), r['shape']) for r in base_rows)
    excess = Counter(key_of(r) for r in head_rows)
    excess.subtract(have)
    out = []
    by_key = {}
    for r in head_rows:
        by_key.setdefault(key_of(r), []).append(r)
    for k, rows in by_key.items():
        if excess[k] <= 0:
            continue
        shapes = Counter({sk[1]: n for sk, n in base_shapes.items() if sk[0] == k})
        unmatched = []
        for r in rows:
            if shapes[r['shape']] > 0:
                shapes[r['shape']] -= 1
            else:
                unmatched.append(r)
        out.extend((unmatched + [r for r in rows if r not in unmatched])[:excess[k]])
    return out


def write_tsv(path, rows):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open('w', newline='') as f:
        w = csv.writer(f, delimiter='\t', lineterminator='\n')
        w.writerow(COLUMNS)
        for r in rows:
            w.writerow([r[k] for k in COLUMNS])


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--root', type=Path, default=TOOLS.parent)
    parser.add_argument('--rev', help='scan this revision instead of the working tree')
    parser.add_argument('--only', nargs='+', help='scan only these src/ paths')
    parser.add_argument('--tsv', type=Path, help='write every row here')
    parser.add_argument('--summary', action='store_true')
    parser.add_argument('--base', help='monitor: compare this revision ...')
    parser.add_argument('--head', help='... with this one (default: the working tree)')
    parser.add_argument('--list-new', action='store_true', help='with --base: list every new row, gated or not')
    parser.add_argument('--fail-member-temps', action='store_true',
                        help='with --base: also fail on a new member-address temporary outside a bare block')
    parser.add_argument('--check', action='store_true', help='refuse every block that is not in ' + KNOWN)
    parser.add_argument('--write-known', action='store_true', help='with --check: lower and drop rows whose blocks are gone')
    args = parser.parse_args(argv)
    root = args.root.resolve()
    if args.check:
        return check(root, args.base, args.write_known)
    if args.base:
        base_rows, base_temps = tree_census(root, args.base, args.only)
        head_rows, head_temps = tree_census(root, args.head, args.only)
        # Member-address temporaries outside bare blocks: the same device with the braces dropped.  Listed always;
        # they fail the run only with --fail-member-temps.
        outside_base = Counter(t['function'] for t in base_temps if not t['in_block'])
        new_temps = []
        for t in head_temps:
            if t['in_block']:
                continue
            if outside_base[t['function']] > 0:
                outside_base[t['function']] -= 1
            else:
                new_temps.append(t)
        for t in new_temps:
            print('%s %s:%s %s member-address temporary %s outside a bare block' % (
                'NEW-TEMP' if args.fail_member_temps else 'new-temp', t['file'], t['line'], t['function'], t['name']))
        added = new_rows(base_rows, head_rows)
        failing = [r for r in added if r['class'] in GATED and r['justified'] != 'yes']
        for r in (added if args.list_new else failing):
            print('%s %s:%s %s %s %s' % ('NEW' if r in failing else 'new-ok', r['file'], r['line'], r['function'],
                                         r['class'], r['shape']))
        fail = bool(failing) or (args.fail_member_temps and bool(new_temps))
        print('bare blocks: base %d rows, head %d rows, %d new, %d new without macro or SCOPE marker; '
              '%d new member-address temporaries outside blocks%s (%s)' % (
                  len(base_rows), len(head_rows), len(added), len(failing), len(new_temps),
                  '' if args.fail_member_temps else ', report-only', 'FAIL' if fail else 'ok'))
        if args.tsv:
            write_tsv(args.tsv, head_rows)
        return 1 if fail else 0
    rows, member_temps = tree_census(root, args.rev, args.only)
    if args.tsv:
        write_tsv(args.tsv, rows)
    if args.summary or not args.tsv:
        print('\n'.join(summary_lines(rows, member_temps)))
    return 0


if __name__ == '__main__':
    sys.exit(main())
