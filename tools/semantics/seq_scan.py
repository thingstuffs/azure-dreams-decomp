#!/usr/bin/env python3
"""Report-only scan for unsequenced reads of a call's out-parameter: `f(g(&x), x)`.

    seq_scan.py [--check | --write-baseline]

C does not order the evaluation of a call's arguments (nor the operands of most operators), so in
`create_label(select_item(&info), info)` one compiler reads `info` before `select_item` writes it and another
after.  Retail gcc 2.x fixed one order; a port compiler may pick the other.  gcc's -Wsequence-point cannot see
this (the write happens inside the callee), so the scan is lexical:

  for every call C with an argument `&P` (P an identifier with optional `.m`, `->m` or `[i]` postfixes, casts
  allowed), every other occurrence Q of P in the same full expression, outside C's argument list, that reads P
  or a part of it (Q is P, a member/element of P, or P is a member of Q) is a site.  A site is `sequenced` when
  a sequence point separates C and Q (`&&`, `||`, `?:` or a comma operator at the level of the innermost
  parentheses holding both; the commas of an argument list are not sequence points), or Q is the whole target of
  a plain `=` assignment (stored after the call returns).  Otherwise it is `open`.

The full expressions are taken from function bodies in src/**/*.c, src/**/*.inc and include/**/*.h, with
comments, strings and preprocessor lines blanked: if/while/switch/for heads, return values and expression
statements are each their own expression; depth-0 commas (declarator lists, comma operators) sequence.
Macro bodies are not expanded.  Outputs in --out: seq_sites.tsv (all sites with verdicts).  The baseline
(tools/semantics/baselines/seq_scan.tsv) holds the open sites keyed by (file, function, callee, operand, read);
--check fails on an open site the baseline does not hold.
"""
from __future__ import annotations

import argparse
import collections
import re
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import sem_common as common  # noqa: E402
from sem_common import TOKEN, KEYWORDS, is_ident, matching, path_at, tokens, unary_position  # noqa: E402

NAME = 'seq_scan'
CONTROL = frozenset({'if', 'while', 'switch', 'for'})
SEQUENCING = frozenset({'&&', '||', '?', ':'})
ASSIGNMENT = frozenset({'=', '+=', '-=', '*=', '/=', '%=', '&=', '|=', '^=', '<<=', '>>='})
KEY = ('file', 'function', 'callee', 'operand', 'read')
FIELDS = ('verdict', 'file', 'line', 'function', 'callee', 'operand', 'read', 'reason', 'expression')


def expressions(toks):
    """Split a statement's tokens into full expressions (control heads, bodies, return values)."""
    while toks:
        head = toks[0][0]
        if head in ('else', 'do', 'return', '__extension__'):
            toks = toks[1:]
            continue
        if head == 'goto':
            return
        if head == 'case':
            colon = next((i for i, t in enumerate(toks) if t[0] == ':'), None)
            toks = toks[colon + 1:] if colon is not None else []
            continue
        if (head == 'default' or is_ident(head)) and len(toks) > 1 and toks[1][0] == ':' and head not in KEYWORDS - {'default'}:
            toks = toks[2:]
            continue
        if head in CONTROL and len(toks) > 1 and toks[1][0] == '(':
            close = matching(toks, 1)
            if close is None:              # a for head split at its semicolons
                yield toks[2:]
                return
            yield toks[2:close]
            toks = toks[close + 1:]
            continue
        depth = 0
        for i, (token, _) in enumerate(toks):
            depth += token in '(['
            depth -= token in ')]'
            if depth < 0:                  # the end of a for head: `i++) body`
                yield toks[:i]
                toks = toks[i + 1:]
                break
        else:
            yield toks
            return


def groups(toks):
    """For every bracket: (open, close, is_call_arguments).  A '(' after an identifier (not a keyword), ')' or ']'
    opens a call's argument list."""
    out = []
    for i, (token, _) in enumerate(toks):
        if token in '([':
            close = matching(toks, i)
            if close is None:
                continue
            prev = toks[i - 1][0] if i else ''
            call = token == '(' and ((is_ident(prev) and prev not in KEYWORDS) or prev in (')', ']'))
            out.append((i, close, call))
    return out


def related(read, operand):
    """The read touches the out-parameter: the same object, a part of it, or an object it is part of."""
    if read == operand:
        return True
    for longer, shorter in ((read, operand), (operand, read)):
        if longer.startswith(shorter) and longer[len(shorter)] in '.-[':
            return True
    return False


