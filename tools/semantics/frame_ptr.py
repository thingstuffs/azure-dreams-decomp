#!/usr/bin/env python3
"""Report-only lint for address arithmetic off an object: `(u8 *)&obj - 0x24`, `(u16 *)&local + 1`.

    frame_ptr.py [--port PORT] [--check | --write-baseline]

`(u8 *)&merged_element + idx - 0x28` reached the buffer it meant only because retail gcc laid out the stack frame
that way; a port compiler lays out locals (and links data) differently, so the pointer lands elsewhere.  The
lint finds every address-of operand `&X` (X an identifier with `.m`, `->m` or `[i]` postfixes) that is wrapped
in casts (pointer or integer, any parentheses; with no cast X must not be an array element, and the steps are
sizeof(X)) and then offset by an additive chain with a constant
term or a variable one (`+ 4`, `- 0x24`, `+ idx - 0x28`, `+ i * 4`) or indexed by a constant (`((u8 *)&X)[6]`).
An array that decays with no `&` counts too: `(u32 *)offsets - 2`, a cast of an identifier X the probe shows to be
an array (a cast pointer, function or integer is not a site).  A cast unit that is dereferenced first
(`*(s32 *)&X - 1`) is value arithmetic and is skipped.

Each site gets:
  kind     local / local-part (a member or element of a local or parameter: the stack frame), global /
           global-part (static or extern data, function-static locals included), member (through `->`);
           decided lexically from the function's declarations and parameters.
  offset   the constant byte offset (constants times the size the outer cast points to; 1 for an integer cast)
  size     sizeof(X), measured by clang on a probe copy of the TU (`char (*)[sizeof(X)]` in an error message);
           empty for a site that has no registered TU (a header or an included fragment) or that clang refuses.
  verdict  outside: negative offset or offset >= size (the arithmetic leaves the object);
           inside:  0 <= offset < size (or offset 0) and no variable term;
           unknown: a variable term in the chain, or no size.
Outputs in --out: frame_sites.tsv (all sites).  The baseline (tools/semantics/baselines/frame_ptr.tsv) holds
the outside and unknown sites keyed by (file, function, expression); --check fails on one it does not hold.
"""
from __future__ import annotations

import argparse
import collections
import re
import subprocess
import sys
import tempfile
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import sem_common as common  # noqa: E402
from sem_common import TOKEN, KEYWORDS, is_ident, matching, path_at, unary_position, cast_type, SCALAR_SIZES, TYPE_WORDS  # noqa: E402

NAME = 'frame_ptr'
KEY = ('file', 'function', 'expression')
FIELDS = ('verdict', 'kind', 'file', 'line', 'function', 'object', 'cast', 'offset', 'variable', 'size', 'expression')
TERMINATORS = frozenset(')],;?:{}') | {'==', '!=', '<=', '>=', '<', '>', '&&', '||', '=', '+=', '-=', '*=', '/=',
                                      '|=', '&=', '^=', '<<=', '>>=', '&', '|', '^', '<<', '>>'}
LITERAL = re.compile(r'^(0[xX][0-9A-Fa-f]+|\d+)[uUlL]*$')


def constant(term):
    """Integer value of a term made of a literal, optional casts and parentheses, else None."""
    words = [t for t in term if t not in ('(', ')')]
    while words and (words[0] in TYPE_WORDS or (is_ident(words[0]) and len(words) > 1)):
        words = words[1:]
    negative = False
    if words and words[0] == '-':
        negative, words = True, words[1:]
    if len(words) == 1 and LITERAL.match(words[0]):
        value = int(re.sub(r'[uUlL]+$', '', words[0]), 0)
        return -value if negative else value
    return None


def chain(toks, k):
    """Parse `± term ± term ...` from toks[k]: (constant sum, [variable terms], end index)."""
    total, variables = 0, []
    while k < len(toks) and toks[k][0] in ('+', '-'):
        sign = 1 if toks[k][0] == '+' else -1
        k += 1
        start, depth = k, 0
        while k < len(toks):
            token = toks[k][0]
            if token in '([':
                depth += 1
            elif token in ')]':
                if depth == 0:
                    break
                depth -= 1
            elif depth == 0 and (token in ('+', '-') and k > start or token in TERMINATORS):
                break
            k += 1
        term = [t for t, _ in toks[start:k]]
        value = constant(term)
        if value is None:
            variables.append(('+' if sign > 0 else '-') + ' '.join(term))
        else:
            total += sign * value
    return total, variables, k


