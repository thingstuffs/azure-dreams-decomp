#!/usr/bin/env python3
"""Census of the declarations and calls of named functions: which prototype each unit sees, and how it calls.

    proto_census.py NAME [NAME ...] [--root DIR] [--calls OUT.tsv] [--decls OUT.tsv] [--no-cpp]

Declarations: every line of src/ and include/ that declares NAME (not its definition): file, line, return
type, parameter list (normalised: types only, `()` for a K&R declaration), text.

Calls: every call NAME(...) in a .c file of src/: file, enclosing function, the declarations the unit sees
(file:line of each, read from the preprocessor's line markers, compiled at the unit's production cell and
flags unless --no-cpp), the effective prototype (the prototyped one when any, else the K&R one, else
`implicit`), each argument's expression and its leading value cast if any, and the statement context of the
result (what it is assigned to or compared with).  Lexical; a call spelled through a macro is not seen.
"""
from __future__ import annotations

import argparse
import collections
import re
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))

TYPE_WORDS = r'(?:const\s+|unsigned\s+|signed\s+)*(?:s8|u8|s16|u16|s32|u32|int|short|long|char|void|[A-Z]\w*)'
VALUE_CAST = re.compile(r'^\(\s*((?:unsigned\s+|signed\s+)?(?:s8|u8|s16|u16|s32|u32|int|short|long|char))\s*\)\s*')
COMMENT = re.compile(r'/\*.*?\*/|//[^\n]*', re.S)


def decl_regex(name):
    return re.compile(r'^[ \t]*(?:extern\s+|static\s+)?(' + TYPE_WORDS + r'(?:\s*\*)*)\s*\b' + re.escape(name)
                      + r'\s*\(([^;{)]*)\)\s*;', re.M)


def normalise_params(params):
    """'s32 x, s32 y, s16 min_height' -> 's32,s32,s16'; '' -> '' (K&R); 'void' -> 'void'."""
    params = COMMENT.sub('', params).strip()
    if not params:
        return ''
    out = []
    for p in params.split(','):
        p = ' '.join(p.split())
        words = p.replace('*', ' * ').split()
        if len(words) > 1 and re.match(r'^[a-z_]\w*$', words[-1]) and words[-1] not in (
                's8', 'u8', 's16', 'u16', 's32', 'u32', 'int', 'short', 'long', 'char', 'void', 'unsigned', 'signed'):
            words = words[:-1]
        out.append(' '.join(words).replace(' *', '*'))
    return ','.join(out)


def declarations(text, name):
    """[(line, return type, normalised params, text)] of the declarations of `name` in a C text."""
    rows = []
    for m in decl_regex(name).finditer(text):
        line = text.count('\n', 0, m.start()) + 1
        rows.append((line, ' '.join(m[1].split()), normalise_params(m[2]), ' '.join(m[0].split())))
    return rows


def balanced(text, start):
    """Index just past the parenthesis that closes the one opening at `start`."""
    depth = 0
    for i in range(start, len(text)):
        c = text[i]
        if c == '(':
            depth += 1
        elif c == ')':
            depth -= 1
            if depth == 0:
                return i + 1
    return len(text)


def split_args(inner):
    args, depth, cur = [], 0, []
    for c in inner:
        if c in '([':
            depth += 1
        elif c in ')]':
            depth -= 1
        if c == ',' and depth == 0:
            args.append(''.join(cur))
            cur = []
        else:
            cur.append(c)
    if ''.join(cur).strip():
        args.append(''.join(cur))
    return [' '.join(a.split()) for a in args]


def arg_spans(text, open_paren, close):
    """[(start, end)] of the top-level arguments between the call's parentheses (whitespace trimmed)."""
    spans, depth, start = [], 0, open_paren + 1
    for i in range(open_paren + 1, close - 1):
        c = text[i]
        if c in '([':
            depth += 1
        elif c in ')]':
            depth -= 1
        elif c == ',' and depth == 0:
            spans.append((start, i))
            start = i + 1
    spans.append((start, close - 1))
    out = []
    for a, b in spans:
        while a < b and text[a].isspace():
            a += 1
        while b > a and text[b - 1].isspace():
            b -= 1
        if b > a:
            out.append((a, b))
    return out


def strip_parens(arg):
    """'((u16) p->x)' -> '(u16) p->x': drop parentheses that enclose the whole argument."""
    arg = arg.strip()
    while arg.startswith('(') and balanced(arg, 0) == len(arg):
        arg = arg[1:-1].strip()
    return arg