def sequenced(toks, enclosing, a, b):
    """Whether a sequence point separates token ranges a and b (each (start, end)) at the level of the innermost
    bracket group holding both.  `enclosing` is groups(toks)."""
    lo, hi = min(a[0], b[0]), max(a[1], b[1])
    inner = None
    for group in enclosing:
        if group[0] < lo and hi <= group[1] and (inner is None or group[0] > inner[0]):
            inner = group
    start, end, call = inner if inner else (-1, len(toks), False)
    first, second = sorted((a, b))
    depth, between = 0, []
    for k in range(start + 1, end):
        token = toks[k][0]
        if token in '([':
            depth += 1
        elif token in ')]':
            depth -= 1
        elif depth == 0 and first[1] <= k < second[0]:
            between.append(token)
    if call and ',' in between:
        return False                  # two arguments of one call: a sequence point inside one orders nothing
    return any(token in SEQUENCING or token == ',' for token in between)


def scan_expression(toks):
    """[(callee, operand, read, call_index, read_index, verdict, reason)] of one full expression."""
    enclosing = groups(toks)
    calls = [(o, c) for o, c, call in enclosing if call]
    sites = []
    for i, (token, _) in enumerate(toks):
        if token != '&' or not unary_position(toks, i) or i + 1 >= len(toks) or not is_ident(toks[i + 1][0]):
            continue
        operand, operand_end = path_at(toks, i + 1)
        owners = [(o, c) for o, c in calls if o < i < c]
        if not owners:
            continue
        open_, close = max(owners)                     # the innermost call holding &P
        callee = toks[open_ - 1][0]
        callee_start = open_ - 1
        while callee_start > 0 and toks[callee_start - 1][0] in ('.', '->'):
            callee_start -= 2
        base = re.match(r'[A-Za-z_]\w*', operand).group(0)
        for m, (other, _) in enumerate(toks):
            if other != base or callee_start <= m <= close:
                continue
            if m and toks[m - 1][0] in ('.', '->'):
                continue
            if m and toks[m - 1][0] == '&' and unary_position(toks, m - 1):
                continue                               # another address, not a read
            if m and toks[m - 1][0] == '(' and m > 1 and toks[m - 2][0] == 'sizeof':
                continue
            read, read_end = path_at(toks, m)
            if not related(read, operand):
                continue
            if read_end < len(toks) and toks[read_end][0] == '=':
                verdict, reason = 'sequenced', 'assignment target'
            elif sequenced(toks, enclosing, (callee_start, close + 1), (m, read_end)):
                verdict, reason = 'sequenced', 'sequence point'
            else:
                verdict, reason = 'open', 'unsequenced'
            sites.append((callee, operand, read, callee_start, m, verdict, reason))
    return sites


def scan_file(rel, sources):
    entry = sources.get(rel)
    text = entry['text']
    rows = []
    for name, _head, body, end in entry['functions']:
        toks = tokens(text, body + 1, end - 1)
        statement = []
        for token in toks + [(';', end)]:
            if token[0] in (';', '{', '}'):
                for expression in expressions(statement):
                    if '&' not in (t for t, _ in expression):
                        continue
                    shown = ' '.join(t for t, _ in expression)[:240]
                    for callee, operand, read, at, _m, verdict, reason in scan_expression(expression):
                        rows.append(dict(verdict=verdict, file=rel, line=sources.line_of(rel, expression[at][1]),
                                         function=name, callee=callee, operand=operand, read=read, reason=reason,
                                         expression=shown))
                statement = []
            else:
                statement.append(token)
    return rows


def game_files(root):
    root = Path(root)
    files = [p for pattern in ('src/**/*.c', 'src/**/*.inc', 'include/**/*.h') for p in root.glob(pattern)]
    return sorted(str(p.relative_to(root)) for p in files if p.is_file() and p.stat().st_size < 4_000_000)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    common.add_common_arguments(parser, NAME)
    parser.add_argument('--only', nargs='+', help='files to scan (a partial run cannot check or write a baseline)')
    args = parser.parse_args(argv)
    if args.only and (args.check or args.write_baseline):
        parser.error('--only cannot check or write a baseline')
    root = args.root.resolve()
    started = time.time()
    sources = common.Sources(root)
    rows = [row for rel in (args.only or game_files(root)) for row in scan_file(rel, sources)]
    out = common.prepare_out(args.out)
    common.write_tsv(out / 'seq_sites.tsv', FIELDS, rows)
    verdicts = collections.Counter(r['verdict'] for r in rows)
    opened = [r for r in rows if r['verdict'] == 'open']
    print(f'{NAME}: {len(rows)} out-parameter read sites in {time.time() - started:.0f}s: '
          f"{verdicts['open']} open, {verdicts['sequenced']} sequenced")
    for row in opened:
        print(f"open {row['file']}:{row['line']} {row['function']}: {row['callee']}(&{row['operand']}) "
              f"and a read of {row['read']}")
    return common.finish(args, NAME, opened, KEY)


if __name__ == '__main__':
    sys.exit(main())
