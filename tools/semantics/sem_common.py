"""Shared pieces of the report-only semantic lints (tools/semantics/*.py).

Each lint writes a findings TSV under --out (default work/semantics/<lint>) and compares its open sites with a
committed baseline TSV in tools/semantics/baselines/.  Baseline rows are keyed without line numbers (class, file,
function and the site's own text), with the number of sites per key, so an edit that only moves a site does not
fail --check; a key whose site count rises, or a new key, does.
"""
from __future__ import annotations

import collections
from concurrent.futures import ThreadPoolExecutor
import csv
import os
from pathlib import Path
import re
import subprocess
import sys

HERE = Path(__file__).resolve().parent
TOOLS = HERE.parent
REPO = TOOLS.parent
BASELINES = HERE / 'baselines'
sys.path.insert(0, str(TOOLS / 'lint'))
sys.path.insert(0, str(TOOLS))

# blank comments and string/char literal contents, keeping every newline so offsets map to lines
COMMENT_OR_STRING = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
PREPROCESSOR = re.compile(r'^[ \t]*#.*(?:\\\n.*)*', re.M)
NOT_FUNCTIONS = frozenset('if while for switch return sizeof do else'.split())


def blank(text, preprocessor=True):
    """Comments, string/char literals (and preprocessor lines) replaced by spaces; newlines kept."""
    def spaces(match):
        value = match.group(0)
        if value.startswith(('"', "'")):
            return value[0] + re.sub(r'[^\n]', ' ', value[1:-1]) + value[-1]
        return re.sub(r'[^\n]', ' ', value)
    text = COMMENT_OR_STRING.sub(spaces, text)
    if preprocessor:
        text = PREPROCESSOR.sub(lambda m: re.sub(r'[^\n]', ' ', m.group(0)), text)
    return text


# name ( parameters ) [K&R parameter declarations;] -- each repetition ends at its ';', so nothing backtracks
HEADER = re.compile(r'([A-Za-z_]\w*)\s*\(([^;{}]*)\)((?:[^;{}()]*;)*)\s*$')


def functions(text):
    """[(name, header_start, body_start, body_end)] of top-level function definitions in blanked text.  A K&R
    definition's parameter declarations (`f(x) u16 x; {`) belong to its header."""
    result, depth, last, starts = [], 0, 0, [0]
    for match in re.finditer(r'[{};]', text):
        char = match.group(0)
        if char == '{':
            if depth == 0:
                found = None
                if '=' not in text[last:match.start()]:
                    # the header is the last depth-0 statement, or (K&R) the last one holding '(' plus the
                    # parameter declarations after it
                    for start in reversed(starts[-24:]):
                        if '(' in text[start:match.start()]:
                            found = HEADER.search(text, start, match.start())
                            break
                if found and found.group(1) not in NOT_FUNCTIONS and '=' not in found.group(0):
                    result.append([found.group(1), found.start(), match.start(), None])
                else:
                    result.append([None, last, match.start(), None])
            depth += 1
        elif char == '}':
            depth = max(depth - 1, 0)
            if depth == 0:
                if result and result[-1][3] is None:
                    result[-1][3] = match.end()
                last = match.end()
                starts = [last]
        elif depth == 0:
            last = match.end()
            starts.append(last)
    return [tuple(r) for r in result if r[0] and r[3] is not None]


class Sources:
    """Cached source text, blanked text, line starts and function spans of repo files."""

    def __init__(self, root):
        self.root = Path(root)
        self.cache = {}

    def get(self, rel):
        if rel not in self.cache:
            try:
                raw = (self.root / rel).read_text(errors='replace')
            except OSError:
                raw = ''
            text = blank(raw)
            starts = [0] + [m.end() for m in re.finditer('\n', raw)]
            self.cache[rel] = dict(raw=raw, text=text, starts=starts, functions=functions(text))
        return self.cache[rel]

    def offset(self, rel, line, column=1):
        starts = self.get(rel)['starts']
        return starts[min(max(line, 1), len(starts)) - 1] + max(column, 1) - 1

    def line_of(self, rel, offset):
        import bisect
        return bisect.bisect_right(self.get(rel)['starts'], offset)

    def function_at(self, rel, line, column=1):
        """Name of the function whose definition (header or body) holds the location, else <global>."""
        offset = self.offset(rel, line, column)
        for name, head, _body, end in self.get(rel)['functions']:
            if head <= offset < end:
                return name
        return '<global>'

    def line_text(self, rel, line):
        raw = self.get(rel)['raw'].splitlines()
        return ' '.join(raw[line - 1].split()) if 0 < line <= len(raw) else ''