def leading_cast(arg):
    """The value cast applied to the whole argument ('u16' for '(u16)p->x' or '((u16) p->x)'), else ''."""
    arg = strip_parens(arg)
    m = VALUE_CAST.match(arg)
    if not m:
        return ''
    rest = arg[m.end():]
    # the cast applies to the whole argument only when what follows is one operand (a postfix chain)
    if re.fullmatch(r'(?:[\w\s\.\[\]]|->)*', rest) or (rest.startswith('(') and balanced(rest, 0) == len(rest)):
        return m[1]
    return ''


FUNC_HEAD = re.compile(r'^[A-Za-z_][\w \t\*]*?\b([A-Za-z_]\w*)\s*\([^;{]*\)\s*(?:[A-Za-z_][^;{()]*;\s*)*\{', re.M)


def function_at(text, offset):
    """Name of the function definition whose body contains `offset` (last head before it at depth 0)."""
    best = None
    for m in FUNC_HEAD.finditer(text, 0, offset):
        best = m
    if not best:
        return ''
    depth, i = 0, best.end() - 1
    while i < len(text):
        depth += (text[i] == '{') - (text[i] == '}')
        if depth == 0:
            break
        i += 1
    return best[1] if best.end() <= offset <= i else ''


def statement_context(text, start, end):
    """The statement around a call, the call itself replaced by CALL."""
    left = max(text.rfind(';', 0, start), text.rfind('{', 0, start), text.rfind('}', 0, start)) + 1
    right = text.find(';', end)
    right = len(text) if right < 0 else right
    stmt = text[left:start] + 'CALL' + text[end:right]
    return ' '.join(COMMENT.sub('', stmt).split())


def calls(text, name):
    """[(offset, line, function, [args], context, [arg spans])] of the calls of `name` in a C text (not
    declarations); the spans index `text`."""
    clean = COMMENT.sub(lambda m: ' ' * len(m[0]), text)
    decl_spans = [(m.start(), m.end()) for m in decl_regex(name).finditer(clean)]
    out = []
    for m in re.finditer(r'\b' + re.escape(name) + r'\s*\(', clean):
        if any(a <= m.start() < b for a, b in decl_spans):
            continue
        func = function_at(clean, m.start())
        if not func or func == name:
            continue
        close = balanced(clean, m.end() - 1)
        args = split_args(clean[m.end():close - 1])
        out.append((m.start(), clean.count('\n', 0, m.start()) + 1, func, args,
                    statement_context(clean, m.start(), close), arg_spans(clean, m.end() - 1, close)))
    return out


def unaccounted(text, name):
    """Occurrences of `name` in a C text that are neither a declaration, the definition nor a call found by
    calls() (a call in a function whose head the lexer missed, an address taken, a macro): [line]."""
    clean = COMMENT.sub(lambda m: ' ' * len(m[0]), text)
    known = {m.start() for m in decl_regex(name).finditer(clean)}
    spans = [(m.start(), m.end()) for m in decl_regex(name).finditer(clean)]
    known = set()
    for c in calls(text, name):
        known.add(c[0])
    out = []
    for m in re.finditer(r'\b' + re.escape(name) + r'\b', clean):
        if m.start() in known or any(a <= m.start() < b for a, b in spans):
            continue
        if re.match(r'\s*\([^;{)]*\)\s*\{', clean[m.end():]):     # the definition
            continue
        out.append(clean.count('\n', 0, m.start()) + 1)
    return out


LINE_MARKER = re.compile(r'^# (\d+) "([^"]+)"')


def seen_declarations(preprocessed, name, root):
    """[(file:line, ret, params)] of the declarations of `name` in a preprocessed unit, in order."""
    rows, current, lineno = [], '', 0
    pattern = decl_regex(name)
    buf = []
    for raw in preprocessed.splitlines():
        m = LINE_MARKER.match(raw)
        if m:
            lineno, current = int(m[1]), m[2]
            continue
        if name in raw and '(' in raw:
            dm = pattern.match(raw)
            if dm:
                path = current
                try:
                    path = str(Path(current).resolve().relative_to(Path(root).resolve()))
                except ValueError:
                    pass
                rows.append((f'{path}:{lineno}', ' '.join(dm[1].split()), normalise_params(dm[2])))
        lineno += 1
    return rows


def used_before_declared(preprocessed, name):
    """True when the preprocessed unit uses `name` (a call) before any declaration or definition of it."""
    for line in preprocessed.splitlines():
        if line.startswith('#') or not re.search(r'\b' + re.escape(name) + r'\b', line):
            continue
        if decl_regex(name).match(line) or re.search(r'\b' + re.escape(name) + r'\s*\([^;]*\)\s*(\{|$)', line) \
                and not re.search(r'[=(,]\s*' + re.escape(name), line):
            return False
        return True
    return False