def scale_of(cast):
    """Byte size of one step of the outermost cast: the pointee for a pointer cast, 1 for an integer cast."""
    if not cast.endswith('*'):
        return 1
    pointee = cast[:-1].strip()
    if pointee.endswith('*'):
        return 4                                      # a pointer to pointer steps by one m32 pointer
    words = [w for w in pointee.split() if w not in ('const', 'volatile')]
    return SCALAR_SIZES.get(' '.join(words))


def candidates(toks):
    """[(start index, unit start, object's last token, object text, casts, steps, variables, end, decay)] of a token
    list.  The start index is the `&` of `&X`, or for a decay candidate (`(T *)X ± n` with no `&`, X possibly an
    array) the identifier X itself; whether X is an array is left to the probe."""
    out = []
    for i, (token, _) in enumerate(toks):
        decay = (is_ident(token) and token not in KEYWORDS and i and toks[i - 1][0] == ')'
                 and cast_type(toks, i - 1) is not None)
        if decay:
            obj, end = path_at(toks, i)
            if obj.endswith(']') or (end < len(toks) and toks[end][0] in ('(', '++', '--')):
                continue                              # an element, a call or an increment: not an array object
        elif token != '&' or not unary_position(toks, i) or i + 1 >= len(toks) or not is_ident(toks[i + 1][0]):
            continue
        else:
            obj, end = path_at(toks, i + 1)
        obj_last, start, casts = end - 1, i, []
        while True:
            if start and end < len(toks) and toks[start - 1][0] == '(' and toks[end][0] == ')' \
                    and matching(toks, start - 1) == end:
                start, end = start - 1, end + 1
                continue
            if start and toks[start - 1][0] == ')':
                found = cast_type(toks, start - 1)
                if found:
                    casts.append(found[1])
                    start = found[0]
                    continue
            break
        if not casts and obj.endswith(']'):
            continue                                  # &array[i] + n: arithmetic within the array
        if start and toks[start - 1][0] == '*' and unary_position(toks, start - 1):
            continue                                  # *(T *)&X ± n: value arithmetic
        if end < len(toks) and toks[end][0] in ('+', '-'):
            offset, variables, stop = chain(toks, end)
            if offset == 0 and not variables:
                continue                              # `+ 0`: no arithmetic
            steps = offset
        elif end < len(toks) and toks[end][0] == '[' and matching(toks, end) is not None:
            close = matching(toks, end)
            steps = constant([t for t, _ in toks[end + 1:close]])
            if steps is None:
                continue
            variables, stop = [], close + 1
        else:
            continue
        out.append((i, start, obj_last, obj, casts, steps, variables, stop, decay))
    return out


def declared_names(toks):
    """Names a declaration statement (tokens) declares; [] when it is not a declaration."""
    if not toks or not is_ident(toks[0][0]) or toks[0][0] in ('return', 'goto', 'case', 'else', 'do', 'if', 'while',
                                                                 'for', 'switch', 'sizeof', 'break', 'continue'):
        return []
    words = [t for t, _ in toks]
    first = 0
    while first < len(words) and words[first] in TYPE_WORDS:
        first += 1
    if words[0] in ('struct', 'union', 'enum'):
        first += 1
    elif first == 0:
        first = 1                                     # a typedef name: `T name`, `T *name`, not a call `f(...)`
        if first >= len(words) or not (is_ident(words[first]) or words[first] == '*'):
            return []
    if first >= len(words) or not (is_ident(words[first]) or words[first] in ('*', '(')):
        return []
    names, depth, current = [], 0, []
    for token in words[first:] + [',']:
        if token in '([{':
            depth += 1
        elif token in ')]}':
            depth -= 1
        if depth == 0 and token == ',':
            stop = next((j for j, t in enumerate(current) if t in ('=', '[')), len(current))
            idents = [t for t in current[:stop] if is_ident(t) and t not in TYPE_WORDS]
            if idents:
                names.append(idents[-1])
            current = []
        else:
            current.append(token)
    return names


