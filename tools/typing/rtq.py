#!/usr/bin/env python3
"""rtq: look up recorded runtime evidence (port rtti campaigns) for one function, line, slot or record kind.

    rtq.py ran FUNC                 did the port enter FUNC (entries per campaign, never-entered is said plainly)
    rtq.py callers FUNC             observed call edges into FUNC (caller, call line, calls; static=no means the
                                    tree has no direct call there: an indirect call through a pointer)
    rtq.py callees FUNC             observed call edges out of FUNC
    rtq.py slot FUNC                who stored FUNC as a code pointer (installer, object kind or global, offset)
                                    and who loaded it back (slot readers / dispatchers)
    rtq.py args FUNC                what each parameter held on entry (record kind + offset, globals, values)
    rtq.py kind src/f.c:LINE        what the accesses on that line touched (kind, offset, width) and what pointers
                                    were loaded or stored there (the record kind at the pointer)
    rtq.py kind rkN                 one recorded kind: creator, size, allocations, body receivers
    rtq.py kind HOLDER.MEMBER       global HOLDER: the kinds stored in / loaded from that member (direct);
                                    record type HOLDER: derived through the kinds HOLDER * parameters carried
    rtq.py NAME | 0xADDR | src/f.c:LINE     summary (ran + args + callers + slots)

Options: --campaign historical|fresh|both (default both), --file F (name defined in several files), --limit N,
--json, --db (default $RTQ_DB, else ROOT/work/runtime/rt274.sqlite: the table is built by tools/typing/rt_build.py
and never committed), --root/--codemap (static call sites and record layouts; default ROOT/build/codemap.db).

Names, files and lines are those of the tree the table was keyed to (rtq.py info prints it).  Cells read
`rk23+0x20=570`: record kind rk23 at byte offset 0x20 (object nodes carry a 0x20-byte header, so +0x20 is the
body), seen 570 times.  `ram:NAME+off` / `overlay:NAME+off` / `global:NAME+off` are static objects.  Kind ids are
per campaign (historical rk23 is not fresh rk23).  "Never entered" is not evidence against anything: coverage was
about 80% of reachable functions.
"""
from __future__ import annotations

import argparse
import collections
import json
import os
import re
import sqlite3
import sys
from pathlib import Path

CAMPAIGNS = ('historical', 'fresh')
COMMANDS = ('ran', 'callers', 'callees', 'slot', 'args', 'kind', 'info', 'summary')
LINE_FORM = re.compile(r'(.+\.[ch]):(\d+)')
KIND_FORMS = 'src/f.c:LINE, rkN or HOLDER.MEMBER'


def db_candidates(path, root='.'):
    """Where the runtime table is looked for, in order: --db, $RTQ_DB, ROOT/work/runtime/rt274.sqlite."""
    return (([Path(path)] if path else []) + ([Path(os.environ['RTQ_DB'])] if os.environ.get('RTQ_DB') else [])
            + [Path(root) / 'work' / 'runtime' / 'rt274.sqlite'])


def kind_form(target):
    """('line', file, line) | ('kind', rkN) | ('member', holder, member) | None for an unsupported form."""
    m = LINE_FORM.fullmatch(target)
    if m:
        return 'line', m.group(1), int(m.group(2))
    if re.fullmatch(r'rk\d+', target):
        return 'kind', target
    if '.' in target or '->' in target:
        h, mem = re.split(r'\.|->', target, 1)
        if h and mem:
            return 'member', h, mem
    return None


def split_command(words):
    """(command, arguments): a first word that is no command is a summary target."""
    if words[0] in COMMANDS:
        return words[0], words[1:]
    return 'summary', list(words)


def open_db(path, root='.'):
    for p in db_candidates(path, root):
        if p.is_file():
            return sqlite3.connect('file:%s?mode=ro' % p, uri=True), p
    sys.exit('rtq: no runtime table found (pass --db or set RTQ_DB)')


def open_codemap(args):
    cands = [args.codemap] if args.codemap else []
    cands += [Path(args.root) / 'build' / 'codemap.db']
    for p in cands:
        if p and Path(p).is_file():
            return sqlite3.connect('file:%s?mode=ro' % p, uri=True)
    return None