def effective(seen):
    proto = [s for s in seen if s[2]]
    if proto:
        return f'{proto[-1][1]} ({proto[-1][2]})'
    if seen:
        return f'{seen[-1][1]} ()'
    return 'implicit'


def preprocess(root, tu, compiler):
    recipes = compiler.recipes(tu)
    recipe = recipes[0]
    cc = compiler.build_root / 'toolchain/compilers' / ('gcc-' + recipe['cell'])
    flags = [f for f in recipe['flags'] if f.startswith(('-D', '-U', '-I'))]
    run = subprocess.run(['nice', '-n', '15', str(cc / 'gcc'), '-B' + str(cc) + '/', '-E', *flags,
                          '-I' + str(Path(root) / 'include'), str(Path(root) / tu)],
                         cwd=root, capture_output=True, text=True)
    if run.returncode:
        raise ValueError(f'{tu}: preprocess failed: {run.stderr[-300:]}')
    return run.stdout


def files_naming(root, names, dirs):
    """C sources and headers under `dirs` of `root` whose text names any of `names` (files over 4 MiB skipped)."""
    keys = [n.encode() for n in names]
    out = []
    for d in dirs:
        for path in (Path(root) / d).rglob('*'):
            if path.suffix not in ('.c', '.h') or not path.is_file() or path.stat().st_size > 4 << 20:
                continue
            data = path.read_bytes()
            if any(k in data for k in keys):
                out.append(path.relative_to(root).as_posix())
    return sorted(out)


def census(root, names, use_cpp=True):
    root = Path(root).resolve()
    decl_rows, call_rows = [], []
    for rel in files_naming(root, names, ['src', 'include']):
        text = (root / rel).read_text(errors='replace')
        for name in names:
            for line, ret, params, src in declarations(text, name):
                decl_rows.append((name, rel, line, ret, params if params else '()', src))
    compiler = None
    if use_cpp:
        from sign_trial import RecipeCompiler
        compiler = RecipeCompiler(root)
    for rel in files_naming(root, names, ['src']):
        if not rel.endswith('.c'):
            continue
        text = (root / rel).read_text(errors='replace')
        pre = None
        for name in names:
            for line in unaccounted(text, name):
                print(f'unaccounted\t{name}\t{rel}:{line}', file=sys.stderr)
            found = calls(text, name)
            if not found:
                continue
            if use_cpp and pre is None:
                try:
                    pre = preprocess(root, rel, compiler)
                except ValueError as exc:
                    pre = ''
                    print(exc, file=sys.stderr)
            seen = seen_declarations(pre, name, root) if pre else []
            if pre and used_before_declared(pre, name):
                print(f'used_before_declared\t{name}\t{rel}', file=sys.stderr)
            for _, line, func, args, ctx, _spans in found:
                call_rows.append((name, rel, line, func, effective(seen), ' '.join(s[0] for s in seen) or '-',
                                  len(args), ' ;; '.join(args), ','.join(leading_cast(a) or '-' for a in args), ctx))
    return decl_rows, call_rows


def write_tsv(path, header, rows):
    with open(path, 'w') as fh:
        fh.write('\t'.join(header) + '\n')
        for row in rows:
            fh.write('\t'.join(str(c).replace('\t', ' ') for c in row) + '\n')


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('names', nargs='+')
    ap.add_argument('--root', default='.')
    ap.add_argument('--calls')
    ap.add_argument('--decls')
    ap.add_argument('--no-cpp', action='store_true')
    args = ap.parse_args(argv)
    decl_rows, call_rows = census(args.root, args.names, not args.no_cpp)
    if args.decls:
        write_tsv(args.decls, ('function', 'file', 'line', 'return', 'params', 'text'), decl_rows)
    if args.calls:
        write_tsv(args.calls, ('function', 'file', 'line', 'caller', 'effective_prototype', 'seen_declarations',
                               'argc', 'arguments', 'arg_casts', 'context'), call_rows)
    by = collections.Counter((r[0], r[3], r[4]) for r in decl_rows)
    for (name, ret, params), n in sorted(by.items()):
        print(f'decl\t{name}\t{ret} ({params})\t{n}')
    eff = collections.Counter((r[0], r[4]) for r in call_rows)
    for (name, proto), n in sorted(eff.items()):
        print(f'calls\t{name}\t{proto}\t{n}')
    casts = collections.Counter((r[0], c) for r in call_rows for c in r[8].split(','))
    for (name, cast), n in sorted(casts.items()):
        print(f'argcast\t{name}\t{cast}\t{n}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
