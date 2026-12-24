#!/usr/bin/env python3
"""The exact move set P of a change: whole files that moved to a new path with their bytes unchanged.

    python3 tools/lint/exact_moves.py BASE [HEAD] [--root DIR] [--table TSV] [--strict] [--json]

A pair (old, new) is in P only when every one of these holds:
  1. it is a row of the reviewed move table: TSV when given, else HEAD's ledger/file_moves.tsv (columns old_path,
     new_path; `#` lines are comments). A table that names a path twice in either column, an unsafe path or a
     cycle is refused (MoveTableError), so the pairing is one to one. A file that moved twice has two rows, a -> b
     and b -> c, and both stay: the pair is the first path that BASE has and the last one, a -> c or b -> c. A
     path on the way that BASE or HEAD still has is no way: the chain stops there;
  2. `git diff --raw --no-renames --abbrev=40 BASE HEAD` deletes old (BASE has it, HEAD does not) and adds new
     (HEAD has it, BASE does not);
  3. blob(BASE:old) == blob(HEAD:new), and the file mode is the same.
Nothing else is a move here: a move with any edit, a delete beside an add of similar text (git's rename
detection), a delete beside an add of equal bytes that the table does not pair, a swap of two existing paths.
Every consumer treats those as an ordinary delete and add, under its usual rules.

The consumers (tools/preflight.py debt-scan and debt, tools/lint/ledger_refresh.py debt_ledger,
tools/lint/evidence_values.py, tools/lint/decl_agreement.py data pass, the landing's debt re-key, account and
cross-lane checks) all take P from here, so they agree on what a move is.

rekey_debt_baseline() moves BASE's debt allowances (tools/lint/debt_baseline.json by_file rows) from old to new for
the pairs of P, and check_debt_rekey() proves the result is BASE's baseline with keys moved and nothing else.

--strict exits 1 when a row the table gains between BASE and HEAD (every row, with --table) is not in P.
"""
from __future__ import annotations

import argparse
import collections
import copy
import json
from pathlib import Path, PurePosixPath
import subprocess
import sys

TABLE = 'ledger/file_moves.tsv'
COLUMNS = ('old_path', 'new_path')


class MoveTableError(ValueError):
    """the move table is malformed (a path twice, an unsafe path, missing columns)"""


class DebtRekeyError(ValueError):
    """BASE's debt allowances cannot follow the moves as pure key moves"""


def _git(root, *args, check=True):
    done = subprocess.run(['git', '--no-optional-locks', '-C', str(root), *args], capture_output=True)
    if check and done.returncode:
        raise RuntimeError('git %s: %s' % (' '.join(args[:3]), done.stderr.decode(errors='replace').strip()[:300]))
    return done


def _safe(path):
    p = PurePosixPath(path)
    return (bool(path) and str(p) == path and not p.is_absolute() and '..' not in p.parts and '\\' not in path
            and len(p.parts) >= 2 and p.parts[0] in ('src', 'include'))


def read_table(text):
    """[(old, new), ...] of a move table's text; MoveTableError unless the pairing is one to one."""
    rows, header = [], None
    for number, line in enumerate((text or '').splitlines(), 1):
        if not line.strip() or line.startswith('#'):
            continue
        fields = line.split('\t')
        if header is None:
            header = fields
            missing = [c for c in COLUMNS if c not in header]
            if missing:
                raise MoveTableError('move table header lacks %s' % ', '.join(missing))
            continue
        row = dict(zip(header, fields))
        old, new = row.get('old_path', ''), row.get('new_path', '')
        if not (_safe(old) and _safe(new)) or old == new:
            raise MoveTableError('move table line %d: unsafe or identical paths %r -> %r' % (number, old, new))
        rows.append((old, new))
    olds = collections.Counter(o for o, _ in rows)
    news = collections.Counter(n for _, n in rows)
    twice = sorted([p for p, c in olds.items() if c > 1] + [p for p, c in news.items() if c > 1])
    if twice:
        raise MoveTableError('move table names a path twice: %s' % ', '.join(twice[:5]))
    step, done = dict(rows), set()
    for start in step:
        way = {}                                # in order, so a cycle can be shown
        while start in step and start not in done and start not in way:
            way[start] = None
            start = step[start]
        if start in way:
            raise MoveTableError('move table goes in a circle: %s' % ' -> '.join([*list(way)[list(way).index(start):][:5], start]))
        done.update(way)
    return rows