class Q:
    def __init__(self, args):
        self.a = args
        self.db, self.path = open_db(args.db, args.root)
        self.cm = open_codemap(args)
        self.camps = CAMPAIGNS if args.campaign == 'both' else (args.campaign,)
        self.cw = ' AND campaign IN (%s)' % ','.join('?' * len(self.camps))
        self.runs = {c: v for c, v in self.db.execute("SELECT campaign, value FROM meta WHERE key='runs'")}

    def q(self, sql, params=()):
        return self.db.execute(sql, tuple(params)).fetchall()

    def fw(self, col='file'):
        return (' AND %s = ?' % col, [self.a.file]) if self.a.file else ('', [])

    # ---------------------------------------------------------------- resolution
    def resolve(self, token):
        """0xADDR -> function name(s) via codemap/names; otherwise the token."""
        m = re.fullmatch(r'(?:0x)?([0-9A-Fa-f]{8})', token)
        if not m or not token.lower().startswith('0x'):
            return [token]
        addr = '0x' + m.group(1).upper()
        names = set()
        if self.cm:
            names |= {n for (n,) in self.cm.execute('SELECT name FROM name WHERE upper(address)=?', (addr,))
                      if n}
            names |= {n for (n,) in self.cm.execute('SELECT name FROM retail_fn WHERE symbol IN (?,?)',
                                                     ('func_' + addr[2:], 'w_' + addr[2:]))}
        names |= {f for (f,) in self.q('SELECT DISTINCT function FROM identity WHERE lower(address) LIKE ?',
                                       ('%' + addr.lower() + '%',))}
        names.discard(None)
        return sorted(names) or [token]

    # ---------------------------------------------------------------- ran
    def ran(self, fn):
        w, p = self.fw()
        out = []
        for c in self.camps:
            rows = self.q('SELECT file, SUM(entries) FROM fn WHERE campaign=? AND function=?' + w +
                          ' GROUP BY file', [c, fn] + p)
            olds = self.q('SELECT old_file, old_function, how FROM identity WHERE campaign=? AND function=?' + w,
                          [c, fn] + p)
            amb = self.q("SELECT old_file, old_function, note FROM identity WHERE campaign=? AND how='ambiguous' "
                         "AND ('|' || note || '|') LIKE ?", [c, '%|' + fn + '|%'])
            body = self.q('SELECT p.path, SUM(x.count) FROM site_c x JOIN func f ON f.id = x.fnid JOIN path p ON '
                          'p.id = x.fid JOIN campaign_id k ON k.id = x.cid WHERE f.name=? AND k.name=?' +
                          (' AND p.path=?' if self.a.file else '') + ' GROUP BY p.path', [fn, c] + p)
            out.append(dict(campaign=c, runs=self.runs.get(c), entered=[dict(file=f, entries=n) for f, n in rows],
                            body_accesses=[dict(file=f, accesses=n) for f, n in body],
                            recorded_as=[dict(old_file=a, old_function=b, how=h) for a, b, h in olds
                                         if (a, b) != (None, None)],
                            ambiguous_old_rows=[dict(old_file=a, old_function=b, candidates=n) for a, b, n in amb]))
        return out

    # ---------------------------------------------------------------- callers / callees
    def static_calls(self):
        if not hasattr(self, '_static'):
            self._static = set()
            if self.cm:
                self._static = set(self.cm.execute('SELECT caller, callee FROM call_site'))
        return self._static

    def edges(self, fn, into=True):
        w, p = self.fw('callee_file' if into else 'caller_file')
        col = 'callee' if into else 'caller'
        rows = self.q('SELECT campaign, caller_file, caller, line, line_exact, callee_file, callee, SUM(calls) '
                      'FROM edge WHERE %s=?' % col + w + self.cw +
                      ' GROUP BY campaign, caller_file, caller, line, callee_file, callee ORDER BY SUM(calls) DESC',
                      [fn] + p + list(self.camps))
        st = self.static_calls()
        return [dict(campaign=c, caller=cr, caller_file=cf, line=ln, line_exact=bool(ex), callee=ce,
                     callee_file=ef, calls=n, static=('yes' if (cr, ce) in st else 'no') if st else '?')
                for c, cf, cr, ln, ex, ef, ce, n in rows]

    # ---------------------------------------------------------------- slot
    def slot(self, fn):
        w, p = ('', [])
        like = ('%s:%s' % (self.a.file, fn)) if self.a.file else '%:' + fn
        rows = self.q('SELECT campaign, access, function, file, line, line_exact, class, target, offset, SUM(count) '
                      "FROM pointee WHERE value_class='func' AND value_target LIKE ?" + self.cw +
                      ' GROUP BY campaign, access, function, file, line, class, target, offset '
                      'ORDER BY access DESC, SUM(count) DESC', [like] + list(self.camps))
        out = []
        for c, acc, f, file, ln, ex, cls, tgt, off, n in rows:
            out.append(dict(campaign=c, role='installer' if acc == 'store' else 'reader', function=f, file=file,
                            line=ln, line_exact=bool(ex), object='%s:%s' % (cls, tgt), offset=off, count=n,
                            kind=self.kind_brief(c, tgt) if cls == 'heap' else ''))
        return out

    # ---------------------------------------------------------------- args
    def args(self, fn):
        w, p = self.fw()
        rows = self.q('SELECT campaign, file, arg, calls, nparams, param_type, observations, heap_kinds, cells '
                      'FROM arg WHERE function=?' + w + self.cw + ' ORDER BY campaign, file, arg',
                      [fn] + p + list(self.camps))
        out = []
        for c, f, i, calls, npar, pt, obs, hk, cells in rows:
            out.append(dict(campaign=c, file=f, arg=i, calls=calls, nparams=npar, observations=obs,
                            heap_kinds=hk, cells=cells, kinds=self.cells_kinds(c, cells)))
        return out

    def cells_kinds(self, c, cells):
        ks = []
        for cell in [x.strip() for x in (cells or '').split(',')][:6]:
            m = re.match(r'(rk\d+)\+', cell)
            if m:
                ks.append('%s=%s' % (m.group(1), self.kind_brief(c, m.group(1))))
        return ks

    # ---------------------------------------------------------------- kind
    def kind_brief(self, c, rk):
        r = self.q('SELECT role, size, creator_function, allocs FROM kind WHERE campaign=? AND id=?', (c, rk))
        if not r:
            return ''
        role, size, cfn, allocs = r[0]
        return '%s %sB by %s' % (role, size, cfn)

    def kind_detail(self, rk):
        out = []
        for c in self.camps:
            for r in self.q('SELECT id, role, allocator, flags, size, allocs, frees, creator_file, creator_function, '
                            'creator_line, body_receivers, contexts, generations, top_generations FROM kind '
                            'WHERE campaign=? AND id=?', (c, rk)):
                d = dict(zip(('id', 'role', 'allocator', 'flags', 'size', 'allocs', 'frees', 'creator_file',
                              'creator_function', 'creator_line', 'body_receivers', 'contexts', 'generations',
                              'top_generations'), r))
                for k in ('body_receivers', 'contexts', 'top_generations'):
                    d[k] = json.loads(d[k] or '[]')
                d['campaign'] = c
                out.append(d)
        return out

    def kind_line(self, file, line):
        sites = self.q('SELECT campaign, function, access, width, class, target, offset, SUM(count), MIN(line_exact), '
                       'GROUP_CONCAT(DISTINCT vals) FROM site WHERE file=? AND line=?' + self.cw +
                       ' GROUP BY campaign, function, access, width, class, target, offset ORDER BY campaign, '
                       'SUM(count) DESC', [file, line] + list(self.camps))
        ptrs = self.q('SELECT campaign, function, access, class, target, offset, value_class, value_target, '
                      'value_offset, SUM(count), MIN(line_exact) FROM pointee WHERE file=? AND line=?' + self.cw +
                      ' GROUP BY campaign, function, access, class, target, offset, value_class, value_target, '
                      'value_offset ORDER BY campaign, SUM(count) DESC', [file, line] + list(self.camps))
        return dict(
            accesses=[dict(campaign=c, function=f, access=a, width=wd, object='%s:%s' % (cl, t), offset=o, count=n,
                           line_exact=bool(ex), values=(vals or '')[:80], kind=self.kind_brief(c, t) if cl == 'heap' else '')
                      for c, f, a, wd, cl, t, o, n, ex, vals in self.per_campaign(sites)],
            pointers=[dict(campaign=c, function=f, access=a, holder='%s:%s+%s' % (cl, t, o),
                           value='%s:%s+%s' % (vc, vt, vo), count=n, line_exact=bool(ex),
                           value_kind=self.kind_brief(c, vt) if vc == 'heap' else '')
                      for c, f, a, cl, t, o, vc, vt, vo, n, ex in self.per_campaign(ptrs)])

    def per_campaign(self, rows):
        seen = collections.Counter()
        out = []
        for r in rows:
            seen[r[0]] += 1
            if self.a.limit <= 0 or seen[r[0]] <= self.a.limit:
                out.append(r)
        return out

    def member_offset(self, record, member):
        if not self.cm:
            return None, None
        r = self.cm.execute('SELECT off, size, type FROM record_member WHERE record=? AND (name=? OR path=?) '
                            'ORDER BY depth LIMIT 1', (record, member, member)).fetchone()
        return (r[0], r[2]) if r else (None, None)

    def kind_member(self, holder, member):
        res = dict(holder=holder, member=member)
        # global holder: its declared type gives the member offset; runtime rows name the global directly
        dtype = None
        if self.cm:
            r = self.cm.execute("SELECT signature FROM decl WHERE kind='data' AND name=? LIMIT 1", (holder,)).fetchone()
            dtype = r[0] if r else None
        if dtype is not None or self.q("SELECT 1 FROM site WHERE target=? LIMIT 1", (holder,)):
            rec = re.sub(r'^(?:const\s+)?(?:struct|union)\s+', '', (dtype or '')).rstrip(' *[]0123456789')
            off, mtype = self.member_offset(rec, member) if rec else (None, None)
            if off is None and (dtype or '').rstrip().endswith('*'):
                res['note'] = ('%s is a pointer (%s): its member lives in the pointee; showing the kinds the '
                               'global held, then their member offset' % (holder, dtype))
                held = self.q("SELECT campaign, value_class, value_target, value_offset, SUM(count) FROM pointee "
                              "WHERE target=? AND offset='0x0' AND access IN ('load','store')" + self.cw +
                              ' GROUP BY 1,2,3,4 ORDER BY 5 DESC', [holder] + list(self.camps))
                res['held'] = [dict(campaign=c, value='%s:%s+%s' % (vc, vt, vo), count=n) for c, vc, vt, vo, n in held]
                off2, mtype = self.member_offset(rec, member)
                res['member_offset'] = off2
                res['via_kinds'] = self._member_of_kinds([(c, vt, vo) for c, vc, vt, vo, n in held if vc == 'heap'],
                                                         off2)
                res['derived'] = True
                return res
            res.update(declared_type=dtype, member_offset=off, member_type=mtype, derived=False)
            if off is not None:
                res['values'] = self._member_rows([(None, holder, 0)], off, cls_filter=('global', 'overlay', 'ram'))
            else:
                res['note'] = ('unsupported: no member offset for %s in %s (array or non-record global); use '
                               '`rtq kind FILE:LINE` on an access line, or `rtq slot FUNCTION` for handler tables'
                               % (member, dtype))
            return res
        # record type holder: derive kinds from parameters declared HOLDER *
        off, mtype = self.member_offset(holder, member)
        res.update(member_offset=off, member_type=mtype, derived=True)
        votes = collections.Counter()
        if self.cm:
            fns = [(n, f, json.loads(p or '[]')) for n, f, p in self.cm.execute(
                "SELECT name, file, params FROM decl WHERE kind='def' AND params LIKE ?", ('%' + holder + ' *%',))]
            for n, f, params in fns:
                for i, t in enumerate(params):
                    if re.fullmatch(r'(?:const\s+)?(?:struct\s+)?%s\s*\*' % re.escape(holder), t.strip()):
                        for c, cells in self.q('SELECT campaign, cells FROM arg WHERE function=? AND file=? AND arg=?'
                                               + self.cw, [n, f, i] + list(self.camps)):
                            for cell in [x.strip() for x in (cells or '').split(',')]:
                                m = re.match(r'(rk\d+)\+(0x[0-9A-Fa-f]+)=(\d+)', cell)
                                if m:
                                    votes[(c, m.group(1), m.group(2))] += int(m.group(3))
        res['kinds_carrying_type'] = [dict(campaign=c, kind=k, base=b, votes=v, brief=self.kind_brief(c, k))
                                      for (c, k, b), v in votes.most_common(self.a.limit)]
        if off is not None:
            res['via_kinds'] = self._member_of_kinds([(c, k, b) for (c, k, b), v in votes.most_common(6)], off)
        return res

    def _member_of_kinds(self, kinds, off):
        if off is None:
            return []
        out = []
        for c, k, base in kinds:
            b = int(base, 16) if isinstance(base, str) else (base or 0)
            out += self._member_rows([(c, k, b)], off)
        return out

    def _member_rows(self, holders, off, cls_filter=None):
        out = []
        for c, tgt, base in holders:
            o = hex(base + off)
            cw = (' AND campaign=?', [c]) if c else (self.cw, list(self.camps))
            for cc, acc, vc, vt, vo, n, sites in self.q(
                    'SELECT campaign, access, value_class, value_target, value_offset, SUM(count), COUNT(DISTINCT file '
                    "|| ':' || line) FROM pointee WHERE target=? AND lower(offset)=?" + cw[0] +
                    ' GROUP BY 1,2,3,4,5 ORDER BY 6 DESC LIMIT ?', [tgt, o] + cw[1] + [self.a.limit]):
                out.append(dict(campaign=cc, holder='%s+%s' % (tgt, o), access=acc, value='%s:%s+%s' % (vc, vt, vo),
                                count=n, sites=sites, value_kind=self.kind_brief(cc, vt) if vc == 'heap' else ''))
            for cc, acc, wd, n, vals in self.q(
                    'SELECT campaign, access, width, SUM(count), GROUP_CONCAT(DISTINCT vals) FROM site WHERE target=? '
                    'AND lower(offset)=?' + cw[0] + ' GROUP BY 1,2,3 ORDER BY 4 DESC LIMIT ?',
                    [tgt, o] + cw[1] + [self.a.limit]):
                out.append(dict(campaign=cc, holder='%s+%s' % (tgt, o), access=acc, width=wd, count=n,
                                values=(vals or '')[:160]))
        return out


