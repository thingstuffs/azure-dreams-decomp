#!/usr/bin/env python3
"""Re-key a stored runtime merge (rtti_merge output) onto a target tree and load it into one sqlite table set.

    rt_build.py --db OUT.sqlite --campaign historical --rt MERGE_DIR --rev SOURCE_REV \
        [--old-root FROZEN_TREE] --codemap CODEMAP.db --tree TARGET_TREE --git-dir REPO --to-rev TARGET_REV

Function identity follows the link address, never the spelling: a runtime (file, function) gets its address from
SOURCE_REV's config/names.tsv (func_<ADDR> rows) and binds to the retail function at that address in the target
codemap (tools/codemap/typing_query.map_runtime_identity).  Pairs with no address bind by name.
Lines are mapped by a difflib alignment of the old file (SOURCE_REV, or --old-root) against the file that now holds
the function; lines inside resized edits map proportionally and are flagged line_exact=0; lines in deleted text keep
no line (NULL).  Re-running a campaign replaces its rows.  Nothing outside --db is written.
"""
from __future__ import annotations

import argparse
import collections
import csv
import difflib
import gzip
import json
import os
import sqlite3
import subprocess
import sys
import time
from pathlib import Path

TOOLS = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(TOOLS / 'codemap'), str(TOOLS / 'headers'), str(TOOLS / 'typing')]
sys.dont_write_bytecode = True
import typing_query as tq  # noqa: E402  tools/codemap/typing_query.py
import cscan  # noqa: E402  tools/headers/cscan.py

csv.field_size_limit(1 << 30)

SCHEMA = '''
CREATE TABLE IF NOT EXISTS meta(campaign TEXT, key TEXT, value TEXT, PRIMARY KEY(campaign, key));
CREATE TABLE IF NOT EXISTS identity(campaign TEXT, old_file TEXT, old_function TEXT, address TEXT, note TEXT,
    file TEXT, function TEXT, how TEXT);
CREATE TABLE IF NOT EXISTS fn(campaign TEXT, file TEXT, function TEXT, entries INTEGER, port_entry TEXT);
CREATE TABLE IF NOT EXISTS edge(campaign TEXT, caller_file TEXT, caller TEXT, line INTEGER, line_exact INTEGER,
    callee_file TEXT, callee TEXT, calls INTEGER);
CREATE TABLE IF NOT EXISTS arg(campaign TEXT, file TEXT, function TEXT, arg INTEGER, calls INTEGER, nparams INTEGER,
    param_type TEXT, observations INTEGER, heap_kinds INTEGER, cells TEXT);
CREATE TABLE IF NOT EXISTS callsite(campaign TEXT, callee_file TEXT, callee TEXT, arg INTEGER, caller_file TEXT,
    caller TEXT, line INTEGER, line_exact INTEGER, cells TEXT, calls INTEGER);
CREATE TABLE IF NOT EXISTS campaign_id(id INTEGER PRIMARY KEY, name TEXT UNIQUE);
CREATE TABLE IF NOT EXISTS path(id INTEGER PRIMARY KEY, path TEXT UNIQUE);
CREATE TABLE IF NOT EXISTS func(id INTEGER PRIMARY KEY, name TEXT UNIQUE);
CREATE TABLE IF NOT EXISTS pointee_c(cid INTEGER, fid INTEGER, line INTEGER, line_exact INTEGER, fnid INTEGER,
    access TEXT, class TEXT, target TEXT, offset TEXT, value_class TEXT, value_target TEXT, value_offset TEXT,
    count INTEGER);
CREATE TABLE IF NOT EXISTS site_c(cid INTEGER, fid INTEGER, line INTEGER, line_exact INTEGER, fnid INTEGER,
    access TEXT, width INTEGER, class TEXT, target TEXT, offset TEXT, offset_range TEXT, count INTEGER, vals TEXT);
CREATE VIEW IF NOT EXISTS pointee AS SELECT c.name AS campaign, p.path AS file, x.line, x.line_exact, f.name AS function,
    x.access, x.class, x.target, x.offset, x.value_class, x.value_target, x.value_offset, x.count
    FROM pointee_c x JOIN campaign_id c ON c.id = x.cid JOIN path p ON p.id = x.fid JOIN func f ON f.id = x.fnid;
CREATE VIEW IF NOT EXISTS site AS SELECT c.name AS campaign, p.path AS file, x.line, x.line_exact, f.name AS function,
    x.access, x.width, x.class, x.target, x.offset, x.offset_range, x.count, x.vals
    FROM site_c x JOIN campaign_id c ON c.id = x.cid JOIN path p ON p.id = x.fid JOIN func f ON f.id = x.fnid;
CREATE TABLE IF NOT EXISTS dataname(campaign TEXT, old TEXT, new TEXT, address TEXT, how TEXT);
CREATE TABLE IF NOT EXISTS kind(campaign TEXT, id TEXT, role TEXT, allocator TEXT, flags TEXT, size INTEGER,
    allocs INTEGER, frees INTEGER, creator_file TEXT, creator_function TEXT, creator_line INTEGER,
    body_receivers TEXT, contexts TEXT, generations INTEGER, top_generations TEXT);
'''
INDEXES = '''
CREATE INDEX IF NOT EXISTS i_identity ON identity(campaign, old_file, old_function);
CREATE INDEX IF NOT EXISTS i_identity_new ON identity(function, file);
CREATE INDEX IF NOT EXISTS i_fn ON fn(function, file);
CREATE INDEX IF NOT EXISTS i_edge_callee ON edge(callee, callee_file);
CREATE INDEX IF NOT EXISTS i_edge_caller ON edge(caller, caller_file);
CREATE INDEX IF NOT EXISTS i_arg ON arg(function, file);
CREATE INDEX IF NOT EXISTS i_callsite ON callsite(callee, callee_file);
CREATE INDEX IF NOT EXISTS i_pointee_line ON pointee_c(fid, line);
CREATE INDEX IF NOT EXISTS i_pointee_value ON pointee_c(value_class, value_target);
CREATE INDEX IF NOT EXISTS i_pointee_slot ON pointee_c(target, offset);
CREATE INDEX IF NOT EXISTS i_site_line ON site_c(fid, line);
CREATE INDEX IF NOT EXISTS i_site_fn ON site_c(fnid, fid);
CREATE INDEX IF NOT EXISTS i_pointee_fn ON pointee_c(fnid, fid);
CREATE INDEX IF NOT EXISTS i_site_target ON site_c(target, offset) WHERE class != 'overlay';
CREATE INDEX IF NOT EXISTS i_kind ON kind(campaign, id);
'''
TABLES = ('meta', 'dataname', 'identity', 'fn', 'edge', 'arg', 'callsite', 'kind')


