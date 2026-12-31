#!/usr/bin/env python3
"""The switch tables of our own sources, as the registered compiler writes them.

Every source with a switch is compiled to assembly with the compiler and flags of its rows
(config/link_graph).  Each table gives one line: the routine, the number of the table in it, its
length, and for each word how many instructions of the routine stand before the target.  So nobody has
to guess from the disc where a table ends: tu_lib.fits() compares the words on the disc with this.

usage: switch_tables.py --out FILE [--root ROOT] [--workers 3]
FILE is JSON lines: id (row), source, func (func_<ADDRESS>), table, targets.  A source whose compiler ends
with a code or writes nothing is named on stderr and makes the exit status 1.  Two more counts: routines
with a table that no row lists (without_row), and routines that one row lists under several addresses
(several_addresses; the first is taken, and it names the same routine).
"""
import argparse
import json
import os
import re
import subprocess
import sys
import tempfile
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
LABEL = re.compile(r'(\$L\d+):')


def parse(text):
    """{routine: [[instructions before each target], ...]} of one assembly text, tables in their order."""
    tables, places, order = [], {}, {}
    routine, count, table = None, 0, None
    in_text = True
    for line in text.splitlines():
        s = line.split('#', 1)[0].strip()
        if not s:
            continue
        m = LABEL.match(s)
        if m:
            if in_text:
                places[m[1]] = (routine, count)
                table = None
            else:
                table = []
                tables.append(table)
            continue
        if s.startswith('.ent'):
            routine, count = s.split()[1], 0
        elif s.startswith('.end'):
            routine = None
        elif s in ('.text', '.rdata', '.data', '.sdata') or s.startswith('.section'):
            in_text, table = s == '.text', None
        elif not in_text:
            word = re.match(r'\.word\s+(\$L\d+)$', s)
            if word and table is not None:
                table.append(word[1])
            else:
                table = None
        elif not s.startswith('.') and not s.endswith(':'):
            count += 1
    for t in tables:
        if not t:
            continue
        at = [places.get(x) for x in t]
        owners = {p[0] if p else None for p in at}
        if len(owners) != 1 or None in owners:
            raise ValueError('a table points into no routine or into two')
        order.setdefault(owners.pop(), []).append([p[1] for p in at])
    return order


def names(root):
    """C name -> the func_<ADDRESS> names it stands for."""
    out = defaultdict(set)
    for line in (Path(root) / 'config/names.tsv').read_text().split('\n'):
        c = line.split('\t')
        if len(c) > 2 and c[1].startswith('func_'):
            out[c[2]].add(c[1])
    return out


def recipes(root):
    """source -> {(compiler, flags)} and source -> rows, from the build's own lists."""
    sys.path.insert(0, str(Path(root) / 'tools'))
    from common import parse_cfg
    rows = {}
    for line in open(Path(root) / 'ledger/rows.jsonl'):
        r = json.loads(line)
        rows[r['id']] = r
    how, who = defaultdict(set), defaultdict(list)
    for line in open(Path(root) / 'ledger/layout.jsonl'):
        r = json.loads(line)
        row = rows.get(r['id'])
        if row and row.get('row_kind') != 'data' and row.get('cfg'):
            cell, flags = parse_cfg(row['cfg'])
            how[r['path']].add((cell, tuple(flags)))
            who[r['path']].append(row)
    return how, who


def listing(root, source, cell, flags):
    cc = Path(root) / 'toolchain/compilers' / ('gcc-' + cell)
    with tempfile.TemporaryDirectory() as t:
        out = Path(t) / 'a.s'
        r = subprocess.run([str(cc / 'gcc'), '-B%s/' % cc, '-S', '-O2', *flags, '-Iinclude', '-w', source,
                            '-o', str(out)], cwd=root, env=dict(os.environ, TMPDIR=t), capture_output=True, text=True)
        if r.returncode:
            raise ValueError('status %d %s' % (r.returncode, (r.stderr or r.stdout).strip()[-200:]))
        text = out.read_text() if out.exists() else ''
        if not text.strip():
            raise ValueError('the compiler wrote nothing')
        return text


def match(source, tables, rows, known):
    """Table records of one source and the two counts.

    A row holds the routine if one of its addresses has the routine's name."""
    out, count = [], dict(without_row=0, several_addresses=0)
    for name, ts in tables.items():
        held = False
        addresses = known.get(name, set()) | {name}
        for r in rows:
            funcs = set(r.get('defs') or []) | {r.get('func'), r.get('true_name')}
            hit = sorted(funcs & addresses)
            count['several_addresses'] += len(hit) > 1
            held |= bool(hit)
            for f in hit[:1]:
                out += [dict(id=r['id'], source=source, func=f, table=k, targets=t) for k, t in enumerate(ts)]
        count['without_row'] += not held
    return out, count


def _one(job):
    root, source, recipe, rows, known = job
    try:
        out, count = [], Counter()
        for cell, flags in recipe:
            mine = [r for r in rows if r['_recipe'] == (cell, flags)]
            records, more = match(source, parse(listing(root, source, cell, flags)), mine, known)
            out += records
            count.update(more)
        return source, out, count, None
    except (OSError, ValueError) as e:
        return source, [], {}, str(e)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--root', type=Path, default=HERE.parents[1])
    ap.add_argument('--out', type=Path, required=True)
    ap.add_argument('--workers', type=int, default=3)
    args = ap.parse_args(argv)
    root = args.root.resolve()
    how, who = recipes(root)
    from common import parse_cfg
    known, jobs = names(root), []
    for source in sorted(how):
        text = (root / source).read_text(errors='replace')
        if not re.search(r'\bswitch\b', text):
            continue
        rows = []
        for r in who[source]:
            cell, flags = parse_cfg(r['cfg'])
            rows.append({k: r.get(k) for k in ('id', 'defs', 'func', 'true_name')} | {'_recipe': (cell, tuple(flags))})
        words = set(re.findall(r'\w+', text))
        jobs.append((str(root), source, sorted(how[source]), rows, {w: known[w] for w in words if w in known}))
    records, bad, count = [], [], Counter()
    with ProcessPoolExecutor(max_workers=max(1, args.workers)) as ex:
        for source, rs, more, why in ex.map(_one, jobs, chunksize=4):
            records += rs
            count.update(more)
            if why is not None:
                bad.append(source)
                print('not compiled: %s: %s' % (source, why), file=sys.stderr)
    records.sort(key=lambda r: (r['id'], r['func'], r['table']))
    args.out.write_text(''.join(json.dumps(r) + '\n' for r in records))
    print(json.dumps(dict(sources=len(jobs), not_compiled=len(bad), tables=len(records),
                          routines=len({(r['id'], r['func']) for r in records}), **count)))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