def fmt_rows(rows, cols):
    if not rows:
        return '  (none)'
    return '\n'.join('  ' + '  '.join(str(r.get(c, '')) for c in cols) for r in rows)


def print_ran(res, fn):
    for r in res:
        if r['entered']:
            for e in r['entered']:
                print('  %s: entered %d times  (%s)' % (r['campaign'], e['entries'], e['file']))
        elif r.get('body_accesses'):
            for e in r['body_accesses']:
                print('  %s: body executed (%d recorded accesses, no entry count)  (%s)' % (
                    r['campaign'], e['accesses'], e['file']))
        else:
            print('  %s: never entered in %s runs' % (r['campaign'], r['runs']))
        for o in r['recorded_as']:
            if o['old_function'] != fn or o['how'] not in ('address', 'name'):
                print('      recorded as %s in %s (%s)' % (o['old_function'], o['old_file'], o['how']))
        for o in r['ambiguous_old_rows']:
            print('      ! possibly recorded as %s in %s (address shared by: %s)' % (
                o['old_function'], o['old_file'], o['candidates']))


def parser():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('words', nargs='+')
    ap.add_argument('--campaign', choices=('historical', 'fresh', 'both'), default='both')
    ap.add_argument('--file')
    ap.add_argument('--limit', type=int, default=12)
    ap.add_argument('--json', action='store_true')
    ap.add_argument('--db')
    ap.add_argument('--root', default='.')
    ap.add_argument('--codemap', type=Path)
    return ap