def scopes(text, head, body, end):
    """({local name: 'local' | 'static'}) of a function: its parameters and every declaration in its body."""
    names = {}
    params = text[head:body]
    inside = params[params.find('(') + 1:params.rfind(')')] if '(' in params else ''
    for part in inside.split(','):
        idents = re.findall(r'[A-Za-z_]\w*', part.split('[')[0])
        if idents:
            names[idents[-1]] = 'local'
    statement = []
    for token in [(m.group(0), m.start()) for m in TOKEN.finditer(text[body + 1:end - 1])] + [(';', 0)]:
        if token[0] in (';', '{', '}'):
            kind = 'static' if statement and statement[0][0] == 'static' else \
                ('extern' if statement and statement[0][0] == 'extern' else 'local')
            for name in declared_names(statement):
                if kind != 'extern':
                    names.setdefault(name, kind)
            statement = []
        else:
            statement.append(token)
    return names


def kind_of(obj, local):
    base = re.match(r'[A-Za-z_]\w*', obj).group(0)
    if '->' in obj:
        return 'member'
    frame = local.get(base) == 'local'
    part = obj != base
    return ('local' if frame else 'global') + ('-part' if part else '')


def scan_file(rel, sources):
    entry = sources.get(rel)
    text = entry['text']
    rows = []
    spans = [(None, 0, 0, len(text))]
    spans += [(n, h, b, e) for n, h, b, e in entry['functions']]
    covered = []
    for name, head, body, end in entry['functions']:
        covered.append((head, end))
    for name, head, body, end in spans:
        if name is None:
            # file scope: everything outside function definitions
            toks, local = [], {}
            last = 0
            for h, e in sorted(covered):
                toks += [(m.group(0), last + m.start()) for m in TOKEN.finditer(text[last:h])]
                last = e
            toks += [(m.group(0), last + m.start()) for m in TOKEN.finditer(text[last:])]
            function = '<global>'
        else:
            toks = [(m.group(0), body + 1 + m.start()) for m in TOKEN.finditer(text[body + 1:end - 1])]
            local = scopes(text, head, body, end)
            function = name
        for amp, start, obj_last, obj, casts, steps, variables, stop, decay in candidates(toks):
            cast = casts[-1] if casts else ''
            scale = scale_of(cast) if cast else None   # uncast: steps of sizeof(X), known after the probe
            rows.append(dict(file=rel, line=sources.line_of(rel, toks[amp][1]), function=function, object=obj,
                             cast=cast, steps=steps, scale=scale, variable=' '.join(variables),
                             kind=kind_of(obj, local), amp_offset=toks[amp][1],
                             obj_end=toks[obj_last][1], cast_pointee=cast[:-1].strip() if cast.endswith('*') else '',
                             in_function=name is not None, size='', decay=decay, array=None,
                             expression=' '.join(t for t, _ in toks[start:stop])[:200]))
    return rows


def probe_sizes(rows, root, flags, cc, registered, jobs):
    """Fill row['size'] (sizeof the object) and the scale of an unknown pointee, from one clang run per TU."""
    by_file = collections.defaultdict(list)
    for index, row in enumerate(rows):
        if row['file'] in registered:
            by_file[row['file']].append(index)
    message = re.compile(r"^.*?:(\d+):\d+: error: incompatible integer to pointer conversion initializing "
                         r"'(signed |unsigned )?char \(\*\)\[(\d+)\]\[(\d+)\]'")

    def one(item):
        rel, indexes = item
        raw = (root / rel).read_text(errors='replace')
        tail = []
        edits = []
        for index in indexes:
            row = rows[index]
            k = index + 1
            amp = '' if row['decay'] else '&'
            obj_text = raw[row['amp_offset'] + len(amp):row['obj_end'] + len(_last_token(raw, row['obj_end']))]
            probes = f'char (*__frame_probe)[sizeof({obj_text})][{k}] = 1; '
            if row['scale'] is None and row['cast_pointee']:
                probes += f"signed char (*__frame_type)[sizeof({row['cast_pointee']})][{k}] = 1; "
            if row['decay']:
                # 1 for an array (X differs from &*X while &X[0] matches it); 2 for a pointer; an error (no
                # answer) for a function or an integer
                probes += (f'unsigned char (*__frame_array)[(!__builtin_types_compatible_p(__typeof__({obj_text}), '
                           f'__typeof__(&*({obj_text}))) && __builtin_types_compatible_p(__typeof__(&({obj_text})[0]), '
                           f'__typeof__(&*({obj_text})))) ? 1 : 2][{k}] = 1; ')
            if row['in_function']:
                edits.append((row['amp_offset'], row['obj_end'] + len(_last_token(raw, row['obj_end'])),
                              f'({{ {probes}{amp}{obj_text}; }})'))
            else:
                tail.append(probes.replace('__frame_probe', f'__frame_probe_{k}')
                            .replace('__frame_type', f'__frame_type_{k}').replace('__frame_array', f'__frame_array_{k}'))
        for start, end, new in sorted(edits, reverse=True):
            raw = raw[:start] + new + raw[end:]
        with tempfile.TemporaryDirectory(prefix='frame_ptr.') as tmp:
            path = Path(tmp) / Path(rel).name
            path.write_text(f'#line 1 "{rel}"\n' + raw + '\n' + '\n'.join(tail) + '\n')
            result = subprocess.run(common.nice([cc, '-m32', *flags, '-fsyntax-only', '-w', '-Werror=int-conversion',
                                                 '-ferror-limit=0',
                                                 '-iquote', str((root / rel).parent), str(path)]),
                                    cwd=root, env=common.ENVIRONMENT, capture_output=True, text=True)
        found = {}
        for line in result.stderr.splitlines():
            match = message.match(line)
            if match:
                found[(int(match.group(4)), (match.group(2) or '').strip())] = int(match.group(3))
        return indexes, found

    for indexes, found in common.run_parallel(one, list(by_file.items()), jobs):
        for index in indexes:
            k = index + 1
            rows[index]['size'] = found.get((k, ''), '')
            if rows[index]['scale'] is None:
                rows[index]['scale'] = found.get((k, 'signed'))
            if rows[index]['decay']:
                rows[index]['array'] = found.get((k, 'unsigned')) == 1


