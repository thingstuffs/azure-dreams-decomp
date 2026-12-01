#!/usr/bin/env python3
"""Generated-view blocker census: for every generated view, which object it views, the canonical record of that
object, and what stops the view from folding into the record.

    view_blockers.py extract  --out DIR [--scope src/dungeon ...] [--workers 4]
    view_blockers.py classify --out DIR [--views PREFIX ...] [--finish-line DIR]
    view_blockers.py prune    --names FILE [--views PREFIX ...] [--apply]

`extract` runs the object_kinds front end (tools/typing/object_kinds.py: clang facts per function, source-order
rebinding of pointer locals) over the physical TUs under --scope and also keeps every record's complete member
layout (leaves with absolute offsets, widths and value classes).  It writes facts.jsonl.gz, extract.json and
sizes.json in object_kinds' own format, so `object_kinds.py report --out DIR` runs on the same folder (kinds.json),
plus layouts.json.gz.

`classify` reads that folder (and kinds.json when present) and lists every generated view (S_<addr>, Rec_, Row_,
R<n>_, *View; GameView excepted) defined in a file under --views.  Per view:

  bases     every (root, delta) the view is applied to: casts to the view (operand value and operand type) and
            member accesses through view-typed pointers;
  object    the object behind the root: `kind:<K>` (arg0 of a callback of object kind K, or the body of an
            allocation K's creator installs it on), `pos`/`sprite` (arg1/arg2 of a node callback),
            `type:<R>` (the operand or parameter is declared R *), `field:<R>.<m>` (a pointer loaded from a
            member declared R *), `data:<name>`, `alloc:<creator>`, `param:<function>:<i>` (unresolved);
  record    the named (non-generated) record that object has: the declared type, or for a kind the named record
            its callbacks and creators already use for the body (several -> the most used, listed in detail);
  blocker   ready            every non-padding leaf of the view has a leaf of the record at the same absolute
                             offset with the same width and value class (signed/unsigned/pointer/float/aggregate);
            missing_member   the record has padding or nothing at a used offset (members listed);
            type_disagrees   a leaf exists there with another width or class (signedness only: `sign` in detail);
            beyond_record    a used leaf lies at or past the record's size;
            no_record        the object is known (kind or allocation) but has no named record;
            identity_unknown no base resolves to an object;
            two_objects      the bases resolve to different objects with different records;
            unused           no cast and no member access reaches the view in the scanned TUs.

Identity roots beyond the static ones (classify --roots, all on by default; each names its evidence in the
detail's `evidence` and in the object's prefix):
  runtime  a parameter whose callers do not resolve statically: the objects the runtime lookup recorded for it
           (classify --runtime, its sqlite index files, read-only).  A cell is an allocated kind (creator site,
           size) at an offset or a placed object.  It names the record the object kinds' callbacks declare for
           that creator site, else the one named record every parameter that received exactly that cell declares
           (the node header below the body, or a member inside a known body, by offset).  One record in every
           observed call -> that record; several -> two_objects; none named -> no_record with the creator.
           Runtime evidence never defines a record: it only names an existing one, and every used leaf must
           still match it (the same rule as the town census's runtime root, whose cell rules this follows);
  header   a pointer loaded at a negative offset from a body (-0x20..-1) is a member of the node header
           (ObjectNodeHeader): its pointee is that member's declared record (position, sprite);
  slot     a function stored into a member whose declared function-pointer type names the parameter;
  flow     a local assigned as a whole only from identified values (and a local declared as a named record).
Runtime and slot roots apply only where the static callers do not decide.

`prune` deletes the typedef of each listed view whose every word occurrence in src/ and include/ lies inside its
one typedef block (a name used anywhere else, or defined twice, is kept and reported).

Byte identity is not decided here: `ready` means a fold tool (layout_swap, merge_named_view, view_swap) may try it.
Outputs in --out: view_blockers.tsv, blocker_summary.tsv, unblockers.tsv (missing members, disagreements and
missing records ranked by the casts they would free), classify.json.
"""
from __future__ import annotations

import argparse
import collections
import csv
from concurrent.futures import ProcessPoolExecutor
import gzip
import json
import os
from pathlib import Path
import re
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path[:0] = [str(HERE), str(HERE.parent)]
import field_census as C  # noqa: E402

GENERATED = re.compile(r'(?:^|_)S_(?:func_)?[0-9A-Fa-f]{6,8}|^Rec_|^Row_|^R\d+_|(?<!^Game)View$|_pre$|'
                       r'^Func[0-9A-Fa-f]{8}|[0-9A-Fa-f]{8}(?:State|Args?|Data|Ctx|Work)$')
PAD = re.compile(r'^(?:pad|_pad|unused|filler|reserved)', re.I)
LAYOUT_LINE = re.compile(r'^\s*(\d+)(?::(\d+)-(\d+))? \| (\s*)(.*)$')
SIZE_LINE = re.compile(r'\[sizeof=(\d+), (?:dsize=\d+, )?align=(\d+)')
HEADER_SIZE = 0x20
NONCANON_CLASSES = {'generated_view', 'mostly_pad_view', 'address_named_record', 'file_local_view_of_external_object',
                    'file_pointer_view_no_own_object', 'module_abi_view_unverified', 'union_definition_as_record'}
FINISH_LINE = os.environ.get('FINISH_LINE_DIR', '')
ROOTS = ('runtime', 'header', 'slot', 'flow')
VIEW_CAST_CLASSES = ('generated_view', 'macro_arg:generated_view', 'hardware_address_generated_view')
ADDRESS_NAMED = re.compile(r'[0-9A-Fa-f]{8}|^ovl_|^D_')
WEAK_NAMES = {'Ctx', 'Ent', 'Unit', 'Obj', 'Container', 'Node', 'Object', 'RuntimeObject', 'Entity', 'Entry'}
RT_CELL = re.compile(r'(rk\d+|ram:[A-Za-z_]\w*)\+(0x[0-9A-Fa-f]+)=(\d+)')
UNRESOLVED_CREATORS = ('call_native', '', None)


def generated(name):
    return bool(GENERATED.search(name or ''))


def short(ident):
    return ident.rsplit(':', 1)[-1] if ident else ident


# ------------------------------------------------------------------------------------------------- layouts

def value_class(types, t):
    """(width, class, count) of a member type: class s/u/p/f/r (record) ; arrays give the element and count."""
    r = types.resolve(t)
    count = 1
    m = re.match(r'^(.*)\[(\d*)\]$', r)
    while m:
        count *= int(m.group(2) or 0) or 1
        r = m.group(1)
        m = re.match(r'^(.*)\[(\d*)\]$', r)
    if r.endswith('*') or r == 'fnptr*':
        return 4, 'p', count
    if r.startswith('rec:'):
        lay = types.layouts.get(r[4:])
        return (lay or {}).get('size'), 'r', count
    w = types.size(r)
    return w, types.sign(r), count