def show(root, rev, path):
    done = _git(root, 'show', '%s:%s' % (rev, path), check=False)
    return done.stdout.decode('utf-8', 'surrogateescape') if done.returncode == 0 else None


def load_table(root, rev='HEAD', table=None):
    """The reviewed move table: a list of pairs, a TSV path, or (None) the table committed at rev."""
    if isinstance(table, (list, tuple, dict)):
        rows = list(table.items()) if isinstance(table, dict) else [tuple(r) for r in table]
        text = 'old_path\tnew_path\n' + ''.join('%s\t%s\n' % r for r in rows)
        return read_table(text)
    if table is not None:
        return read_table(Path(table).read_text())
    return read_table(show(root, rev, TABLE) or '')


def raw_changes(root, base, head='HEAD'):
    """{path: (status, mode at BASE, mode at HEAD, blob at BASE, blob at HEAD)} from git diff --raw --no-renames."""
    out = _git(root, 'diff', '--raw', '--no-renames', '--abbrev=40', '-z', base, head).stdout.decode('utf-8', 'surrogateescape')
    parts = out.split('\0')
    changes = {}
    i = 0
    while i + 1 < len(parts):
        meta, path = parts[i], parts[i + 1]
        i += 2
        if not meta.startswith(':'):
            continue
        mode_a, mode_b, blob_a, blob_b, status = meta[1:].split()
        changes[path] = (status[0], mode_a, mode_b, blob_a, blob_b)
    return changes


def explain(root, base, head='HEAD', table=None):
    """(P as {old: new}, [(old, new, why not)]) for the rows of the move table.

    A pair that goes over several rows is in P under its two ends, and none of its rows is in the second list."""
    rows = load_table(root, head, table)
    if not rows:
        return {}, []
    changes, step = raw_changes(root, base, head), dict(rows)

    def stands(path):
        return any(_git(root, 'cat-file', '-e', '%s:%s' % (rev, path), check=False).returncode == 0 for rev in (base, head))
    moves, refused = {}, []
    for old, new in rows:
        a, last = changes.get(old), new
        while a is not None and a[0] == 'D' and last in step and not stands(last):
            last = step[last]                   # it moved on
        b = changes.get(last)
        if a is None or a[0] != 'D':
            why = 'BASE..HEAD does not delete %s' % old
        elif b is None or b[0] != 'A':
            why = 'BASE..HEAD does not add %s' % last
        elif a[3] != b[4]:
            why = 'the bytes differ'
        elif a[1] != b[2]:
            why = 'the file mode differs'
        else:
            moves[old] = last
            continue
        refused.append((old, new, why))
    whole = carried(moves, rows)
    return moves, [r for r in refused if r[:2] not in whole]


def carried(moves, rows):
    """The rows that the pairs of P go over: all of a chain, for a BASE before its first move."""
    step, out = dict(rows), set()
    for old, last in moves.items():
        while old != last and old in step:
            out.add((old, step[old]))
            old = step[old]
    return out


def exact_moves(root, base, head='HEAD', table=None):
    """P: {old path: new path} of the exact moves BASE..HEAD (module docstring)."""
    return explain(root, base, head, table)[0]


def added_rows(root, base, head='HEAD'):
    """Rows of HEAD's committed table that BASE's table does not have (the moves this change claims)."""
    before = set(read_table(show(root, base, TABLE) or ''))
    return [r for r in load_table(root, head) if r not in before]


def map_back(moves):
    """{new: old} of P."""
    return {new: old for old, new in moves.items()}


# ------------------------------------------------------------------------------- debt allowances follow P
def _files(record):
    return {d + '/' + n: row for d, rows in (record.get('by_file') or {}).items() for n, row in rows.items()}


def rekey_debt_baseline(record, moves):
    """BASE's debt baseline (parsed JSON) with each moved file's by_file row under its new path: (record, moved keys).
    Refuses (DebtRekeyError) a destination that already holds a row at BASE and is not itself moved away."""
    out = copy.deepcopy(record)
    files = _files(record)
    moved = {old: new for old, new in moves.items() if old in files}
    for old, new in sorted(moved.items()):
        if new in files and new not in moved:
            raise DebtRekeyError('destination %s already has a debt row at BASE (and is not moved away)' % new)
    new_files = {rel: row for rel, row in files.items() if rel not in moved}
    for old, new in moved.items():
        if not new.endswith('.c') or not new.startswith('src/'):
            raise DebtRekeyError('a debt row cannot move to %s (not a src/ .c path)' % new)
        if new in new_files:
            raise DebtRekeyError('two rows would land on %s' % new)
        new_files[new] = copy.deepcopy(files[old])
    by_file = {}
    for rel in sorted(new_files):
        d, n = rel.rsplit('/', 1)
        by_file.setdefault(d, {})[n] = new_files[rel]
    out['by_file'] = by_file
    problems = check_debt_rekey(record, out, moves)
    if problems:
        raise DebtRekeyError('; '.join(problems[:3]))
    return out, sorted(moved)


