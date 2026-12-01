#!/usr/bin/env python3
"""Union shape families: the live unions of ledger/unions.jsonl keyed by their byte shape.

    union_shapes.py [--root .] [--hold-reason R ...] [--shared-dir include/shared] [--proposals P.tsv]
                    --out shape_families.tsv

A union's SHAPE is the set of its members, each member the set of its leaves (byte offset, type, array
lengths; member and leaf names, padding and declaration order ignored): `union { s32 word; struct { u16 lo;
s16 hi; } half; }` and `union { struct { s32 v; } at00; struct { u8 pad[2]; s16 v; } at02; ... }` share the leaves
(0, s32) and (2, s16).  Types are compared after the tree's spellings are made one (int = s32, unsigned short =
u16, long = s32).  The selected rows (default: hold reasons no_single_view_spelling and bytes_need_both_views)
are grouped by shape; each family lists its copies, files and member names, and the named shared unions
(typedef unions declared under --shared-dir) that COVER it: every leaf of the copy is a leaf of the shared type
at the same offset and type, and the sizes agree (the shared type may have more members).  The shared type's
own ledger row status is shown.  A family without a shared type and with five or more copies takes the
proposal columns from --proposals (shape, name, home, views, evidence), written by a reviewer.
"""
from __future__ import annotations

import argparse
import collections
import csv
import json
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE.parent), str(HERE)]

import union_view_retire as UVR  # noqa: E402

DEFAULT_REASONS = ('no_single_view_spelling', 'bytes_need_both_views')


def member_shape(member: dict) -> tuple | None:
    if member is None or member.get('leaves') is None:
        return None
    return tuple(sorted((l['offset'], UVR.canon_leaf_type(l['type']), tuple(l['dims']))
                        for l in UVR.leaf_table(member).values()))


def union_shape(members) -> tuple | None:
    shapes = [member_shape(m) for m in members]
    if any(s is None for s in shapes):
        return None
    return tuple(sorted(set(shapes)))


def shape_text(shape) -> str:
    def leaf(l):
        return f'{l[1]}{"".join(f"[{d}]" for d in l[2])}@{l[0]}'
    return ' | '.join('{' + ', '.join(leaf(l) for l in m) + '}' if len(m) > 1 else leaf(m[0]) for m in shape)


def covers(big, small) -> bool:
    leaves = {l for m in big for l in m}
    return all(l in leaves for m in small for l in m)


def locate(root: Path, rows, named):
    """{id: (Loc, shape, size)} for the rows whose union is found and laid out."""
    by_id = {r['id']: r for r in rows}
    out = {}
    for r in rows:
        if r['status'] == 'retired':
            continue
        try:
            loc = UVR.Loc(root, r, by_id, named)
        except (OSError, ValueError):
            continue
        if not loc.found:
            continue
        shape = union_shape(loc.members)
        if shape is None:
            continue
        out[r['id']] = (loc, shape, UVR.union_size(loc.members))
    return out


def census(root: Path, rows, reasons=DEFAULT_REASONS, shared_dir='include/shared', proposals=None):
    named = UVR.NamedTypes(root)
    located = locate(root, rows, named)
    by_id = {r['id']: r for r in rows}
    shared = []                                   # (name, file, status, shape, size)
    for uid, (loc, shape, size) in located.items():
        r = by_id[uid]
        if loc.typedef and r['file'].startswith(shared_dir.rstrip('/') + '/'):
            shared.append((r['owner'], r['file'], r['status'] + (f" ({r['hold_reason']})" if r.get('hold_reason') else ''),
                           shape, size))
    families = collections.defaultdict(list)
    unlocated = []
    for r in rows:
        if r['status'] == 'retired' or r.get('hold_reason') not in reasons:
            continue
        got = located.get(r['id'])
        if got is None:
            unlocated.append(r['id'])
            continue
        families[(got[1], got[2])].append(r)
    table = []
    for (shape, size), copies in families.items():
        names = collections.Counter()
        for r in copies:
            for m in r['members']:
                names[m['name']] += 1
        cover = [s for s in shared if s[4] == size and covers(s[3], shape)]
        files = sorted({r['file'] for r in copies})
        prop = (proposals or {}).get(shape_text(shape), {})
        table.append(dict(
            shape=shape_text(shape), size=size, copies=len(copies), files=len(files),
            example_files=' '.join(files[:4]),
            member_names=' '.join(f'{n}:{c}' for n, c in names.most_common(8)),
            shared_type=' '.join(s[0] for s in cover), shared_header=' '.join(s[1] for s in cover),
            shared_status=' / '.join(s[2] for s in cover),
            proposed_name=prop.get('name', ''), proposed_home=prop.get('home', ''),
            views=prop.get('views', ''), evidence_needed=prop.get('evidence', ''),
            ids=' '.join(r['id'] for r in copies)))
    table.sort(key=lambda t: (-t['copies'], t['shape']))
    return table, unlocated


COLUMNS = ('shape', 'size', 'copies', 'files', 'example_files', 'member_names', 'shared_type', 'shared_header',
           'shared_status', 'proposed_name', 'proposed_home', 'views', 'evidence_needed', 'ids')


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--root', type=Path, default=HERE.parents[1])
    ap.add_argument('--hold-reason', nargs='*', default=list(DEFAULT_REASONS))
    ap.add_argument('--shared-dir', default='include/shared')
    ap.add_argument('--proposals', type=Path)
    ap.add_argument('--out', type=Path, required=True)
    args = ap.parse_args(argv)
    root = args.root.resolve()
    rows = [json.loads(l) for l in (root / 'ledger/unions.jsonl').read_text().splitlines() if l.strip()]
    proposals = {}
    if args.proposals and args.proposals.is_file():
        with args.proposals.open(newline='') as fh:
            for p in csv.DictReader(fh, delimiter='\t'):
                proposals[p['shape']] = p
    table, unlocated = census(root, rows, tuple(args.hold_reason), args.shared_dir, proposals)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    with args.out.open('w', newline='') as fh:
        w = csv.DictWriter(fh, COLUMNS, delimiter='\t', lineterminator='\n')
        w.writeheader()
        w.writerows(table)
    total = sum(t['copies'] for t in table)
    print(f'{len(table)} shapes over {total} rows; {sum(1 for t in table if t["shared_type"])} shapes '
          f'({sum(t["copies"] for t in table if t["shared_type"])} rows) have a shared type; '
          f'{len(unlocated)} selected rows not laid out')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