def compile_setup(root, port, compiler_id):
    """(flags, units) of the native lint census without its -W selection and gcc-only diagnostic knobs."""
    import lint_build
    flags = lint_build.native_flags(Path(port).resolve(), Path(root).resolve(), compiler_id)
    drop = {'-W' + w for w in lint_build.WARNINGS} | {'-fmax-errors=0', '-fmessage-length=0'}
    flags = [f for f in flags if f not in drop]
    return flags, lint_build.units(Path(root).resolve())


def sanitize(text, root, port=None):
    text = text.replace(str(Path(root).resolve()) + '/', '')
    if port:
        text = text.replace(str(Path(port).resolve()), '$PORT')
    return text


def run_parallel(function, items, jobs, label=''):
    """Yield function(item) in order, from a thread pool of `jobs` workers; progress on stderr."""
    with ThreadPoolExecutor(max_workers=max(1, jobs)) as pool:
        for index, result in enumerate(pool.map(function, items), 1):
            if label and index % 1000 == 0:
                print(f'{label}: {index}/{len(items)}', file=sys.stderr, flush=True)
            yield result


def nice(command):
    return ['nice', '-n', '10', *command]


ENVIRONMENT = dict(os.environ, LC_ALL='C')


def write_tsv(path, fields, rows, comments=()):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open('w', newline='') as stream:
        for line in comments:
            stream.write('# ' + line + '\n')
        writer = csv.DictWriter(stream, fields, delimiter='\t', lineterminator='\n', extrasaction='ignore')
        writer.writeheader()
        writer.writerows(rows)


def read_tsv(path):
    path = Path(path)
    if not path.is_file():
        return None
    lines = [line for line in path.read_text().splitlines() if not line.startswith('#')]
    return list(csv.DictReader(lines, delimiter='\t'))


def keyed(rows, key):
    """{key tuple: site count} of open rows."""
    return collections.Counter(tuple(r[k] for k in key) for r in rows)


def baseline_rows(rows, key, extra=()):
    """One baseline row per key: the key fields, the site count and the current lines (informational)."""
    grouped = collections.OrderedDict()
    for row in sorted(rows, key=lambda r: tuple(r[k] for k in key) + (int(r.get('line') or 0),)):
        k = tuple(row[f] for f in key)
        group = grouped.setdefault(k, dict({f: row[f] for f in key}, sites=0, lines=[],
                                           **{f: row.get(f, '') for f in extra}))
        group['sites'] += 1
        if row.get('line'):
            group['lines'].append(str(row['line']))
    for group in grouped.values():
        group['lines'] = ','.join(group['lines'])
    return list(grouped.values())


def new_sites(rows, baseline, key):
    """Open rows above the baseline: for each key whose site count rose, its rows (all of a new key's)."""
    recorded = collections.Counter({tuple(r[k] for k in key): int(r['sites']) for r in baseline or []})
    current = keyed(rows, key)
    risen = {k for k, n in current.items() if n > recorded.get(k, 0)}
    return [r for r in rows if tuple(r[k] for k in key) in risen], \
        {k: (recorded.get(k, 0), current[k]) for k in risen}


def finish(args, name, rows, key, extra=(), notes=()):
    """Shared --write-baseline / --check tail.  Returns the exit code."""
    path = args.baseline
    if args.write_baseline:
        write_tsv(path, [*key, *extra, 'sites', 'lines'], baseline_rows(rows, key, extra),
                  comments=[f'{name} baseline: open sites keyed by {", ".join(key)}; lines are informational',
                            *notes])
        print(f'baseline written: {path} ({len(rows)} sites)')
        return 0
    if args.check:
        baseline = read_tsv(path)
        if baseline is None:
            print(f'{name}: no baseline at {path}', file=sys.stderr)
            return 2
        fresh, risen = new_sites(rows, baseline, key)
        for k, (was, now) in sorted(risen.items()):
            print(f'NEW {name}: ' + ' | '.join(k) + f': sites {was} -> {now}')
        for row in fresh:
            print(f"    at {row.get('file')}:{row.get('line')}")
        print(f'{name} check: ' + ('FAIL' if risen else 'PASS') + f' ({len(rows)} open sites, {len(risen)} keys above '
              'the baseline)')
        return 1 if risen else 0
    return 0


def add_common_arguments(parser, name, needs_port=False):
    parser.add_argument('--root', type=Path, default=REPO)
    if needs_port:
        parser.add_argument('--port', type=Path, default=os.environ.get('PORT'),
                            help='private port directory containing tools/build.py and include/ (default $PORT)')
    parser.add_argument('--out', type=Path, default=Path('work/semantics') / name)
    parser.add_argument('--baseline', type=Path, default=BASELINES / f'{name}.tsv')
    actions = parser.add_mutually_exclusive_group()
    actions.add_argument('--check', action='store_true', help='fail (exit 1) on open sites the baseline does not hold')
    actions.add_argument('--write-baseline', action='store_true', help='record the current open sites as the baseline')


