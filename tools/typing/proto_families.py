#!/usr/bin/env python3
"""Census of the function names declared with several signatures: one row per name, ranked by declarations.

    proto_families.py [--root DIR] --out FAMILIES.tsv [--sites SITES.tsv] [--calls CALLS.tsv]
                      [--exclude-tsv TSV ...] [--exclude-prefix src/town/player ...]
                      [--counter build/readcounts/signature_conflicts.tsv]

A name is in the census when its definitions and declaration sites in src/ and include/ carry two or more
distinct signature keys (tools/typing/sig_census.py: typedefs expanded, `None` parameters for an
unprototyped `f()` declaration).  Per name (FAMILIES.tsv):

  * the owning header the header planner gives it (or its hold reason), the definitions (file, prototype,
    the images their production recipes link into), the declarations (count, K&R count, header count);
  * the signature forms with their counts, and whether a form differs from the definition only in
    parameter or return width (an integer narrower or wider than the definition's);
  * the units that call it, the calls, and the calls whose arguments carry a leading value cast;
  * `floor`: the row of ledger/prototype_floors.jsonl for the name (status/class), if any;
  * `in_counter`: the name is a row of the debt counter's list (--counter: tools/lint/readcounts.py
    signature_conflicts.tsv, which leaves out unprototyped declarations, K&R definitions and statics, so
    a name whose only disagreement is an `f()` declaration is in this census but not in the counter);
  * `owned_elsewhere`: the name is listed in an --exclude-tsv (first column, header skipped) or a
    definition lies under an --exclude-prefix (another lane owns it right now: leave it).

SITES.tsv: one row per declaration (name, file, line, header or .c, K&R or prototyped, its key, text).
CALLS.tsv: one row per (name, calling unit): calls, calls with an argument cast, the casts.
Read-only.
"""
from __future__ import annotations

import argparse
import collections
import csv
import json
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(HERE.parent))

import proto_census as PC  # noqa: E402

INT_TYPES = ('s8', 'u8', 's16', 'u16', 's32', 'u32', 'int', 'unsigned int', 'short', 'unsigned short',
             'char', 'unsigned char', 'signed char', 'long', 'unsigned long', 'unsigned')


def key_text(key):
    ret, params, varargs = key
    r = ret[0] + '*' * ret[1]
    if params is None:
        return r + ' ()'
    ps = [p[0] + '*' * p[1] for p in params] + (['...'] if varargs else [])
    return r + ' (' + ', '.join(ps or ['void']) + ')'


def is_int(part):
    return part[1] == 0 and part[0] in INT_TYPES


def difference_kind(key, def_key):
    """How a site key differs from the definition's: 'same', 'knr' (unprototyped), 'arity', 'int_width'
    (only integer parameter/return types differ), 'pointer' (only pointee types differ), 'mixed'."""
    if def_key is None:
        return 'no_definition'
    if key == def_key:
        return 'same'
    ret, params, varargs = key
    dret, dparams, dvarargs = def_key
    if params is None:
        return 'knr' if ret == dret else 'knr_ret'
    if dparams is None or len(params) != len(dparams) or varargs != dvarargs:
        return 'arity'
    kinds = set()
    for a, b in zip((ret,) + tuple(params), (dret,) + tuple(dparams)):
        if a == b:
            continue
        if is_int(a) and is_int(b):
            kinds.add('int_width')
        elif a[1] and b[1]:
            kinds.add('pointer')
        else:
            kinds.add('mixed')
    return kinds.pop() if len(kinds) == 1 else 'mixed'


def excluded_names(paths):
    out = set()
    for p in paths:
        with open(p) as fh:
            rows = csv.reader(fh, delimiter='\t')
            next(rows, None)
            out.update(r[0] for r in rows if r)
    return out


def image_index(root):
    """{source: sorted image names its non-projection production recipes link into}, {source: placed copies}."""
    root = Path(root)
    recipe_images = collections.defaultdict(set)
    for p in sorted((root / 'build/.state/images').glob('*.json')):
        data = json.loads(p.read_bytes())
        for u in data.get('units', ()):
            recipe_images[u['recipe']].add(p.stem)
    images, placed = collections.defaultdict(set), collections.Counter()
    for p in sorted((root / 'build/.state/recipes').glob('*.json')):
        spec = json.loads(p.read_bytes())
        src = spec.get('source')
        if not src or p.stem not in recipe_images:
            continue
        if spec.get('projection'):
            placed[src] += 1
        else:
            images[src] |= recipe_images[p.stem]
    return {k: sorted(v) for k, v in images.items()}, placed


def call_summary(text, name):
    """(calls, calls with a leading value cast on an argument, Counter of casts) of `name` in a C text."""
    calls = PC.calls(text, name)
    with_cast, casts = 0, collections.Counter()
    for _off, _line, _func, args, _ctx, _spans in calls:
        cs = [PC.leading_cast(a) for a in args]
        if any(cs):
            with_cast += 1
        casts.update(c for c in cs if c)
    return len(calls), with_cast, casts