def leaf_layouts(text, types):
    """clang -fdump-record-layouts-complete text -> {record_key: {'size', 'leaves': [[off, w, cls, count, path]]}}.

    Every member line is kept with its absolute offset; a leaf is a line no deeper line follows.  Union and struct
    members both appear; bit-fields are leaves of their storage width with class 'b'."""
    out = {}
    for block in text.split('*** Dumping AST Record Layout')[1:]:
        lines = [l for l in block.splitlines() if l.strip()]
        if not lines:
            continue
        m = LAYOUT_LINE.match(lines[0])
        if not m:
            continue
        base = len(m.group(4))
        head = m.group(5)
        key = C.record_key(head)
        if key in out:
            continue
        rows, size, stack = [], None, []
        for line in lines[1:]:
            s = SIZE_LINE.search(line)
            if s:
                if size is None:
                    size = int(s.group(1))
                continue
            m = LAYOUT_LINE.match(line)
            if not m:
                continue
            depth = (len(m.group(4)) - base) // 2
            if depth < 1:
                continue
            body = m.group(5).rstrip()
            name = body.rsplit(' ', 1)[-1] if ' ' in body else ''
            ftype = body[:len(body) - len(name)].strip() if name else body
            if name.startswith('(') or ftype in ('struct', 'union'):
                ftype, name = body, ''
            del stack[depth - 1:]
            stack.append(name)
            rows.append((int(m.group(1)), depth, ftype, '.'.join(x for x in stack if x), m.group(2) is not None))
        leaves = []
        for i, (off, depth, ftype, path, bit) in enumerate(rows):
            if i + 1 < len(rows) and rows[i + 1][1] > depth:
                continue
            if bit:
                w, cls, count = (types.size(ftype) or 4), 'b', 1
            else:
                w, cls, count = value_class(types, ftype)
            leaves.append([off, w, cls, count, path, ftype])
        out[key] = {'size': size, 'leaves': leaves}
    return out


# ------------------------------------------------------------------------------------------------- extract

def extract_one(args):
    import object_kinds as K
    res, lay_text, types = K.extract_tu_full(args)
    lays = {}
    if types is not None and lay_text:
        names = collections.defaultdict(list)
        for k, v in types.layouts.items():
            names[id(v)].append(k)
        raw = leaf_layouts(lay_text, types)
        for key, lay in raw.items():
            keys = [key]
            if key.startswith('@') and key in types.layouts:
                keys = [k for k in names[id(types.layouts[key])] if not k.startswith('@')] or [key]
            for k in keys:
                ident, strong = types.type_identity(k)
                lays.setdefault(ident, dict(lay, name=k, file=types.record_files.get(k, ''), strong=strong))
    res['layouts'] = lays
    res['global_types'] = {k: types.resolve(v) for k, v in getattr(types, 'global_types', {}).items()} if types else {}
    return res


def cmd_extract(args):
    root = Path(args.root).resolve()
    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    tus, _ = C.physical_tus(root)
    if args.scope:
        tus = [t for t in tus if t.startswith(tuple(args.scope))]
    seen, errors, nfun = set(), [], 0
    header_types, sizes, layouts, gtypes = set(), {}, {}, {}
    with gzip.open(out / 'facts.jsonl.gz', 'wt') as fh, ProcessPoolExecutor(max_workers=args.workers) as ex:
        for res in ex.map(extract_one, [(str(root), t) for t in tus], chunksize=4):
            if res.get('error'):
                errors.append((res['tu'], res['error']))
            header_types.update(res.get('header_types', []))
            for k, v in (res.get('sizes') or {}).items():
                sizes.setdefault(k, v)
            for k, v in (res.get('layouts') or {}).items():
                layouts.setdefault(k, v)
            for k, v in (res.get('global_types') or {}).items():
                gtypes.setdefault(k, v)
            for f in res['functions']:
                key = (f['file'], f['func'])
                if key in seen:
                    continue
                seen.add(key)
                nfun += 1
                fh.write(json.dumps(f) + '\n')
    meta = {'tus': len(tus), 'functions': nfun, 'errors': errors, 'header_types': sorted(header_types),
            'scope': args.scope or []}
    (out / 'extract.json').write_text(json.dumps(meta, indent=1) + '\n')
    (out / 'sizes.json').write_text(json.dumps(sizes) + '\n')
    with gzip.open(out / 'layouts.json.gz', 'wt') as fh:
        json.dump(layouts, fh)
    (out / 'globals.json').write_text(json.dumps(gtypes) + '\n')
    print(json.dumps({'tus': len(tus), 'functions': nfun, 'tu_errors': len(errors), 'records': len(layouts)}))
    return 0



# ------------------------------------------------------------------------------------------------- classify

def leaf_ok(leaf):
    return not PAD.match(leaf[4].rsplit('.', 1)[-1] or '')


def find_member_offset(lay, field):
    """Offset of a top-level member path (field or field[i]) inside a layout, or None."""
    if not lay or not field:
        return None
    m = re.match(r'^(\w+)\[(\d+)\]$', field)
    name, idx = (m.group(1), int(m.group(2))) if m else (field, 0)
    best = None
    for off, w, cls, count, path, *_ in lay["leaves"]:
        if path == name or path.startswith(name + '.'):
            if best is None or off < best[0]:
                best = (off, w if path == name else None)
    if best is None:
        return None
    return best[0] + (idx * best[1] if idx and best[1] else 0)


def compare(view, rec, shift, used=None, writes_only=()):
    """Issues of laying a view's used non-padding leaves over a record at shift: list of (blocker, detail dict).

    used: top-level member names seen through the view (None or empty: every non-padding leaf).  A match found
    only on a second union leaf is reported as ('alt', ...). A store-only member matches either integer sign."""
    size = rec.get('size') or 0
    rleaves = rec['leaves']
    groups = collections.OrderedDict()
    for leaf in view['leaves']:
        if used and leaf[4].split('.', 1)[0] not in used:
            continue
        if leaf_ok(leaf) and leaf[1]:
            groups.setdefault(leaf[0], []).append(leaf)
    issues = []
    for off, alts in groups.items():
        a = off + shift
        if a < 0 or a >= size or a + min(l[1] for l in alts) > size:
            issues.append(('beyond_record', {'off': a, 'member': alts[0][4], 'w': alts[0][1], 'size': size}))
            continue
        here = [r for r in rleaves if r[0] <= a < r[0] + (r[1] or 0) * max(r[3], 1)]
        ok = None
        for v in alts:
            for r in here:
                if not leaf_ok(r):
                    continue
                inside = (a - r[0]) % (r[1] or 1) == 0
                same_value = r[2] == v[2] or (v[4].split('.', 1)[0] in writes_only and
                                                {r[2], v[2]} == {'s', 'u'})
                if inside and r[1] == v[1] and same_value:
                    if v[3] <= 1 or r[3] >= v[3] + (a - r[0]) // (r[1] or 1):
                        ok = r
                        break
            if ok:
                break
        if ok:
            first = [r for r in here if leaf_ok(r) and r[0] == ok[0] and r[1] == ok[1]]
            if first and first[0] is not ok and first[0][4].rsplit('.', 1)[0] != ok[4].rsplit('.', 1)[0]:
                issues.append(('alt', {'off': a, 'record_member': ok[4]}))
            continue
        live = [r for r in here if leaf_ok(r)]
        v = alts[0]
        if not live:
            issues.append(('missing_member', {'off': a, 'member': v[4], 'w': v[1], 'cls': v[2],
                                              'record_has': (here[0][4] if here else '')}))
            continue
        r = min(live, key=lambda r: (abs(r[0] - a), r[1] != v[1]))
        sub = 'sign' if (r[1] == v[1] and r[0] == a and {r[2], v[2]} == {'s', 'u'}) else (
            'width' if r[1] != v[1] or r[0] != a else 'class')
        issues.append(('type_disagrees', {'off': a, 'member': v[4], 'view': '%s%d' % (v[2], v[1]),
                                          'record_member': r[4], 'record': '%s%d' % (r[2], r[1]), 'sub': sub}))
    return issues