def prepare_out(out):
    out = Path(out).resolve()
    out.mkdir(parents=True, exist_ok=True)
    (out / '.ignore').write_text('*\n')
    return out


# ---------------------------------------------------------------- tokens

TOKEN = re.compile(r'[A-Za-z_]\w*|0[xX][0-9A-Fa-f]+[uUlL]*|\d+[uUlL]*|->|\+\+|--|&&|\|\||<<=|>>=|<<|>>|'
                   r'[-+*/%&|^!=<>]=|"[^"\n]*"|\'[^\'\n]*\'|\S')
KEYWORDS = frozenset('''if while for switch return sizeof else do case default goto break continue struct union
enum typedef extern static const volatile unsigned signed void char short int long register float double
__typeof__ typeof __attribute__ __extension__ asm __asm__ inline __inline__'''.split())
SCALAR_SIZES = {
    'u8': 1, 's8': 1, 'char': 1, 'unsigned char': 1, 'signed char': 1, 'void': 1, 'bool': 1,
    'u16': 2, 's16': 2, 'short': 2, 'unsigned short': 2, 'signed short': 2,
    'u32': 4, 's32': 4, 'int': 4, 'unsigned int': 4, 'unsigned': 4, 'signed int': 4, 'long': 4,
    'unsigned long': 4, 'signed long': 4, 'float': 4, 'f32': 4,
    'u64': 8, 's64': 8, 'long long': 8, 'unsigned long long': 8, 'double': 8, 'f64': 8,
}
TYPE_WORDS = frozenset('''const volatile struct union enum unsigned signed char short int long void float double
register static extern'''.split())
def is_ident(token):
    return bool(token) and (token[0].isalpha() or token[0] == '_')


def tokens(text, start=0, end=None):
    """[(token, offset)] of text[start:end]."""
    return [(m.group(0), start + m.start()) for m in TOKEN.finditer(text[start:end])]


def matching(toks, index):
    """Index of the bracket closing toks[index], or None."""
    opening = toks[index][0]
    closing = {'(': ')', '[': ']', '{': '}'}[opening]
    depth = 0
    for j in range(index, len(toks)):
        if toks[j][0] == opening:
            depth += 1
        elif toks[j][0] == closing:
            depth -= 1
            if depth == 0:
                return j
    return None


def path_at(toks, i):
    """(text, end) of the access path starting at identifier toks[i]: postfix . -> and [..]."""
    text, j = toks[i][0], i + 1
    while j < len(toks):
        if toks[j][0] in ('.', '->') and j + 1 < len(toks) and is_ident(toks[j + 1][0]):
            text += toks[j][0] + toks[j + 1][0]
            j += 2
        elif toks[j][0] == '[':
            close = matching(toks, j)
            if close is None:
                break
            text += '[' + ' '.join(t for t, _ in toks[j + 1:close]) + ']'
            j = close + 1
        else:
            break
    return text, j


def unary_position(toks, i):
    """Whether toks[i] stands where a unary operator does: not after an operand (a cast's ')' is no operand)."""
    prev = toks[i - 1][0] if i else ''
    if prev == ')' and cast_type(toks, i - 1):
        return True
    return not i or not (is_ident(prev) or prev in (')', ']') or prev[0].isdigit() or prev in ('++', '--'))


def cast_type(toks, close):
    """(open, type text) when toks[close] == ')' ends a cast, else None.  A cast holds type words, typedef names
    and stars only, and either ends with '*', holds a type keyword or is a known scalar typedef."""
    depth, open_ = 0, None
    for j in range(close, -1, -1):
        if toks[j][0] == ')':
            depth += 1
        elif toks[j][0] == '(':
            depth -= 1
            if depth == 0:
                open_ = j
                break
    if open_ is None or open_ == close - 1:
        return None
    inner = [t for t, _ in toks[open_ + 1:close]]
    if not all(is_ident(t) or t == '*' for t in inner):
        return None
    words = [t for t in inner if t != '*']
    if not words or (open_ and is_ident(toks[open_ - 1][0]) and toks[open_ - 1][0] not in ('return', 'sizeof')):
        return None                                   # a call's argument list, not a cast
    text = ' '.join(inner).replace(' *', '*').replace('*', ' *').strip()
    if inner[-1] == '*' or set(words) & TYPE_WORDS or ' '.join(words) in SCALAR_SIZES:
        return open_, ' '.join(text.split())
    return None