def rows(path):
    op = gzip.open if path.suffix == '.gz' else open
    with op(path, 'rt', errors='replace') as stream:
        yield from csv.DictReader(stream, delimiter='\t')


class OldTree:
    """Old file text from a frozen checkout or `git cat-file --batch` at a revision (read only)."""

    def __init__(self, root, git_dir, rev):
        self.root, self.cache, self.proc = (Path(root) if root else None), {}, None
        if not self.root:
            self.proc = subprocess.Popen(['git', '--git-dir', str(git_dir), 'cat-file', '--batch'],
                                         stdin=subprocess.PIPE, stdout=subprocess.PIPE)
            self.rev = rev

    def text(self, path):
        if path in self.cache:
            return self.cache[path]
        data = None
        if self.root:
            p = self.root / path
            data = p.read_bytes() if p.is_file() else None
        else:
            self.proc.stdin.write(('%s:%s\n' % (self.rev, path)).encode())
            self.proc.stdin.flush()
            header = self.proc.stdout.readline().split()
            if len(header) == 3:
                data = self.proc.stdout.read(int(header[2]))
                self.proc.stdout.read(1)
        lines = data.decode('latin-1').splitlines() if data is not None else None
        self.cache[path] = lines
        return lines


class Lines:
    """(old_file, new_file, old_line) -> (new_line, exact) by difflib alignment, cached per file pair."""

    def __init__(self, old, new_root):
        self.old, self.new_root, self.maps, self.new_cache = old, Path(new_root), {}, {}
        self.stats = collections.Counter()

    def new_text(self, path):
        if path not in self.new_cache:
            p = self.new_root / path
            self.new_cache[path] = p.read_bytes().decode('latin-1').splitlines() if p.is_file() else None
        return self.new_cache[path]

    def mapping(self, old_file, new_file):
        key = (old_file, new_file)
        if key in self.maps:
            return self.maps[key]
        a, b = self.old.text(old_file), self.new_text(new_file)
        if a is None or b is None:
            self.maps[key] = None
            return None
        m = [None] * (len(a) + 2)
        if a == b:
            m = [(i, 1) for i in range(len(a) + 2)]
        else:
            sa, sb = [x.strip() for x in a], [x.strip() for x in b]
            sm = difflib.SequenceMatcher(None, sa, sb, autojunk=False)
            for tag, i1, i2, j1, j2 in sm.get_opcodes():
                if tag == 'equal':
                    for k in range(i2 - i1):
                        m[i1 + k + 1] = (j1 + k + 1, 1)
                elif tag == 'replace':
                    self.align_block(sa, sb, i1, i2, j1, j2, m)
                # 'delete': no line
        self.maps[key] = m
        return m

    @staticmethod
    def align_block(sa, sb, i1, i2, j1, j2, m):
        """Monotonic best-similarity alignment of an edited block: a line maps to the new line it most resembles
        (exact=1 when similarity >= 0.8, else 0 for >= 0.45); lines with no partner map to the nearest earlier
        aligned line of the block (exact=0)."""
        n, k = i2 - i1, j2 - j1
        if n * k > 160000:
            for x in range(n):
                m[i1 + x + 1] = (j1 + 1 + (x * k) // n, 0)
            return
        ratio = {}
        for x in range(n):
            sx = difflib.SequenceMatcher(None, sa[i1 + x], '', autojunk=False)
            for y in range(k):
                sx.set_seq2(sb[j1 + y])
                if sx.real_quick_ratio() >= 0.45 and sx.quick_ratio() >= 0.45:
                    r = sx.ratio()
                    if r >= 0.45:
                        ratio[(x, y)] = r
        # DP over (x, y): best total similarity of a monotonic matching
        score = [[0.0] * (k + 1) for _ in range(n + 1)]
        for x in range(n - 1, -1, -1):
            row, nxt = score[x], score[x + 1]
            for y in range(k - 1, -1, -1):
                best = max(nxt[y], row[y + 1])
                r = ratio.get((x, y))
                if r is not None and r + nxt[y + 1] > best:
                    best = r + nxt[y + 1]
                row[y] = best
        x = y = 0
        anchors = []
        while x < n:
            r = ratio.get((x, y)) if y < k else None
            if r is not None and abs(score[x][y] - (r + score[x + 1][y + 1])) < 1e-9:
                anchors.append((x, y, r))
                x, y = x + 1, y + 1
            elif y < k and score[x][y] == score[x][y + 1]:
                y += 1
            else:
                x += 1
        # aligned lines map to their partner; the rest interpolate between the neighbouring anchors (exact=0)
        bounds = [(-1, -1, None)] + anchors + [(n, k, None)]
        for (xa, ya, ra), (xb, yb, _) in zip(bounds, bounds[1:]):
            if ra is not None:
                m[i1 + xa + 1] = (j1 + ya + 1, 1 if ra >= 0.8 else 0)
            for xx in range(xa + 1, xb):
                yy = ya + ((xx - xa) * (yb - ya)) // (xb - xa)
                yy = min(max(yy, 0), k - 1) if k else 0
                m[i1 + xx + 1] = (j1 + yy + 1, 0)

    def line(self, old_file, new_file, line):
        if not line:
            return 0, 1
        if not (old_file or '').startswith(('src/', 'include/')):
            self.stats['line_nonsrc'] += 1
            return line, 1
        m = self.mapping(old_file, new_file or old_file)
        if m is None:
            self.stats['line_nofile'] += 1
            return None, 0
        got = m[line] if 0 < line < len(m) else None
        if got is None:
            self.stats['line_deleted'] += 1
            return None, 0
        self.stats['line_exact' if got[1] else 'line_approx'] += 1
        return got


class MemberShift:
    """Merged TUs: the port compiled some functions (and placed copies) from member files, so their recorded lines
    are member-relative and can fall outside the function's span in the TU at the source revision.  Per row: a line
    inside the span is kept; a line outside it is shifted by (span start - entry line) taken from an entry site that
    lies outside the span, when that lands inside the span; otherwise the row keeps no line (function-level
    evidence only)."""

    def __init__(self, old_text, sites, entries):
        self.old_text, self.spans, self.shift = old_text, {}, {}
        self.stats = collections.Counter()
        for addr, file, fn in entries:
            site = sites.get(addr)
            sp = self.span(file, fn)
            if not site or not sp or self.shift.get((file, fn)):
                continue
            if not sp[0] <= site[1] <= sp[1]:
                self.shift[(file, fn)] = sp[0] - site[1]
        self.stats['functions_with_member_entries'] = len(self.shift)

    def span(self, file, fn):
        if file not in self.spans:
            self.spans[file] = {}
            text = self.old_text(file) if (file or '').startswith(('src/', 'include/')) else None
            if text:
                for item in cscan.scan('\n'.join(text)).items:
                    if item.body:
                        for d in item.decls:
                            if d.is_function:
                                self.spans[file][d.name] = (item.line, item.end_line)
        return self.spans[file].get(fn)

    def __call__(self, file, fn, line):
        """(line at the source revision or None, shifted?)"""
        if not line:
            return line, False
        sp = self.span(file, fn)
        if not sp or sp[0] - 2 <= line <= sp[1]:
            return line, False
        d = self.shift.get((file, fn))
        if d and sp[0] <= line + d <= sp[1]:
            return line + d, True
        return None, False


class Identity:
    """Runtime (file, function) at the source revision -> (file, function) at the target tree, by link address.

    Address: source names.tsv (name -> func_ADDR rows) or a func_/w_ADDR spelling.  Candidates at the target: the
    names.tsv rows at that address, the func_/w_ADDR spelling itself, and codemap retail_fn names at that address,
    kept only when the name has a definition in the target codemap (defn).  Overlays reuse addresses, so several
    candidates are settled by (1) the definition file being the old file or its git rename, (2) the old spelling,
    (3) the longest shared directory prefix with the old file, else `ambiguous`.  No address: bind by name.
    """

    def __init__(self, db_ro, pairs, old_names, renames, new_names_text, old_text=None, tree=None):
        self.renames, self.old_text, self.tree = renames, old_text, Path(tree) if tree else None
        defs = collections.defaultdict(set)
        for name, file in db_ro.execute('SELECT name, file FROM defn'):
            defs[name].add(file)
        self.defs = defs
        at = collections.defaultdict(set)
        self.note_files = collections.defaultdict(set)   # (address, name) -> files named in the names.tsv note
        path = __import__('re').compile(r'src/[A-Za-z0-9_./-]+\.c')
        for line in new_names_text.splitlines():
            c = line.split('\t')
            if not line.startswith('#') and len(c) >= 3 and c[1].startswith(('func_', 'w_')):
                at[c[0].lower()].add(c[2])
                for x in path.findall(' '.join(c[3:])):
                    if x in defs.get(c[2], ()):
                        self.note_files[(c[0].lower(), c[2])].add(x)
                        break   # the first defining file the note names is the row's own
        self.retail_files = collections.defaultdict(set)   # (address, name) -> src file the retail unit compiles
        for sym, name, src in db_ro.execute('SELECT f.symbol, f.name, r.source FROM retail_fn f '
                                            'JOIN recipe r ON r.id = f.recipe'):
            m = tq.ADDR_NAME.match(sym or '')
            if m:
                at['0x' + m.group(1).lower()].add(name)
                if src in defs.get(name, ()):
                    self.retail_files[('0x' + m.group(1).lower(), name)].add(src)
        self.stats = collections.Counter()
        self.map = {}
        for f, fn in sorted(set(pairs)):
            self.map[(f, fn)] = self.bind(f, fn, old_names, at)
            self.stats[self.map[(f, fn)][2]] += 1

    def by_content(self, old_file, pairs):
        """Overlay copies at one address with different names: the candidate file whose text most resembles the
        old file (ratio >= 0.6 and 0.1 clear of the next), else None."""
        if not self.old_text or len(pairs) > 12:
            return None
        a = self.old_text(old_file)
        if not a:
            return None
        sa = '\n'.join(x.strip() for x in a)
        scored = []
        for c, x in pairs:
            p = self.tree / x
            if p.is_file():
                sb = '\n'.join(y.strip() for y in p.read_text(errors='replace').splitlines())
                scored.append((difflib.SequenceMatcher(None, sa, sb, autojunk=False).ratio(), c, x))
        scored.sort(reverse=True)
        if scored and scored[0][0] >= 0.6 and (len(scored) == 1 or scored[0][0] - scored[1][0] >= 0.1):
            return scored[0][1], scored[0][2], scored[0][0]
        return None

    def pick_file(self, name, old, now, addrs=()):
        files = self.defs.get(name, set())
        noted = set().union(*(self.note_files.get((a, name), set()) for a in addrs)) if addrs else set()
        retail = set().union(*(self.retail_files.get((a, name), set()) for a in addrs)) if addrs else set()
        if len(files) > 1 and now not in files and old not in files:
            if len(retail) == 1:
                return next(iter(retail)), '+retail_file'
            if noted:
                files = noted
        if now in files:
            return now, ''
        if old in files:
            return old, ''
        if len(files) == 1:
            return next(iter(files)), ''
        best = sorted(files, key=lambda x: (-len(os.path.commonpath([x, now or old or ''])) if (now or old) else 0, x))
        return best[0], '+file_by_dir'

    def bind(self, f, fn, old_names, at):
        if not f or not f.startswith(('src/', 'include/')):
            return (f, fn, 'nonsrc', '', '')
        now = self.renames.get(f, f)
        addrs = set(old_names.get(fn, ()))
        m = tq.ADDR_NAME.match(fn)
        if m:
            addrs.add('0x' + m.group(1).lower())
        addr = ','.join(sorted(addrs))
        if addrs:
            cands = set()
            for a in addrs:
                cands |= at.get(a, set())
                cands.add('func_' + a[2:].upper())
            cands = {c for c in cands if c in self.defs}
            if len(cands) == 1:
                name = next(iter(cands))
                file, extra = self.pick_file(name, f, now, addrs)
                return (file, name, ('address' if name == fn else 'address_renamed') + extra, addr, '')
            if cands:
                by_file = [c for c in cands if now in self.defs[c] or f in self.defs[c]]
                if len(by_file) == 1:
                    file, extra = self.pick_file(by_file[0], f, now, addrs)
                    return (file, by_file[0], 'address+file' + extra, addr, '')
                if fn in cands:
                    file, extra = self.pick_file(fn, f, now, addrs)
                    return (file, fn, 'address+name' + extra, addr, '')
                pairs = set()
                for c in cands:
                    noted = set().union(*(self.note_files.get((a, c), set()) for a in addrs))
                    retail = set().union(*(self.retail_files.get((a, c), set()) for a in addrs))
                    pairs |= {(c, x) for x in (retail or noted or self.defs[c])}
                scored = sorted(((len(os.path.commonpath([now, x])), c, x) for c, x in pairs), reverse=True)
                top = [x for x in scored if x[0] == scored[0][0]]
                if scored[0][0] > len('src/') and len({x[1] for x in top}) == 1:
                    if len(top) > 1:
                        return (sorted(x[2] for x in top)[0], top[0][1], 'address+dir+file_tie', addr, '')
                    return (scored[0][2], scored[0][1], 'address+dir', addr, '')
                best = self.by_content(f, pairs)
                if best:
                    return (best[1], best[0], 'address+content', addr, '%.2f' % best[2])
                return (None, None, 'ambiguous', addr, '|'.join(sorted(cands)))
        if fn in self.defs:
            file, extra = self.pick_file(fn, f, now)
            return (file, fn, ('name' if not addrs else 'name_after_address_miss') + extra, addr, '')
        return (None, None, 'unmapped', addr, '')

    def __call__(self, file, fn):
        got = self.map.get((file, fn))
        if not got or got[1] is None:
            return file, fn, False
        return got[0], got[1], True


DATA_ADDR = __import__('re').compile(r'^D_([0-9A-Fa-f]{8})$')


class DataNames:
    """Old data symbol -> name at the target tree, by address (names.tsv D_ rows at both revisions)."""

    def __init__(self, old_text, new_text, overlay_range=None):
        self.overlay = overlay_range
        def table(text):
            by_name, by_addr = collections.defaultdict(set), collections.defaultdict(set)
            for line in text.splitlines():
                c = line.split('\t')
                if line.startswith('#') or len(c) < 3 or not c[1].startswith('D_'):
                    continue
                by_name[c[2]].add(c[0].lower())
                by_addr[c[0].lower()].add(c[2])
            return by_name, by_addr
        self.old_by_name, _ = table(old_text)
        _, self.new_by_addr = table(new_text)
        self.cache, self.stats = {}, collections.Counter()

    def __call__(self, name):
        if name in self.cache:
            return self.cache[name][0]
        addrs = set(self.old_by_name.get(name, ()))
        m = DATA_ADDR.match(name or '')
        if m:
            addrs.add('0x' + m.group(1).lower())
        if not addrs:
            got = (name, '', 'no_address')
        else:
            news = set().union(*(self.new_by_addr.get(a, set()) for a in addrs))
            in_overlay = self.overlay and any(lo <= int(x, 16) < hi for x in addrs for lo, hi in self.overlay)
            if in_overlay and news and name not in self.old_by_name:
                # overlay images share addresses: an address-only match may be another overlay's object
                got = (name, ','.join(sorted(addrs)), 'overlay_unverified:' + '|'.join(sorted(news)))
            elif len(news) == 1:
                new = next(iter(news))
                got = (new, ','.join(sorted(addrs)), 'same' if new == name else 'renamed')
            elif not news:
                d = ['D_%s' % a[2:].upper() for a in sorted(addrs)]
                got = (d[0] if len(d) == 1 else name, ','.join(sorted(addrs)),
                       'same' if d == [name] else 'address_name')
            else:
                got = (name, ','.join(sorted(addrs)), 'ambiguous:' + '|'.join(sorted(news)))
        self.cache[name] = got
        self.stats[got[2].split(':')[0]] += 1
        return got[0]


def split_target(value):
    file, sep, name = value.rpartition(':')
    return (file, name) if sep else (None, value)


def collect_pairs(rt, kinds):
    pairs = set()
    sites = {}
    for r in rows(rt / 'sites.tsv'):
        sites[r['address']] = (r['file'], int(r['line'] or 0), r['function'])
        pairs.add((r['file'], r['function']))
    for r in rows(rt / 'fn_args.tsv'):
        pairs.add((r['file'], r['function']))
    for r in rows(rt / 'callsite_args.tsv.gz'):
        pairs.add((r['callee_file'], r['callee']))
        pairs.add((r['caller_file'], r['caller']))
    for r in rows(rt / 'pointees.tsv.gz'):
        pairs.add((r['file'], r['function']))
        if r['value_class'] == 'func':
            f, n = split_target(r['value_target'])
            if f:
                pairs.add((f, n))
    with gzip.open(rt / 'merged.tsv.gz', 'rt') as fh:
        for line in fh:
            if line.startswith('P\t'):
                p = line.rstrip('\n').split('\t')
                pairs.add((p[3], p[4]))

    def walk(v):
        if isinstance(v, list):
            for x in v:
                walk(x)
        elif isinstance(v, dict):
            if 'file' in v and 'function' in v and v['file'] and v['function']:
                pairs.add((v['file'], v['function']))
            for x in v.values():
                walk(x)
    walk(kinds)
    return pairs, sites


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--db', required=True, type=Path)
    ap.add_argument('--campaign', required=True)
    ap.add_argument('--rt', required=True, type=Path)
    ap.add_argument('--rev', required=True)
    ap.add_argument('--old-root', type=Path)
    ap.add_argument('--codemap', required=True, type=Path)
    ap.add_argument('--tree', required=True, type=Path)
    ap.add_argument('--git-dir', required=True, type=Path)
    ap.add_argument('--to-rev', required=True)
    ap.add_argument('--skip-sites', action='store_true', help='do not load site_facts (fast trial runs)')
    a = ap.parse_args(argv)
    t0 = time.time()
    log = lambda *x: print('[%6.1fs]' % (time.time() - t0), *x, flush=True)  # noqa: E731

    ro = sqlite3.connect('file:%s?mode=ro' % a.codemap, uri=True)
    names_text, renames = tq.git_runtime_inputs(a.git_dir, a.rev, a.to_rev)
    old_names = tq.old_name_addresses(names_text)
    log('names@%s: %d function names; renames %d (deleted %d)' % (
        a.rev, len(old_names), sum(1 for v in renames.values() if v), sum(1 for v in renames.values() if not v)))
    new_names_text = subprocess.run(['git', '--git-dir', str(a.git_dir), 'show', '%s:config/names.tsv' % a.to_rev],
                                    capture_output=True, text=True, check=True).stdout
    spans = ro.execute("SELECT vma, vma + size FROM image WHERE kind='image' AND vma > 0").fetchall()
    dn = DataNames(names_text, new_names_text, spans)

    def dtarget(cls, target):
        return dn(target) if cls in ('global', 'overlay') and target else target
    kinds = json.loads((a.rt / 'kinds_rt.json').read_text())
    pairs, sites = collect_pairs(a.rt, kinds)
    log('pairs %d, sites %d' % (len(pairs), len(sites)))
    # git rename detection misses moves with heavy edits: chain the tree's own move ledger on top
    moves = {}
    text = subprocess.run(['git', '--git-dir', str(a.git_dir), 'show', '%s:ledger/file_moves.tsv' % a.to_rev],
                          capture_output=True, text=True).stdout
    for line in text.splitlines()[1:]:
        c = line.split('\t')
        if len(c) >= 2 and c[0] != c[1]:
            moves[c[0]] = c[1]
    ren = {k: v for k, v in renames.items() if v}
    chained = 0
    for f, _ in pairs:
        cur, seen = ren.get(f, f), set()
        while cur in moves and cur not in seen:
            seen.add(cur)
            cur = moves[cur]
        if cur != ren.get(f, f):
            ren[f] = cur
            chained += 1
    log('file_moves.tsv: %d moves, %d runtime files re-pathed through it' % (len(moves), chained))
    oldtree = OldTree(a.old_root, a.git_dir, a.rev)
    ident = Identity(ro, pairs, old_names, ren, new_names_text, oldtree.text, a.tree)
    log('identity: %s' % json.dumps(dict(ident.stats), sort_keys=True))
    lines = Lines(oldtree, a.tree)

    db = sqlite3.connect(a.db)
    db.executescript(SCHEMA)
    for t in TABLES:
        db.execute('DELETE FROM %s WHERE campaign=?' % t, (a.campaign,))
    C = a.campaign
    db.execute('INSERT OR IGNORE INTO campaign_id(name) VALUES (?)', (C,))
    cid = db.execute('SELECT id FROM campaign_id WHERE name=?', (C,)).fetchone()[0]
    for t in ('pointee_c', 'site_c'):
        db.execute('DELETE FROM %s WHERE cid=?' % t, (cid,))
    interned = {'path': {}, 'func': {}}
    for t, col in (('path', 'path'), ('func', 'name')):
        interned[t] = {v: i for i, v in db.execute('SELECT id, %s FROM %s' % (col, t))}

    def iid(t, value):
        d = interned[t]
        got = d.get(value)
        if got is None:
            col = 'path' if t == 'path' else 'name'
            got = db.execute('INSERT INTO %s(%s) VALUES (?)' % (t, col), (value,)).lastrowid
            d[value] = got
        return got

    db.executemany('INSERT INTO identity VALUES (?,?,?,?,?,?,?,?)',
                   [(C, f, fn, v[3], v[4], v[0], v[1], v[2]) for (f, fn), v in sorted(ident.map.items())])

    entries = []
    with gzip.open(a.rt / 'merged.tsv.gz', 'rt') as fh:
        for line in fh:
            if line.startswith('P\t'):
                p = line.rstrip('\n').split('\t')
                entries.append((p[1], p[3], p[4]))
    member = MemberShift(oldtree.text, sites, entries)
    log('member-relative lines: %s' % json.dumps(dict(member.stats)))
    mstats = collections.Counter()

    def site_of(file, fn, line):
        nf, nfn, _ = ident(file, fn)
        ol, shifted = member(file, fn, line)
        if ol is None and line:
            mstats['rows_member_dropped'] += 1
            return nf, nfn, None, 0
        nl, ex = lines.line(file, nf, ol)
        if shifted:
            mstats['rows_member_shifted'] += 1
            ex = 0
        return nf, nfn, nl, ex

    # fn: function entries (P rows)
    out = []
    with gzip.open(a.rt / 'merged.tsv.gz', 'rt') as fh:
        edges = collections.Counter()
        for line in fh:
            p = line.rstrip('\n').split('\t')
            if p[0] == 'P':
                nf, nfn, _ = ident(p[3], p[4])
                out.append((C, nf, nfn, int(p[2]), p[1]))
            elif p[0] == 'C':
                callee, site = sites.get(p[1]), sites.get(p[2])
                if callee and site:
                    edges[(callee[0], callee[2], site[0], site[2], site[1])] += int(p[3])
    db.executemany('INSERT INTO fn VALUES (?,?,?,?,?)', out)
    log('fn rows %d' % len(out))
    out = []
    for (cef, cen, crf, crn, cl), n in edges.items():
        nf, nfn, nl, ex = site_of(crf, crn, cl)
        ef, en, _ = ident(cef, cen)
        out.append((C, nf, nfn, nl, ex, ef, en, n))
    db.executemany('INSERT INTO edge VALUES (?,?,?,?,?,?,?,?)', out)
    log('edge rows %d' % len(out))

    out = []
    for r in rows(a.rt / 'fn_args.tsv'):
        nf, nfn, _ = ident(r['file'], r['function'])
        out.append((C, nf, nfn, int(r['arg']), int(r['calls'] or 0), int(r['nparams']) if r['nparams'] else None,
                    r['param_type'], int(r['observations'] or 0), int(r['heap_kinds'] or 0), r['values']))
    db.executemany('INSERT INTO arg VALUES (?,?,?,?,?,?,?,?,?,?)', out)
    log('arg rows %d' % len(out))

    out = []
    for r in rows(a.rt / 'callsite_args.tsv.gz'):
        ef, en, _ = ident(r['callee_file'], r['callee'])
        nf, nfn, nl, ex = site_of(r['caller_file'], r['caller'], int(r['line'] or 0))
        out.append((C, ef, en, int(r['arg']), nf, nfn, nl, ex, r['cells'], int(r['calls'])))
    db.executemany('INSERT INTO callsite VALUES (?,?,?,?,?,?,?,?,?,?)', out)
    log('callsite rows %d' % len(out))

    out = []
    for r in rows(a.rt / 'pointees.tsv.gz'):
        nf, nfn, nl, ex = site_of(r['file'], r['function'], int(r['line'] or 0))
        vt = r['value_target']
        if r['value_class'] == 'func':
            f, n = split_target(vt)
            if f:
                vf, vn, _ = ident(f, n)
                vt = '%s:%s' % (vf, vn)
        elif r['value_class'] in ('global', 'overlay'):
            vt = dtarget(r['value_class'], vt)
        out.append((cid, iid('path', nf), nl, ex, iid('func', nfn), r['access'], r['class'],
                    dtarget(r['class'], r['target']), r['offset'], r['value_class'], vt, r['value_offset'],
                    int(r['count'])))
        if len(out) >= 200000:
            db.executemany('INSERT INTO pointee_c VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?)', out)
            out = []
    db.executemany('INSERT INTO pointee_c VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?)', out)
    log('pointee done')

    if not a.skip_sites:
        # one row per (line, function, access, width, object, offset): columns and value bounds dropped,
        # sampled values kept for heap/global/ram/scratch objects only
        agg, n, last_file = {}, 0, None

        def flush():
            db.executemany('INSERT INTO site_c VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?)',
                           [k + (v[0], v[1]) for k, v in agg.items()])
            agg.clear()
        for r in rows(a.rt / 'site_facts.tsv.gz'):
            if r['file'] != last_file and len(agg) > 100000:
                flush()
            last_file = r['file']
            nf, nfn, nl, ex = site_of(r['file'], r['function'], int(r['line'] or 0))
            key = (cid, iid('path', nf), nl, ex, iid('func', nfn), r['access'], int(r['width'] or 0), r['class'],
                   dtarget(r['class'], r['target']), r['offset'], r['offset_range'])
            got = agg.get(key)
            vals = r['values'][:64] if r['class'] != 'overlay' else ''
            if got:
                got[0] += int(r['count'] or 0)
            else:
                agg[key] = [int(r['count'] or 0), vals]
            n += 1
        flush()
        log('site rows %d (input)' % n)

    def fr(v):
        if not isinstance(v, dict):
            return dict(file=None, function=v)
        f, fn, _ = ident(v.get('file'), v.get('function'))
        return dict(file=f, function=fn)

    out = []
    for k in kinds.get('kinds', ()):
        c = k.get('creator') or {}
        cf, cfn, cl, _ = site_of(c.get('file'), c.get('function'), int(c.get('line') or 0)) if c.get('file') else (
            None, None, None, 0)
        recv = [fr(b) for b in k.get('body_receivers', ())]
        ctx = [dict(allocs=x.get('allocs'), frames=[dict(fr(f), line=f.get('line') if isinstance(f, dict) else None) for f in x.get('frames') or ()])
               for x in (k.get('contexts') or [])[:4]]
        gens = k.get('generations') or []
        top = [dict(count=g.get('count'), arg0_body=[fr(b)['function'] for b in g.get('arg0_body', ())][:12])
               for g in sorted(gens, key=lambda g: -(g.get('count') or 0))[:3]]
        out.append((C, k['id'], k.get('role'), k.get('allocator'), k.get('flags'), k.get('size'), k.get('allocs'),
                    k.get('frees'), cf, cfn, cl, json.dumps(recv), json.dumps(ctx), len(gens), json.dumps(top)))
    db.executemany('INSERT INTO kind VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)', out)
    log('kind rows %d' % len(out))

    db.executemany('INSERT INTO dataname VALUES (?,?,?,?,?)',
                   [(C, k, v[0], v[1], v[2]) for k, v in sorted(dn.cache.items()) if v[2] != 'no_address'])
    log('data names: %s' % json.dumps(dict(dn.stats), sort_keys=True))
    meta = dict(source_dir=str(a.rt), source_rev=a.rev, to_rev=a.to_rev, codemap=str(a.codemap),
                codemap_refreshed=dict(ro.execute('SELECT key, value FROM meta')).get('refreshed_at', ''),
                identity=json.dumps(dict(ident.stats), sort_keys=True), datanames=json.dumps(dict(dn.stats)),
                member=json.dumps(dict(member.stats, **mstats)), lines=json.dumps(dict(lines.stats)),
                built_at=time.strftime('%Y-%m-%dT%H:%M:%SZ', time.gmtime()),
                runs=str(len(kinds.get('runs', ()))))
    db.executemany('INSERT OR REPLACE INTO meta VALUES (?,?,?)', [(C, k, v) for k, v in meta.items()])
    db.executescript(INDEXES)
    db.commit()
    log('lines: %s; member rows: %s' % (json.dumps(dict(lines.stats)), json.dumps(dict(mstats))))
    log('done')


if __name__ == '__main__':
    main()