def type_name(text):
    """'ActorRecord * state' / 'struct Foo *' -> ('Foo', pointer depth) of a declaration or type text."""
    t = re.sub(r'\b(?:const|volatile|struct|union)\b', ' ', text or '')
    m = re.match(r'^\s*([A-Za-z_]\w*)\s*(\**)', t)
    if not m:
        return None, 0
    return m.group(1), len(m.group(2))


class Runtime:
    """Recorded runtime arguments (the private lookup's sqlite index, read-only): which objects each parameter of
    a function received.  A cell is ('heap', kind key, offset) for an allocation or ('ram', name, offset) for a
    placed object; a kind key is (creator, line, size, allocator) when the creator site is known, else the
    campaign-local kind id (the cells of two unresolved kinds are never merged)."""

    def __init__(self, dbs):
        import sqlite3
        self.args = collections.defaultdict(collections.Counter)       # (file, func, idx) -> cells
        self.args_by_func = collections.defaultdict(collections.Counter)  # (func, idx) -> cells
        self.kinds_by_creator = collections.defaultdict(set)            # (creator, allocator) -> kind keys
        self.decl_params = {}                                           # (file, func) -> [param text]
        for n, path in enumerate(dbs):
            db = sqlite3.connect('file:%s?mode=ro' % path, uri=True)
            kinds = {}
            for kid, role, alloc, cfile, creator, line, flags, size in db.execute(
                    'SELECT id, role, allocator, creator_file, creator, line, flags, size FROM kind'):
                if creator in UNRESOLVED_CREATORS or not line:
                    key = ('rk', n, kid, size)
                else:
                    key = (creator, line, size, alloc)
                    self.kinds_by_creator[(creator, alloc)].add(key)
                kinds[kid] = key
            for file, func, arg, cells in db.execute('SELECT file, function, arg, cells FROM argument'):
                for k, off, cnt in RT_CELL.findall(cells or ''):
                    if k.startswith('ram:'):
                        cell = ('ram', k[4:], int(off, 16))
                    elif k in kinds:
                        cell = ('heap', kinds[k], int(off, 16))
                    else:
                        continue
                    self.args[(file, func, int(arg))][cell] += int(cnt)
                    self.args_by_func[(func, int(arg))][cell] += int(cnt)
            for file, func, params in db.execute('SELECT file, function, params FROM definition'):
                try:
                    self.decl_params.setdefault((file, func), json.loads(params or '[]'))
                except ValueError:
                    pass
            db.close()

    def cells(self, file, func, idx):
        return self.args.get((file, func, idx)) or self.args_by_func.get((func, idx)) or collections.Counter()


def cell_text(cell):
    if cell[0] == 'ram':
        return '%s+0x%x' % (cell[1], cell[2])
    k = cell[1]
    if k[0] == 'rk':
        return 'unresolved creator size %d +0x%x' % (k[3], cell[2])
    return '%s:%d size %d +0x%x' % (k[0], k[1], k[2], cell[2])