def check_debt_rekey(before, after, moves):
    """[problem, ...] unless `after` is `before` with exactly the by_file rows of P's old paths moved to their new
    paths: every other top-level part equal, every other row equal, each moved row equal to its source, the moved-key
    set equal to {old in P with a BASE row}, no destination that held a row at BASE (unless moved away), the value
    multiset unchanged."""
    problems = []
    if set(before) != set(after):
        problems.append('the top-level parts differ')
    for key in sorted(set(before) & set(after)):
        if key != 'by_file' and before[key] != after[key]:
            problems.append('%s changed' % key)
    fb, fa = _files(before), _files(after)
    expect = {old: new for old, new in moves.items() if old in fb}
    gone, came = set(fb) - set(fa), set(fa) - set(fb)
    if gone != set(expect) - set(expect.values()):
        problems.append('the keys that left (%d) are not the moved files with a BASE row (%d)'
                        % (len(gone), len(set(expect) - set(expect.values()))))
    if came != set(expect.values()) - set(expect):
        problems.append('the keys that arrived are not the destinations of the moved rows')
    for old, new in expect.items():
        if new in fb and new not in expect:
            problems.append('destination %s held a row at BASE' % new)
        if fa.get(new) != fb[old]:
            problems.append('%s -> %s: the row changed' % (old, new))
    moved_dest = set(expect.values())
    for rel in set(fb) & set(fa):
        if rel not in moved_dest and fa[rel] != fb[rel]:
            problems.append('%s: a row that did not move changed' % rel)
    values = lambda f: collections.Counter(json.dumps(v, sort_keys=True) for v in f.values())
    if values(fb) != values(fa):
        problems.append('the multiset of rows changed')
    for d, rows in (after.get('by_file') or {}).items():
        if not rows:
            problems.append('empty folder %s' % d)
    return problems


def baseline_text(record):
    """debt_check.py's own serialisation when it is beside this file, else sorted JSON."""
    path = Path(__file__).resolve().parent / 'debt_check.py'
    if not path.is_file():
        return json.dumps(record, sort_keys=True, separators=(',', ':')) + '\n'
    import importlib.util
    here = str(path.parent)
    added = here not in sys.path
    if added:                       # debt_check imports its own neighbours
        sys.path.append(here)
    try:
        spec = importlib.util.spec_from_file_location('exact_moves_debt_check', path)
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        return module.baseline_text(record)
    finally:
        if added:
            sys.path.remove(here)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('base')
    parser.add_argument('head', nargs='?', default='HEAD')
    parser.add_argument('--root', type=Path, default=Path(__file__).resolve().parents[2])
    parser.add_argument('--table', type=Path, help='the reviewed move table (default: HEAD\'s %s)' % TABLE)
    parser.add_argument('--strict', action='store_true',
                        help='exit 1 when a row the table gains BASE..HEAD (every row, with --table) is not in P')
    parser.add_argument('--json', action='store_true', help='print P as JSON {old: new}')
    args = parser.parse_args(argv)
    try:
        moves, refused = explain(args.root, args.base, args.head, args.table)
        claimed = load_table(args.root, args.head, args.table) if args.table else added_rows(args.root, args.base, args.head)
    except (MoveTableError, RuntimeError) as e:
        print('exact moves: %s' % e, file=sys.stderr)
        return 2
    if args.json:
        print(json.dumps(moves, indent=1, sort_keys=True))
    else:
        for old, new in sorted(moves.items()):
            print('%s\t%s' % (old, new))
    for old, new, why in refused:
        print('not a move: %s -> %s: %s' % (old, new, why), file=sys.stderr)
    whole = carried(moves, load_table(args.root, args.head, args.table))
    missing = [r for r in claimed if tuple(r) not in whole]
    print('exact moves: %d pairs in P; %d table rows claimed by this change, %d of them not exact'
          % (len(moves), len(claimed), len(missing)), file=sys.stderr)
    return 1 if args.strict and missing else 0


if __name__ == '__main__':
    sys.exit(main())