def arrays_only(rows):
    """Drop decay candidates the probe did not show to be arrays (pointers, functions, integers, no TU)."""
    return [r for r in rows if not r.get('decay') or r.get('array')]


def _last_token(raw, offset):
    match = TOKEN.match(raw, offset)
    return match.group(0) if match else ''


def classify(row):
    if not row['cast'] and row['scale'] is None and row.get('size', '') != '':
        row['scale'] = row['size']
    scale = row['scale']
    row['offset'] = '' if scale is None else row['steps'] * scale
    size = row.get('size', '')
    if row['variable'] or scale is None:
        row['verdict'] = 'unknown'
    elif row['offset'] < 0:
        row['verdict'] = 'outside'
    elif row['offset'] == 0:
        row['verdict'] = 'inside'                     # ((T *)X)[0]: the object's own first bytes
    elif size == '':
        row['verdict'] = 'unknown'
    else:
        row['verdict'] = 'outside' if row['offset'] >= size else 'inside'
    return row


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    common.add_common_arguments(parser, NAME, needs_port=True)
    parser.add_argument('--cc', default='clang')
    parser.add_argument('--jobs', type=int, default=8)
    parser.add_argument('--only', nargs='+', help='files to scan (a partial run cannot check or write a baseline)')
    args = parser.parse_args(argv)
    if args.only and (args.check or args.write_baseline):
        parser.error('--only cannot check or write a baseline')
    if not args.port:
        parser.error('--port (or $PORT) is required (sizes come from a clang probe with the census flags)')
    root = args.root.resolve()
    started = time.time()
    sources = common.Sources(root)
    from seq_scan import game_files
    rows = [row for rel in (args.only or game_files(root)) for row in scan_file(rel, sources)]
    version = subprocess.check_output([args.cc, '--version'], text=True).splitlines()[0]
    flags, units = common.compile_setup(root, args.port, version)
    flags = [f for f in flags if f != '-g']
    probe_sizes(rows, root, flags, args.cc, set(units), args.jobs)
    rows = [classify(r) for r in arrays_only(rows)]
    out = common.prepare_out(args.out)
    common.write_tsv(out / 'frame_sites.tsv', FIELDS, rows)
    verdicts = collections.Counter(r['verdict'] for r in rows)
    flagged = [r for r in rows if r['verdict'] != 'inside']
    print(f'{NAME}: {len(rows)} sites in {time.time() - started:.0f}s: ' +
          ', '.join(f'{v} {verdicts[v]}' for v in ('outside', 'unknown', 'inside')))
    for row in flagged:
        print(f"{row['verdict']} {row['kind']} {row['file']}:{row['line']} {row['function']}: {row['expression']} "
              f"(offset {row['offset']}, size {row['size']})")
    return common.finish(args, NAME, flagged, KEY, extra=('verdict', 'kind'))


if __name__ == '__main__':
    sys.exit(main())