class Census:
    def __init__(self, out, views_prefixes, root=ROOT, noncanon=None, fl_casts=None, runtime=None, roots=ROOTS):
        out = Path(out)
        self.runtime = runtime
        self.roots = set(roots or ())
        self.cite = {}
        self.root = Path(root)
        self.funcs = []
        with gzip.open(out / 'facts.jsonl.gz', 'rt') as fh:
            for line in fh:
                self.funcs.append(json.loads(line))
        with gzip.open(out / 'layouts.json.gz', 'rt') as fh:
            self.layouts = json.load(fh)
        self.by_name = collections.defaultdict(list)
        for ident, lay in self.layouts.items():
            self.by_name[lay.get('name') or short(ident)].append(ident)
        kinds = json.loads((out / 'kinds.json').read_text()) if (out / 'kinds.json').exists() else {'kinds': []}
        installs = json.loads((out / 'installs.json').read_text()) if (out / 'installs.json').exists() else []
        self.prefixes = tuple(views_prefixes)
        self.noncanon = set(noncanon or ())
        self.fl_casts = fl_casts or {}
        self.cb_kind, self.kind_files = {}, {}
        for k in kinds.get('kinds', []):
            for cb in k['callbacks']:
                self.cb_kind[cb['func']] = k['kind']
                if cb.get('file'):
                    self.cb_kind['%s@%s' % (cb['func'].split('@')[0], cb['file'])] = k['kind']
            self.kind_files[k['kind']] = k
        self.alloc_kind = {}
        for i in installs:
            if i.get('node') and i.get('role') == 'update':
                kind = self.cb_kind.get(i['cb'])
                if kind:
                    self.alloc_kind[(i['file'], i['func'], i['node'][0])] = (kind, i['node'][1] + HEADER_SIZE)
        self.fn_params = {}
        for f in self.funcs:
            self.fn_params[(f['file'], f['func'])] = f['params']
        self.kind_records = self._kind_records()
        gpath = out / 'globals.json'
        self.global_types = json.loads(gpath.read_text()) if gpath.exists() else {}
        self.callers = collections.defaultdict(list)
        self.fn_stores = collections.defaultdict(list)     # function stored as a value -> [(slot root, off, file, by)]
        self.local_stores = collections.defaultdict(list)  # (file, func, local root) -> [rhs ref or None]
        for f in self.funcs:
            for c in f['calls']:
                self.callers[c['callee']].append((f['file'], f['func'], c.get('args')))
            for s in f.get('stores', ()):
                lhs, rhs = s.get('lhs'), s.get('rhs')
                if rhs and rhs[0] and rhs[0].startswith('fn:') and lhs and lhs[0]:
                    self.fn_stores[rhs[0][3:]].append((lhs[0], lhs[1], f['file'], f['func']))
                if lhs and lhs[0] and lhs[1] == 0 and lhs[0].startswith(('v:', 'o:')) and \
                        (s.get('text') or '').strip() == lhs[0].split(':')[1]:
                    self.local_stores[(f['file'], f['func'], lhs[0])].append(rhs if rhs and rhs[0] else None)
        self.kinds_by_site = collections.defaultdict(set)
        for k in kinds.get('kinds', []):
            for cr in k.get('creators', ()):
                for ln in cr.get('lines') or ():
                    self.kinds_by_site[(cr['func'], ln)].add(k['kind'])
        self.cell_types = collections.defaultdict(collections.Counter)
        self.part_cells = {}          # heap cell -> 'ObjectPosition' / 'SpriteFrameState' (what the dispatcher passed)
        if runtime is not None:
            for (file, func, idx), cells in runtime.args.items():
                rec = self.param_record(file, func, idx)
                if rec:
                    for cell, n in cells.items():
                        self.cell_types[cell][rec] += n
            for k in kinds.get('kinds', []):
                for cb in k['callbacks']:
                    for idx, part in ((1, 'ObjectPosition'), (2, 'SpriteFrameState')):
                        for cell in runtime.args.get((cb.get('file'), cb['func'].split('@')[0], idx), ()):
                            if cell[0] == 'heap' and cell[2] > HEADER_SIZE:
                                self.part_cells.setdefault(cell, set()).add(part)

    # ---- identity roots beyond the static callers -----------------------------------------------------

    def weak(self, name):
        return (not name or generated(name) or name in self.noncanon or bool(ADDRESS_NAMED.search(name))
                or name in WEAK_NAMES)

    def param_record(self, file, func, idx):
        """Named record a parameter is declared to point at (this scan's facts first, else the lookup's own
        definition table); weak (generated, address-named, placeholder) names do not count."""
        params = self.fn_params.get((file, func))
        if params is not None:
            canon = params[idx]['canon'] if idx < len(params) else ''
            if not canon.startswith('rec:') or not canon.endswith('*') or canon.endswith('**'):
                return None
            name = canon[4:-1]
        else:
            texts = (self.runtime.decl_params.get((file, func)) if self.runtime else None) or []
            if idx >= len(texts):
                return None
            name, depth = type_name(texts[idx])
            if depth != 1:
                return None
        if self.weak(name) or not self.named('rec:%s*' % name):
            return None
        return name

    def site_kinds(self, creator, line):
        """object_kinds kinds of an allocation site: the exact line, else the creator's kinds when they all sit on
        one line, else the kinds within three lines (the lookup's lines come from an older tree)."""
        kinds = self.kinds_by_site.get((creator, line))
        if kinds:
            return kinds
        sites = {ln: ks for (c, ln), ks in self.kinds_by_site.items() if c == creator}
        if len(sites) == 1:
            return next(iter(sites.values()))
        near = [ks for ln, ks in sites.items() if abs(ln - line) <= 3]
        return near[0] if len(near) == 1 else set()

    def cell_record(self, cell):
        """A runtime cell -> (record name, shift) | ('*multi', [names]) | (None, what).

        The body of an allocation (node + 0x20) takes the records of the object kinds installed at that creator
        site (one site that installs several kinds with different records gives several); the parameters that
        receive a body do not decide it (a generic creator's body reaches callbacks typed by their own views).
        A body without a creator site (made by native code) takes the one record every parameter receiving it
        declares.  A cell the dispatcher passed as a callback's position or sprite is that part; a cell inside a
        known body is that body at the offset; below the body it is the node header."""
        if cell[0] == 'heap':
            key, off = cell[1], cell[2]
            if off == HEADER_SIZE:
                if key[0] != 'rk':
                    kinds = self.site_kinds(key[0], key[1])
                    recs = sorted({short(r[0][0]) for r in (self.kind_records.get(k) for k in kinds) if r})
                    recs = [r for r in recs if not self.weak(r)]
                    if len(recs) == 1 and all(self.kind_records.get(k) for k in kinds):
                        return recs[0], 0
                    if len(recs) > 1:
                        return '*multi', recs
                    return None, 'runtime kind %s%s' % (cell_text(cell), ' (%s)' % ','.join(sorted(kinds))[:80]
                                                         if kinds else '')
                recs = collections.Counter({r: n for r, n in (self.cell_types.get(cell) or {}).items()
                                            if r != 'ObjectNodeHeader'})
                if len(recs) == 1:
                    return next(iter(recs)), 0
                if recs:
                    return '*multi', sorted(recs)
                return None, 'runtime kind %s' % cell_text(cell)
            parts = self.part_cells.get(cell)
            if parts and len(parts) == 1:
                return next(iter(parts)), 0
            if 0 <= off < HEADER_SIZE:
                return 'ObjectNodeHeader', off
            body, sh = self.cell_record(('heap', key, HEADER_SIZE))
            if body and body != '*multi' and off - HEADER_SIZE < (self.size_of(body) or 0):
                return body, off - HEADER_SIZE
            recs = self.cell_types.get(cell)
            if recs and len(recs) == 1:
                return next(iter(recs)), 0
            if recs:
                return '*multi', sorted(recs)
            return None, 'runtime kind %s' % cell_text(cell)
        name, off = cell[1], cell[2]
        r, is_ptr = self.record_of_type(self.global_types.get(name))
        if r and not is_ptr and not self.weak(short(r)):
            return short(r), off
        recs = self.cell_types.get(cell)
        if recs:
            return (next(iter(recs)), 0) if len(recs) == 1 else ('*multi', sorted(recs))
        return None, 'placed %s' % cell_text(cell)

    def size_of(self, name):
        ids = self.by_name.get(name) or []
        return (self.layouts[ids[0]].get('size') or 0) if ids else 0

    def cells_obj(self, cells, why):
        """Several observed cells -> (object, record identity or None, shift); placed objects without a record
        of their own do not vote when an allocated kind is among the cells."""
        verdicts = [(c, self.cell_record(c)) for c in sorted(cells, key=lambda c: -cells[c])]
        if any(c[0] == 'heap' for c, _ in verdicts):
            verdicts = [(c, v) for c, v in verdicts if c[0] == 'heap' or v[0]]
        found = set()
        for c, (name, sh) in verdicts:
            if name == '*multi':
                found.update((n, 0) for n in sh)
            elif name:
                found.add((name, sh))
        cited = '%s: %s' % (why, ', '.join('%s=%d' % (cell_text(c), cells[c]) for c, _ in verdicts[:4]))
        unnamed = [v[1] for c, v in verdicts if not v[0]]
        if len(found) == 1 and not unnamed:
            (name, sh), = found
            obj = 'runtime:%s' % name
            self.cite[obj + '@' + why] = cited
            return obj + '@' + why, self.named('rec:%s*' % name), sh
        if found:
            obj = 'rt_multi:%s' % '|'.join(sorted('%s@%d' % f for f in found) + sorted(set(unnamed))[:2])
            self.cite[obj] = cited
            return obj, None, 0
        obj = 'runtime_norecord:%s' % (unnamed[0] if unnamed else 'none')
        self.cite[obj] = cited
        return obj, None, 0

    def runtime_obj(self, file, func, idx):
        if self.runtime is None or 'runtime' not in self.roots:
            return None
        cells = self.runtime.cells(file, func, idx)
        if not cells:
            return None
        return self.cells_obj(cells, 'rtq %s arg %d' % (func, idx))

    def slot_obj(self, func, file, idx, depth):
        """A function stored into a member slot: the slot's declared function-pointer type names the parameter."""
        if 'slot' not in self.roots:
            return None
        found = set()
        for slot_root, off, sfile, by in self.fn_stores.get(func, ()):
            o, r, sh = self.obj_of(slot_root, by, sfile, depth + 1)
            if not r:
                continue
            for leaf in self.layouts[r]['leaves']:
                if leaf[0] == sh + off and len(leaf) > 5 and '(*' in leaf[5]:
                    m = re.search(r'\(\s*\*[^)]*\)\s*\((.*)\)\s*$', leaf[5])
                    ps = [a.strip() for a in (m.group(1).split(',') if m else []) if a.strip()]
                    if idx < len(ps):
                        name, d = type_name(ps[idx])
                        if d == 1 and not self.weak(name) and self.named('rec:%s*' % name):
                            found.add((name, '%s.%s stored by %s' % (short(r), leaf[4], by)))
        names = sorted({n for n, _ in found})
        if len(names) != 1:
            return None
        obj = 'slot:%s' % names[0]
        self.cite[obj] = '; '.join(sorted(w for _, w in found))[:200]
        return obj, self.named('rec:%s*' % names[0]), 0

    def flow_obj(self, root, func, file, depth):
        """A local assigned as a whole only from identified values takes their identity."""
        if 'flow' not in self.roots or depth > 3:
            return None
        srcs = self.local_stores.get((file, func, root))
        if not srcs or any(s is None for s in srcs):
            return None
        got = set()
        for ref in srcs:
            o, r, sh = self.obj_of(ref[0], func, file, depth + 1)
            if not r:
                return None
            got.add((r, sh + ref[1]))
        if len(got) != 1:
            return None
        (r, sh), = got
        obj = 'flow:%s' % short(r)
        self.cite[obj] = 'assigned from %s' % ', '.join(sorted({s[0] for s in srcs}))[:160]
        return obj, r, sh

    def kind_of_callback(self, func, file):
        return self.cb_kind.get('%s@%s' % (func, file)) or self.cb_kind.get(func)

    def named(self, canon):
        """'rec:X*' with X a named non-generated laid-out record -> its identity."""
        if not canon or not canon.startswith('rec:') or not canon.endswith('*') or canon.endswith('**'):
            return None
        name = canon[4:-1]
        if name.startswith('@') or generated(name) or name in self.noncanon:
            return None
        ids = self.by_name.get(name) or []
        return ids[0] if ids else None

    def _kind_records(self):
        votes = collections.defaultdict(collections.Counter)
        for f in self.funcs:
            kind = self.kind_of_callback(f['func'], f['file'])
            if kind and f['params']:
                r = self.named(f['params'][0]['canon'])
                if r:
                    votes[kind][r] += 3
                for c in f['casts']:
                    if c['ref'] == ['p:%s:0' % f['func'], 0] and not c.get('gen'):
                        r = self.named('rec:%s*' % c['name'])
                        if r:
                            votes[kind][r] += 1
            for c in f['casts']:
                if c['ref'] and c['ref'][0].startswith('c:'):
                    hit = self.alloc_kind.get((f['file'], f['func'], c['ref'][0]))
                    if hit and c['ref'][1] == hit[1] and not c.get('gen'):
                        r = self.named('rec:%s*' % c['name'])
                        if r:
                            votes[hit[0]][r] += 1
        return {k: v.most_common() for k, v in votes.items()}

    def record_of_type(self, canon):
        """Named record identity of a canonical type: 'rec:X' (object) or 'rec:X*' (pointer) -> (ident, is_ptr)."""
        if not canon:
            return None, False
        canon = re.sub(r'\[\d*\]$', '', canon)
        if canon.endswith('*') and not canon.endswith('**'):
            return self.named(canon), True
        if canon.startswith('rec:') and not canon.endswith('*'):
            return self.named(canon + '*'), False
        return None, False

    def leaf_pointee(self, rid, off):
        """Named record a pointer member of record rid at off points to, with the member path."""
        lay = self.layouts.get(rid)
        if not lay:
            return None, None
        for leaf in lay['leaves']:
            if leaf[0] == off and leaf[2] == 'p' and len(leaf) > 5:
                t = leaf[5].replace('const ', '').strip()
                m = re.match(r'^(?:struct |union )?(\w+)\s*\*$', t)
                if m:
                    r = self.named('rec:%s*' % m.group(1))
                    if r:
                        return r, leaf[4]
                return None, leaf[4]
        return None, None

    def resolve(self, root, delta, opnd, func, file, depth=0):
        """(object, record identity or None, shift into the record) for one base (root + delta)."""
        if opnd:
            r = self.named(opnd)
            if r:
                return 'type:' + short(r), r, delta
        obj, rid, shift = self.obj_of(root, func, file, depth)
        return obj, rid, (shift + delta) if rid else delta

    def obj_of(self, root, func, file, depth=0):
        """Object a root pointer value points into: (object, record or None, offset of the pointer in it)."""
        if depth > 4:
            return 'unknown', None, 0
        if root.startswith('p:'):
            fname, idx = root[2:].rsplit(':', 1)[0], int(root.rsplit(':', 1)[1])
            params = self.fn_params.get((file, fname)) or []
            canon = params[idx]['canon'] if idx < len(params) else None
            r = self.named(canon)
            if r:
                return 'type:' + short(r), r, 0
            kind = self.kind_of_callback(fname, file)
            if kind and idx == 0:
                recs = self.kind_records.get(kind) or []
                if not recs:
                    rt = self.runtime_obj(file, fname, idx)
                    if rt is not None and rt[1]:
                        return rt
                return 'kind:' + kind, (recs[0][0] if recs else None), 0
            if kind and idx == 1:
                return 'pos', self.named('rec:ObjectPosition*'), 0
            if kind and idx == 2:
                return 'sprite', self.named('rec:SpriteFrameState*'), 0
            got = collections.Counter()
            for cfile, cfunc, args in self.callers.get(fname, ()):
                ref = args[idx] if args and idx < len(args) else None
                if ref is None or (cfile, cfunc) == (file, fname):
                    continue
                o, r, sh = self.obj_of(ref[0], cfunc, cfile, depth + 1)
                if r or not o.startswith(('unknown', 'param:', 'field')):
                    got[(o, r, sh + ref[1] if r else 0)] += 1
            got = collections.Counter({k: v for k, v in got.items() if k[1] is not None}) or got
            if got and len({k[1] for k in got}) == 1:
                (o, r, sh), _ = got.most_common(1)[0]
                return ('caller:' + o) if not o.startswith('caller:') else o, r, sh
            static_recs = any(k[1] for k in got)
            rt = None if static_recs else self.runtime_obj(file, fname, idx)
            if rt is not None and (rt[1] or not got):
                return rt
            sl = self.slot_obj(fname, file, idx, depth)
            if sl is not None:
                return sl
            if got:
                return 'callers:' + ','.join(sorted({k[0] for k in got}))[:120], None, 0
            if rt is not None:
                return rt
            return 'param:%s:%d' % (fname, idx), None, 0
        if root.startswith('c:'):
            hit = self.alloc_kind.get((file, func, root))
            callee = root.split(':', 2)[2] if root.count(':') >= 2 else root
            if hit:
                kind, body = hit
                recs = self.kind_records.get(kind) or []
                if recs:
                    return 'kind:' + kind, recs[0][0], -body
                return 'kind:' + kind, None, 0
            if callee.startswith(('allocate', 'initialize_scene_object')):
                return 'alloc:%s' % func, None, 0
            return 'call:%s' % callee.rsplit(':', 1)[-1], None, 0
        if root.startswith('g:'):
            name = root[2:]
            r, is_ptr = self.record_of_type(self.global_types.get(name))
            if r and not is_ptr:
                return 'data:%s' % short(name), r, 0
            return 'data:%s' % short(name), None, 0
        if root.startswith('*('):
            m = re.match(r'^\*\((.*)([+-]\d+)\)$', root)
            if not m:
                return 'field', None, 0
            inner, off = m.group(1), int(m.group(2))
            if inner.startswith('g:') and off == 0:
                r, is_ptr = self.record_of_type(self.global_types.get(inner[2:]))
                if r and is_ptr:
                    return 'type:' + short(r), r, 0
            o, r, sh = self.obj_of(inner, func, file, depth + 1)
            if r:
                pr, path = self.leaf_pointee(r, sh + off)
                if pr:
                    return 'field:%s.%s' % (short(r), path), pr, 0
                hdr = self.named('rec:ObjectNodeHeader*')
                if 'header' in self.roots and hdr and -HEADER_SIZE <= sh + off < 0:
                    pr, path = self.leaf_pointee(hdr, sh + off + HEADER_SIZE)
                    if pr:
                        obj = 'header:ObjectNodeHeader.%s' % path
                        self.cite[obj] = 'pointer loaded at body%+d of %s' % (sh + off, short(r))
                        return obj, pr, 0
                return 'field:%s.%s' % (short(r), path or '+0x%X' % (sh + off)), None, 0
            return 'field', None, 0
        if root.startswith(('k:', 'i:')) or re.match(r'^-?\d+$', root):
            return 'fixed_address', None, 0
        if root.startswith('t:') and 'flow' in self.roots:
            m = re.match(r'^t:(.*?):[vo]:', root)
            tname = m.group(1).rsplit(':', 1)[-1] if m else ''
            name, d = type_name(tname)
            if name and not self.weak(name) and self.named('rec:%s*' % name):
                obj = 'local:%s' % name
                self.cite[obj] = 'local declared as %s' % tname
                return obj, self.named('rec:%s*' % name), 0
            return 'unknown', None, 0
        if root.startswith(('v:', 'o:')):
            fl = self.flow_obj(root, func, file, depth)
            if fl is not None:
                return fl
        return 'unknown', None, 0

    def views(self):
        out = {}
        for ident, lay in self.layouts.items():
            name = lay.get('name') or short(ident)
            f = lay.get('file') or ''
            if (generated(name) or name in self.noncanon) and not name.startswith('@') and f.startswith(self.prefixes):
                out[ident] = lay
        return out

    def run(self):
        views = self.views()
        bases = collections.defaultdict(list)
        casts = collections.Counter()
        users = collections.defaultdict(set)
        used = collections.defaultdict(set)
        read = collections.defaultdict(set)
        nobase = collections.Counter()
        for f in self.funcs:
            for c in f['casts']:
                t = c.get('target')
                if t in views:
                    casts[t] += 1
                    users[t].add(f['file'])
                    if c.get('ref'):
                        bases[t].append((c['ref'][0], c['ref'][1], c.get('opnd'), f['func'], f['file']))
                    else:
                        nobase[t] += 1
            for s in f['sites']:
                t = s.get('view')
                if t in views and s.get('ref'):
                    users[t].add(f['file'])
                    mo = find_member_offset(views[t], s.get('field'))
                    if s.get('field'):
                        member = re.sub(r'\[\d+\]$', '', s['field'])
                        used[t].add(member)
                        if s.get('rw') != 'w':
                            read[t].add(member)
                    if mo is not None:
                        bases[t].append((s['ref'][0], s['ref'][1] - mo, None, f['func'], f['file']))
            for p in f['params']:
                r = p['canon']
                if r.startswith('rec:') and r.endswith('*'):
                    for t in self.by_name.get(r[4:-1].rstrip('*'), ()):
                        if t in views:
                            users[t].add(f['file'])
        rows = []
        for ident, lay in sorted(views.items()):
            objs = collections.Counter()
            for root, delta, opnd, func, file in bases.get(ident, ()):
                o, r, sh = self.resolve(root, delta, opnd, func, file)
                if o.startswith('rt_multi:'):
                    added = 0
                    for part in o.split(':', 1)[1].split('|'):
                        name, _, s = part.rpartition('@')
                        rid = self.named('rec:%s*' % name) if name else None
                        if rid and s.lstrip('-').isdigit():
                            objs[(o, rid, int(s) + delta)] += 1
                            added += 1
                    if added and added == len(o.split(':', 1)[1].split('|')):
                        continue
                    if added:
                        objs[(o, None, delta)] += 1      # a kind without a record beside the named ones
                        continue
                objs[(o, r, sh)] += 1
            row = {'view': short(ident), 'ident': ident, 'header': lay.get('file'), 'users': sorted(users[ident]),
                   'casts': self.fl_casts.get(short(ident), casts[ident]) if self.fl_casts else casts[ident],
                   'scanned_casts': casts[ident], 'size': lay.get('size'), 'object': '', 'record': '',
                   'blocker': '', 'detail': {}}
            known = {k: v for k, v in objs.items() if k[0] not in ('unknown', 'field') and not k[0].startswith('param:')}
            with_rec = {k: v for k, v in known.items() if k[1]}
            if not bases.get(ident):
                has_users = users[ident] or row['casts']
                row['blocker'] = 'identity_unknown' if has_users else 'unused'
                row['detail'] = {'why': 'no base' if has_users else 'no cast or member access'}
            elif not known:
                row['blocker'] = 'identity_unknown'
                why = collections.Counter()
                for k, v in objs.items():
                    why['local' if k[0] == 'unknown' else 'untyped_member' if k[0].startswith('field') else
                        'param' if k[0].startswith(('param:', 'callers:')) else k[0]] += v
                if nobase[ident]:
                    why['no_ref'] += nobase[ident]
                row['detail'] = {'why': dict(why), 'bases': sorted({k[0] for k in objs})[:4]}
            elif not with_rec:
                obj = max(known, key=known.get)
                row['object'] = obj[0]
                row['blocker'] = 'no_record'
                row['detail'] = {'objects': sorted({k[0] for k in known})[:4]}
            else:
                hdr = self.named('rec:ObjectNodeHeader*')
                with_rec = collections.Counter({((k[0], hdr, k[2] + HEADER_SIZE) if hdr and -HEADER_SIZE <= k[2] < 0
                                                 else k): v for k, v in with_rec.items()})
                recs = {(k[1], k[2]) for k in with_rec}
                if len({k[1] for k in with_rec}) > 1 or len(recs) > 1:
                    row['blocker'] = 'two_objects'
                    row['object'] = ','.join(sorted({k[0] for k in with_rec}))[:200]
                    row['record'] = ','.join(sorted({'%s@%d' % (short(r), s) for r, s in recs}))[:200]
                    row['detail'] = {'records': sorted('%s@%d' % (short(r), s) for r, s in recs)}
                else:
                    (obj, rid, shift), = [max(with_rec, key=with_rec.get)]
                    hdr = self.named('rec:ObjectNodeHeader*')
                    if shift < 0 and hdr and -HEADER_SIZE <= shift:
                        rid, shift = hdr, shift + HEADER_SIZE
                    row['object'], row['record'] = obj, short(rid)
                    writes_only = used[ident] - read[ident]
                    if nobase[ident]:
                        writes_only.clear()
                    issues = compare(lay, self.layouts[rid], shift, used.get(ident), writes_only)
                    bad = [i for i in issues if i[0] == 'type_disagrees' and i[1]['sub'] != 'sign']
                    if len(bad) >= 3:
                        row['suspect'] = True
                    row['shift'] = shift
                    order = ['beyond_record', 'missing_member', 'type_disagrees']
                    kinds_ = [i[0] for i in issues if i[0] != 'alt']
                    row['blocker'] = next((b for b in order if b in kinds_), 'ready')
                    row['issues'] = issues
                    row['detail'] = {b: [i[1] for i in issues if i[0] == b][:6] for b in order if b in kinds_}
                    if row.get('suspect'):
                        row['detail']['identity_suspect'] = len(bad)
                    alt = [i for i in issues if i[0] == 'alt']
                    if alt:
                        row['detail']['sign_view_leaf'] = [a[1]['record_member'] for a in alt][:4]
                    other = {k[0] for k in known} - {obj}
                    if other:
                        row['detail']['also'] = sorted(other)[:4]
            if any(k[0].startswith('rt_multi:') and k[1] is None for k in objs) and \
                    any(k[0].startswith('rt_multi:') and k[1] for k in objs):
                row['blocker'] = 'two_objects'
                row['detail']['runtime_unnamed'] = sorted(k[0] for k in objs if k[0].startswith('rt_multi:'))[:2]
            ev = {}
            for k in objs:
                o = k[0][len('caller:'):] if k[0].startswith('caller:') else k[0]
                if o in self.cite:
                    ev[o.split(':', 1)[0]] = self.cite[o]
            if ev:
                row['detail']['evidence'] = ev
                row['evidence'] = sorted(ev)
            rows.append(row)
        return rows


