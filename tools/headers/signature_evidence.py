#!/usr/bin/env python3
"""Evidence for settling one routine's signature: its definitions, every distinct declaration spelling with
its sites, and every call site with argument count, argument types and how the return value is used.

    signature_evidence.py NAME [NAME ...] [--codemap build/codemap.db] [--json OUT]

Reads only the code map (refresh it first: tools/codemap/codemap.py refresh).  Declarations are grouped by the
code map's canon_norm (the census spelling key); local (block-scope) and file-scope sites are both listed.
"""
from __future__ import annotations

import argparse
import collections
import json
import sqlite3
import sys


def evidence(db, name):
    c = db.cursor()
    defs = [dict(file=f, line=l, signature=s, canon=cn) for f, l, s, cn in c.execute(
        'select distinct file, line, signature, canon_norm from defn where name=? order by file', (name,))]
    spell = collections.defaultdict(set)
    sig = {}
    for f, l, s, cn, kind, local, proto in c.execute(
            'select file, line, signature, canon_norm, kind, local, has_proto from decl where name=?', (name,)):
        spell[cn].add((f, l, local, proto))
        sig.setdefault(cn, s)
    calls = collections.Counter()
    for f, l, n, at, pt, ru in c.execute(
            'select distinct file, line, nargs, arg_types, param_types, ret_use from call_site where callee=?', (name,)):
        calls[(n, at, pt, ru)] += 1
    return dict(
        name=name, definitions=defs,
        spellings=[dict(canon=cn, signature=sig[cn], sites=sorted('%s:%s%s%s' % (f, l, ' local' if lo else '',
                                                                                  '' if pr else ' no-proto')
                                                                   for f, l, lo, pr in v))
                   for cn, v in sorted(spell.items(), key=lambda kv: -len(kv[1]))],
        calls=[dict(nargs=n, arg_types=at, param_types=pt, ret_use=ru, count=k)
               for (n, at, pt, ru), k in calls.most_common()])


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('names', nargs='+')
    ap.add_argument('--codemap', default='build/codemap.db')
    ap.add_argument('--json')
    a = ap.parse_args(argv)
    db = sqlite3.connect('file:%s?mode=ro' % a.codemap, uri=True)
    out = [evidence(db, n) for n in a.names]
    if a.json:
        with open(a.json, 'w') as fh:
            json.dump(out, fh, indent=1)
    for e in out:
        print('==', e['name'])
        for d in e['definitions']:
            print('  def  %s:%s  %s' % (d['file'], d['line'], d['signature']))
        for s in e['spellings']:
            print('  decl %-70s %d site(s): %s' % (s['signature'], len(s['sites']), ', '.join(s['sites'][:6])
                                                   + (' ...' if len(s['sites']) > 6 else '')))
        for k in e['calls']:
            print('  call x%d nargs=%s args=%s params=%s ret=%s' % (k['count'], k['nargs'], k['arg_types'],
                                                                   k['param_types'], k['ret_use']))
    return 0


if __name__ == '__main__':
    sys.exit(main())