def family_row(info, floors, excluded, exclude_prefixes, images, placed, texts):
    """One FAMILIES.tsv row (dict) for a sig_census NameInfo; `texts(rel)` returns a file's text."""
    defs = [d for d in info.definitions if not d.static]
    def_key = info.def_keys[0] if len(set(info.def_keys)) == 1 and info.def_keys else None
    forms = collections.Counter(key_text(s.key) for s in info.sites)
    kinds = collections.Counter(difference_kind(s.key, def_key) for s in info.sites)
    calls = with_cast = 0
    units = 0
    for rel in info.users:
        n, c, _ = call_summary(texts(rel), info.name)
        if n:
            units += 1
        calls += n
        with_cast += c
    owned = info.name in excluded or any(d.path.startswith(p) for d in info.definitions for p in exclude_prefixes)
    floor = floors.get(info.name)
    return dict(
        name=info.name, declarations=len(info.sites), knr=sum(1 for s in info.sites if s.key[1] is None),
        in_headers=sum(1 for s in info.sites if s.in_header), signatures=len(info.keys),
        owner=info.owner or '', hold='' if info.owner else (info.row.reason if info.row is not None else 'no_definition'),
        definitions=len(defs), static_definitions=len(info.definitions) - len(defs),
        definition=' | '.join(f'{d.path}: {" ".join(d.proto.split())}' for d in defs)[:600],
        def_images=' | '.join(','.join(images.get(d.path, ['-'])[:6]) + (f' +{placed[d.path]} placed' if placed.get(d.path) else '')
                              for d in defs)[:300],
        def_key=key_text(def_key) if def_key else '-',
        differences=','.join(f'{k}:{n}' for k, n in sorted(kinds.items())),
        forms=' | '.join(f'{f} x{n}' for f, n in forms.most_common())[:800],
        users=len(info.users), calling_units=units, calls=calls, calls_with_arg_cast=with_cast,
        header_users=len(info.header_users),
        floor=(f'{floor.get("status")}:{floor.get("floor_class")}' if floor else ''),
        owned_elsewhere='yes' if owned else '')


FAMILY_COLUMNS = ('rank', 'name', 'declarations', 'knr', 'in_headers', 'signatures', 'owner', 'hold', 'definitions',
                  'static_definitions', 'definition', 'def_images', 'def_key', 'differences', 'forms', 'users',
                  'calling_units', 'calls', 'calls_with_arg_cast', 'header_users', 'floor', 'in_counter', 'owned_elsewhere')


def rank(rows):
    rows = sorted(rows, key=lambda r: (-r['declarations'], -r['calls'], r['name']))
    for i, r in enumerate(rows, 1):
        r['rank'] = i
    return rows


def write_tsv(path, columns, rows):
    with open(path, 'w') as fh:
        fh.write('\t'.join(columns) + '\n')
        for r in rows:
            fh.write('\t'.join(str(r.get(c, '')).replace('\t', ' ').replace('\n', ' ') for c in columns) + '\n')


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--root', type=Path, default=HERE.parents[1])
    ap.add_argument('--out', type=Path, required=True)
    ap.add_argument('--sites', type=Path)
    ap.add_argument('--calls', type=Path)
    ap.add_argument('--exclude-tsv', type=Path, nargs='*', default=[])
    ap.add_argument('--exclude-prefix', nargs='*', default=[])
    ap.add_argument('--counter', type=Path, help="the debt counter's signature_conflicts.tsv (in_counter column)")
    args = ap.parse_args(argv)
    root = args.root.resolve()
    import sig_census as SC
    census = SC.Census(root, log=lambda m: print(m, file=sys.stderr))
    infos = census.conflicts()
    floors = {}
    fp = root / 'ledger/prototype_floors.jsonl'
    if fp.is_file():
        for line in fp.read_text().splitlines():
            if line.strip():
                r = json.loads(line)
                floors[r['name']] = r
    excluded = excluded_names(args.exclude_tsv)
    images, placed = image_index(root)
    cache = {}

    def texts(rel):
        if rel not in cache:
            cache[rel] = (root / rel).read_bytes().decode('utf-8', 'surrogateescape')
        return cache[rel]
    rows = rank([family_row(i, floors, excluded, args.exclude_prefix, images, placed, texts) for i in infos])
    counter = excluded_names([args.counter]) if args.counter else None
    for r in rows:
        r['in_counter'] = '' if counter is None else ('yes' if r['name'] in counter else 'no')
    write_tsv(args.out, FAMILY_COLUMNS, rows)
    if args.sites:
        srows = []
        for i in infos:
            dk = i.def_keys[0] if len(set(i.def_keys)) == 1 and i.def_keys else None
            for s in i.sites:
                srows.append(dict(name=i.name, file=s.path, line=s.line, where='header' if s.in_header else 'c',
                                  form='knr' if s.key[1] is None else 'prototyped', key=key_text(s.key),
                                  difference=difference_kind(s.key, dk), cls=s.cls, text=' '.join(s.text.split())[:240]))
        write_tsv(args.sites, ('name', 'file', 'line', 'where', 'form', 'key', 'difference', 'cls', 'text'), srows)
    if args.calls:
        crows = []
        for i in infos:
            for rel in i.users:
                n, c, casts = call_summary(texts(rel), i.name)
                if n:
                    crows.append(dict(name=i.name, file=rel, calls=n, calls_with_arg_cast=c,
                                      casts=','.join(f'{k}:{v}' for k, v in sorted(casts.items()))))
        write_tsv(args.calls, ('name', 'file', 'calls', 'calls_with_arg_cast', 'casts'), crows)
    owned = sum(1 for r in rows if r['owned_elsewhere'])
    print(json.dumps(dict(names=len(rows), declarations=sum(r['declarations'] for r in rows),
                          owned_elsewhere=owned, held_by_planner=sum(1 for r in rows if r['hold']),
                          with_floor=sum(1 for r in rows if r['floor']),
                          several_definitions=sum(1 for r in rows if r['definitions'] > 1),
                          in_counter=sum(1 for r in rows if r['in_counter'] == 'yes'))))
    return 0


if __name__ == '__main__':
    sys.exit(main())