def unblockers(rows):
    """Missing members, disagreeing members and missing records, ranked by the casts of the views for which the
    item is the ONLY blocker (sole); `contributes` counts the casts of every view it appears in."""
    table = collections.defaultdict(lambda: [0, 0, 0, set()])
    for r in rows:
        if r.get('suspect'):
            continue
        keys = set()
        for b, d in r.get('issues', ()):
            if b == 'missing_member':
                keys.add(('missing_member', r['record'], '0x%X' % d['off'], '%s%d' % (d['cls'], d['w'])))
            elif b == 'type_disagrees':
                keys.add(('type_disagrees', r['record'], d['record_member'], d['record'], d['view'], d['sub']))
        if r['blocker'] == 'no_record':
            keys.add(('no_record', r['object']))
        for k in keys:
            t = table[k]
            t[0] += 1
            t[2] += r['casts']
            t[3].add(r['view'])
            if len(keys) == 1:
                t[1] += r['casts']
    out = []
    for k, (n, sole, contrib, vs) in table.items():
        out.append({'class': k[0], 'key': '|'.join(str(x) for x in k[1:]), 'views': n, 'casts': sole,
                    'contributes': contrib, 'view_names': ','.join(sorted(vs)[:8])})
    out.sort(key=lambda x: (-x['casts'], -x['contributes'], x['class'], x['key']))
    return out