def main(argv=None):
    a = parser().parse_args(argv)
    cmd, rest = split_command(a.words)
    if cmd not in ('info',) and not rest:
        sys.exit('rtq: %s needs an argument' % cmd)
    if cmd == 'kind' and kind_form(rest[0]) is None:      # refused before any table is opened
        sys.exit('rtq: kind takes ' + KIND_FORMS)
    q = Q(a)
    if cmd == 'info':
        meta = collections.defaultdict(dict)
        for c, k, v in q.q('SELECT campaign, key, value FROM meta'):
            meta[c][k] = v
        print(json.dumps(dict(db=str(q.path), campaigns=meta), indent=1))
        return
    target = rest[0]
    out = {}
    if cmd == 'kind':
        form = kind_form(target)
        m = LINE_FORM.fullmatch(target)
        if form[0] == 'line':
            out = q.kind_line(form[1], form[2])
        elif form[0] == 'kind':
            out = q.kind_detail(form[1])
        else:
            out = q.kind_member(form[1], form[2])
        if a.json or not m:
            print(json.dumps(out, indent=1))
        else:
            print('accesses on %s:%s' % (m.group(1), m.group(2)))
            print(fmt_rows(out['accesses'], ('campaign', 'function', 'access', 'width', 'object', 'offset', 'count',
                                             'kind')))
            print('pointers loaded/stored on that line (holder -> value)')
            print(fmt_rows(out['pointers'], ('campaign', 'access', 'holder', 'value', 'count', 'value_kind')))
            if any(not x['line_exact'] for x in out['accesses'] + out['pointers']):
                print('  note: some rows were re-keyed onto this line approximately (edited lines)')
        return
    m = re.fullmatch(r'(.+\.[ch]):(\d+)', target)
    if cmd == 'summary' and m:
        out = q.kind_line(m.group(1), int(m.group(2)))
        print(json.dumps(out, indent=1))
        return
    names = q.resolve(target)
    for fn in names:
        if len(names) > 1:
            print('== %s' % fn)
        if cmd == 'ran':
            res = q.ran(fn)
            print(json.dumps(res, indent=1)) if a.json else print_ran(res, fn)
        elif cmd in ('callers', 'callees'):
            res = q.edges(fn, cmd == 'callers')
            if a.json:
                print(json.dumps(res, indent=1))
            else:
                print(fmt_rows(res[:a.limit * 2], ('campaign', 'caller', 'caller_file', 'line', 'calls', 'callee',
                                                   'static')))
                if not res:
                    r = q.ran(fn)
                    print('  (%s)' % '; '.join('%s: %s' % (x['campaign'], 'entered but no recorded caller edge'
                                                           if x['entered'] or x['body_accesses'] else 'never entered') for x in r))
        elif cmd == 'slot':
            res = q.slot(fn)
            print(json.dumps(res, indent=1)) if a.json else print(fmt_rows(
                res[:a.limit * 2], ('campaign', 'role', 'function', 'file', 'line', 'object', 'offset', 'count',
                                    'kind')))
        elif cmd == 'args':
            res = q.args(fn)
            print(json.dumps(res, indent=1)) if a.json else print(fmt_rows(
                res, ('campaign', 'arg', 'calls', 'observations', 'cells', 'kinds')))
        else:   # summary
            res = dict(ran=q.ran(fn), args=q.args(fn), callers=q.edges(fn, True)[:a.limit], slots=q.slot(fn)[:a.limit])
            if a.json:
                print(json.dumps(res, indent=1))
                continue
            print('%s' % fn)
            print_ran(res['ran'], fn)
            print(' args:')
            print(fmt_rows(res['args'], ('campaign', 'arg', 'calls', 'observations', 'cells')))
            print(' callers:')
            print(fmt_rows(res['callers'], ('campaign', 'caller', 'caller_file', 'line', 'calls', 'static')))
            print(' slots (installers / readers):')
            print(fmt_rows(res['slots'], ('campaign', 'role', 'function', 'line', 'object', 'offset', 'count')))


if __name__ == '__main__':
    main()