def load_view_casts(path, prefixes, names, include_operands=False):
    """Count source cast sites once per view, including casts away from it when requested."""
    casts = collections.Counter()
    with gzip.open(path, 'rt') as stream:
        for row in csv.DictReader(stream, delimiter='\t'):
            if row['state'] != 'NOT' or not row['file'].startswith(tuple(prefixes)):
                continue
            target = (row.get('target') or '').replace('*', '').strip()
            if not include_operands:
                if target:
                    casts[target] += 1
                continue
            if not row['class'].startswith(VIEW_CAST_CLASSES):
                continue
            operand = (row.get('operand_type') or '').replace('*', '').strip()
            referred_names = {re.sub(r'^(?:rec:|struct |union )', '', type_text)
                              for type_text in (target, operand)}
            for name in referred_names & names:
                casts[name] += 1
    return casts


def load_finish_line(folder, prefixes, universe=(), cast_sites=None):
    """Load the normal finish-line directory or separate inventory projections."""
    noncanon, casts, views = set(), collections.Counter(), {}
    if folder and Path(folder).is_dir():
        with gzip.open(Path(folder) / 'units.tsv.gz', 'rt') as stream:
            for row in csv.DictReader(stream, delimiter='\t'):
                if row['clause'] == 'type:record' and row['state'] == 'NOT' and row['class'] in NONCANON_CLASSES:
                    noncanon.add(row['name'])
                    if row['class'] == 'generated_view' and row['file'].startswith(tuple(prefixes)):
                        views[(row['file'], row['name'])] = row['class']
    for path in universe:
        with open(path, newline='') as stream:
            for row in csv.reader(stream, delimiter='\t'):
                if len(row) >= 7 and row[:2] == ['unit', 'type:record'] and row[3].startswith(tuple(prefixes)):
                    views[(row[3], row[6])] = row[2]
                    noncanon.add(row[6])
    if cast_sites:
        casts = load_view_casts(cast_sites, prefixes, {name for _, name in views}, include_operands=True)
    elif folder and Path(folder).is_dir():
        casts = load_view_casts(Path(folder) / 'cast_sites.tsv.gz', prefixes, set())
    return noncanon, casts, views

def cmd_classify(args):
    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    noncanon, fl_casts, fl_views = load_finish_line(args.finish_line, args.views, args.universe, args.casts)
    runtime = Runtime(args.runtime) if args.runtime else None
    rows = Census(args.facts or out, args.views, args.root, noncanon, fl_casts, runtime, args.roots).run()
    seen = {(r['header'], r['view']) for r in rows}
    seen_names = {r['view'] for r in rows}
    for (f, name), cls in sorted(fl_views.items()):
        if (f, name) in seen or name in seen_names:
            continue
        present = (Path(args.root) / f).exists() and re.search(r'\b%s\b' % re.escape(name),
                                                                (Path(args.root) / f).read_text(errors='replace'))
        rows.append({'view': name, 'ident': '%s:%s' % (f, name), 'header': f, 'users': [],
                     'casts': fl_casts.get(name, 0), 'scanned_casts': 0, 'object': '', 'record': '',
                     'blocker': 'not_scanned' if present else 'gone',
                     'detail': {'class': cls, 'why': 'defined, no scanned TU lays it out' if present
                                else 'no longer defined in this tree'}})
    with open(out / 'view_blockers.tsv', 'w') as fh:
        fh.write('view\theader\tusers\tcasts\tscanned_casts\tobject\trecord\tblocker\tdetail\tevidence\n')
        for r in sorted(rows, key=lambda r: (r['blocker'], -r['casts'], r['header'] or '', r['view'])):
            fh.write('\t'.join([r['view'], r['header'] or '', str(len(r['users'])), str(r['casts']),
                                str(r.get('scanned_casts', 0)), r['object'],
                                r['record'], r['blocker'], json.dumps(r['detail'], sort_keys=True),
                                ','.join(r.get('evidence') or ['static'])]) + '\n')
    summ = collections.OrderedDict()
    for r in rows:
        s = summ.setdefault(r['blocker'], [0, 0])
        s[0] += 1
        s[1] += r['casts']
    with open(out / 'blocker_summary.tsv', 'w') as fh:
        fh.write('blocker\tviews\tcasts\n')
        for b, (n, c) in sorted(summ.items(), key=lambda x: -x[1][1]):
            fh.write('%s\t%d\t%d\n' % (b, n, c))
    ub = unblockers(rows)
    with open(out / 'unblockers.tsv', 'w') as fh:
        fh.write('class\tkey\tviews\tsole_casts\tcontributes\tview_names\n')
        for u in ub:
            fh.write('%s\t%s\t%d\t%d\t%d\t%s\n' % (u['class'], u['key'], u['views'], u['casts'], u['contributes'],
                                                  u['view_names']))
    (out / 'classify.json').write_text(json.dumps([{k: (sorted(v) if isinstance(v, set) else v)
                                                    for k, v in r.items()} for r in rows]) + '\n')
    print(json.dumps({'views': len(rows), 'by_blocker': {b: v for b, v in summ.items()}}))
    return 0


# ------------------------------------------------------------------------------------------------- prune

def typedef_block(lines, name):
    """(first, last) line indexes of the one typedef that defines name, or None."""
    close = re.compile(r'^\s*}\s*%s\s*;' % re.escape(name))
    one = re.compile(r'^\s*typedef\s+(?:struct|union)\b[^;]*}\s*%s\s*;' % re.escape(name))
    hits = [i for i, l in enumerate(lines) if close.match(l) or one.match(l)]
    if len(hits) != 1:
        return None
    end = hits[0]
    if one.match(lines[end]):
        return end, end
    depth = 0
    for i in range(end, -1, -1):
        depth += lines[i].count('}') - lines[i].count('{')
        if depth == 0:
            return (i, end) if re.match(r'^\s*typedef\s+(?:struct|union)\b', lines[i]) else None
    return None


def prune(root, names, prefixes, apply=False):
    """Delete the typedefs of views no source or header names outside their own definition.

    A name qualifies when every word occurrence in src/ and include/ lies inside its one typedef block in a file
    under prefixes.  Returns (deleted [(name, file)], kept [(name, reason)])."""
    root = Path(root)
    names = sorted(set(names))
    if not names:
        return [], []
    word = re.compile(r'\b(%s)\b' % '|'.join(re.escape(n) for n in names))
    occ = collections.defaultdict(list)
    texts = {}
    for top in ('src', 'include'):
        for p in sorted((root / top).rglob('*')):
            if p.suffix not in ('.c', '.h', '.inc') or not p.is_file():
                continue
            text = p.read_text(errors='replace')
            if not word.search(text):
                continue
            rel = str(p.relative_to(root))
            texts[rel] = text
            for i, line in enumerate(text.splitlines()):
                for m in word.finditer(line):
                    occ[m.group(1)].append((rel, i))
    deleted, kept, edits = [], [], collections.defaultdict(list)
    for n in names:
        files = {f for f, _ in occ.get(n, ())}
        if len(files) != 1:
            kept.append((n, 'named in %d files' % len(files)))
            continue
        f = files.pop()
        if not f.startswith(tuple(prefixes)):
            kept.append((n, 'outside scope'))
            continue
        lines = texts[f].splitlines()
        blk = typedef_block(lines, n)
        if blk is None or any(not (blk[0] <= i <= blk[1]) for _, i in occ[n]):
            kept.append((n, 'used outside its typedef'))
            continue
        edits[f].append(blk)
        deleted.append((n, f))
    if apply:
        for f, blocks in edits.items():
            lines = texts[f].splitlines(keepends=True)
            drop = set()
            for a, b in blocks:
                drop.update(range(a, b + 1))
                if b + 1 < len(lines) and not lines[b + 1].strip() and (a == 0 or not lines[a - 1].strip()):
                    drop.add(b + 1)
            (root / f).write_text(''.join(l for i, l in enumerate(lines) if i not in drop))
    return deleted, kept


def cmd_prune(args):
    names = [l.strip() for l in Path(args.names).read_text().splitlines() if l.strip() and not l.startswith('#')]
    deleted, kept = prune(args.root, names, args.views, args.apply)
    for n, f in deleted:
        print('delete\t%s\t%s' % (n, f))
    for n, why in kept:
        print('keep\t%s\t%s' % (n, why))
    print(json.dumps({'deleted': len(deleted), 'kept': len(kept), 'applied': bool(args.apply)}))
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('cmd', choices=['extract', 'classify', 'prune'])
    ap.add_argument('--root', default=str(ROOT))
    ap.add_argument('--out', help='census folder (extract, classify)')
    ap.add_argument('--scope', nargs='*')
    ap.add_argument('--facts', help='classify: separate directory produced by extract')
    ap.add_argument('--universe', nargs='+', default=(), help='classify: standalone view inventory TSVs')
    ap.add_argument('--casts', help='classify: standalone compressed cast-site TSV')
    ap.add_argument('--views', nargs='*', default=['src/dungeon', 'include/dungeon', 'include/modules/dungeon_'])
    ap.add_argument('--workers', type=int, default=4)
    ap.add_argument('--names', help='prune: file with one view name per line (e.g. the unused rows of view_blockers.tsv)')
    ap.add_argument('--apply', action='store_true', help='prune: delete the qualifying typedefs')
    ap.add_argument('--runtime', nargs='*', default=[],
                    help='classify: runtime lookup index files (sqlite, read-only) for the runtime identity root')
    ap.add_argument('--roots', nargs='*', default=list(ROOTS), choices=list(ROOTS),
                    help='classify: identity roots beyond the static ones (default: all)')
    ap.add_argument('--finish-line', default=FINISH_LINE,
                    help='finish-line folder (units.tsv.gz, cast_sites.tsv.gz): non-canonical record classes, the '
                         'pointer-cast count per view and the views a scan must account for')
    args = ap.parse_args(argv)
    if args.cmd == 'extract':
        return cmd_extract(args)
    if args.cmd == 'prune':
        return cmd_prune(args)
    return cmd_classify(args)


if __name__ == '__main__':
    sys.exit(main())
