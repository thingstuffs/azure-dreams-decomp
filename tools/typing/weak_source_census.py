#!/usr/bin/env python3
"""Where the weak type of a weak local or weak parameter comes from (read-only census).

    weak_source_census.py --codemap DB --sites cast_sites.tsv.gz [--classes weak_local,weak_parameter]
                          [--root ROOT] --out SITES.tsv --rank RANK.tsv [--top 50]

Input: the counted pointer casts of the chosen finish-line classes (`--sites`, columns file, function, line,
class, target, operand_type, base_decl) joined to the code map's cast rows (variable name = base_expr) and its
type-flow facts (flow_tu: the graph of tools/typing/type_flow.py, nodes L:/P:/R:/F:/G:, edges dst <- src).

For each cast the variable's value is walked back to the place its weak type comes from:

  weak_return       the value is the result of function F declared weak (void *, byte or scalar pointer,
                    integer, generated view)
  allocator_result  the same, F an allocator (its name allocates or reserves storage)
  untyped_member    member M of record R declared weak (R may be a generated view)
  table_or_global   global or table G declared weak (or the address of a weak global element)
  callers_holder    a parameter whose callers hold the value weakly; walked one step further into the
                    callers (the row names the caller's holder when that step finds no other source)
  address_arithmetic the value is an address sum (`p + K`, an integer chain, a non-constant offset)
  typed_source      the value arrives typed (typed return, member, global or caller argument): the variable
                    itself is the only weak link
  callback_slot     a parameter of a function reached only through a slot or table (its slot type decides)
  no_source         nothing in the graph or the text reaches the variable

A local's reaching value is its latest assignment at or before the cast line in that function (self-updates
`p += K` skipped); a parameter's is every caller argument (no reassignment before the cast).  A parameter
whose callers disagree takes the most common source; the others are listed in `split`.
The rank table groups casts by (kind, source) with the cast types they agree on (or the two they split
between); kinds typed_source, address_arithmetic and no_source are ranked too but are not upstream sources.
"""
from __future__ import annotations

import argparse
import collections
import csv
import gzip
import json
from pathlib import Path
import re
import sqlite3
import sys

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE)]

GENERATED = re.compile(r'(?:^|_)S_(?:func_)?[0-9A-Fa-f]{6,8}|^Rec_|^Row_|^R\d+_|^Func[0-9A-Fa-f]{8}|^FuncArg\d*$|'
                       r'^func_[0-9A-Fa-f]{8}_|^Unk[0-9A-Fa-f]{4,}|^D_[0-9A-F]{8}|(?<!^Game)View$')
INT4 = {'int', 'unsigned int', 'long', 'unsigned long', 'u32', 's32', 'unsigned', 'signed', 'uint', 'size_t',
        'u_int', 'u_long', 'long int', 'unsigned long int', 'signed int', 'signed long'}
SCALARS = INT4 | {'void', 'char', 'signed char', 'unsigned char', 'short', 'unsigned short', 'u8', 's8', 'u16',
                  's16', 'u_char', 'u_short', 'long long', 'unsigned long long', 'u64', 's64'}
ALLOCATOR = re.compile(r'alloc|reserve|_pool_take|take_free|get_free|new_node|acquire')
UPSTREAM = ('weak_return', 'allocator_result', 'untyped_member', 'table_or_global', 'callers_holder', 'callback_slot')
RANK_COLUMNS = ['source_kind', 'source_name', 'casts', 'variables', 'files', 'declared_type', 'cast_types_agree',
                'casts_per_variable', 'upstream']
COLUMNS = ['file', 'function', 'line', 'class', 'variable', 'node', 'cast_type', 'source_kind', 'source_name',
           'source_type', 'via', 'split']


def strip_type(t):
    t = re.sub(r'\b(?:const|volatile|register|struct|union|enum)\b', '', t or '')
    return re.sub(r'\s+', ' ', t).strip()


def weak_type(t):
    """True for void *, byte or scalar pointers, integers and generated views (the census's weak bases)."""
    t = strip_type(t)
    if not t or '(*' in t:
        return False
    core = t.replace('*', '').replace('[', ' [').split(' [')[0].strip()
    if core in SCALARS:
        # a pointer to any scalar is weak; of the integers only a 4-byte one can hold an address
        return '*' in t or '[' in t or core in INT4
    return bool(GENERATED.search(core))


def core_type(t):
    t = strip_type(t)
    return t.replace(' *', '*')


class Graph:
    """The flow facts of every TU, keyed like type_flow_solve (file-aware function keys)."""

    def __init__(self, units):
        from type_flow_keys import FunctionKeys
        keys = FunctionKeys(units)
        self.functions = {}
        self.by_name = collections.defaultdict(list)
        self.into = collections.defaultdict(list)      # dst node -> edges
        self.installed = {}                            # FN:<key> -> slot or table it is stored into
        self.decl = {}
        for unit in units:
            d = keys.rewrite(unit)
            for f in d['functions']:
                self.functions.setdefault(f['key'], f)
                self.by_name[(f['name'], f['file'])].append(f['key'])
            for n, c in d.get('decl_types', {}).items():
                if c and n not in self.decl:
                    self.decl[n] = max(c.items(), key=lambda kv: kv[1])[0]
            seen = set()
            for e in d['edges']:
                k = (e['k'], e['dst'], e.get('src'), e['file'], e['line'], e.get('off'))
                if k in seen:
                    continue
                seen.add(k)
                self.into[e['dst']].append(e)
                if (e.get('src') or '').startswith('FN:'):
                    slot = re.sub(r'^[A-Z&]+:', '', e['dst'].lstrip('&')).rstrip('[]*')
                    if e['dst'].startswith(('P:', 'L:')):
                        slot = e['dst']          # passed to an installer or held in a local
                    self.installed.setdefault(e['src'][3:], slot)
        self.locals = collections.defaultdict(list)    # (fnkey, var) -> local nodes
        for n in self.decl:
            m = re.match(r'^L:(.+):([A-Za-z_]\w*)@(\d+)$', n)
            if m:
                self.locals[(m.group(1), m.group(2))].append((int(m.group(3)), n))

    def fnkey(self, name, file):
        ks = self.by_name.get((name, file))
        if ks:
            return ks[0]
        return name

    def node_for(self, fnkey, var, kind, line):
        if kind == 'param':
            f = self.functions.get(fnkey)
            if f:
                for i, p in enumerate(f.get('params', [])):
                    if p.get('name') == var:
                        return 'P:%s#%d' % (fnkey, i)
        cands = sorted(self.locals.get((fnkey, var), []))
        before = [n for ln, n in cands if ln <= line]
        if before:
            return before[-1]
        return cands[0][1] if cands else None


def reaching(graph, node, line, fn_file):
    """Edges that set `node` last at or before `line` (locals) or every caller argument (parameters)."""
    edges = [e for e in graph.into.get(node, []) if e.get('src') != node]
    if node.startswith('L:'):
        prior = [e for e in edges if e['line'] <= line and e['k'] in ('init', 'assign')]
        if prior:
            last = max(e['line'] for e in prior)
            return [e for e in prior if e['line'] == last]
        return []        # a later assignment does not reach the cast: leave it to the text fallback
    own = [e for e in edges if e['k'] in ('init', 'assign') and e['line'] <= line and e['file'] == fn_file]
    if own:
        last = max(e['line'] for e in own)
        return [e for e in own if e['line'] == last]
    return [e for e in edges if e['k'] == 'arg']


def classify_edge(graph, e, depth, text_of):
    """(kind, name, type, via) for one reaching edge."""
    src, st = e.get('src'), e.get('st', '')
    if e.get('null'):
        return None
    if not src:
        return ('address_arithmetic' if e.get('off') else 'no_source', '', st, '')
    if e.get('off') not in (0, None):
        return ('address_arithmetic', src, st, 'offset %s' % e.get('off'))
    if src.startswith('R:'):
        fn = src[2:]
        if not weak_type(st):
            return ('typed_source', src, st, '')
        name = graph.functions.get(fn, {}).get('name', fn.split('@')[0])
        return ('allocator_result' if ALLOCATOR.search(name) else 'weak_return', name, st, '')
    if src.startswith('F:'):
        return ('untyped_member' if weak_type(st) else 'typed_source', src[2:], st, '')
    if src.startswith('&F:'):
        # the address of a member array (`rec->table` decays): the member's element type is the source
        return ('untyped_member' if weak_type(st) else 'typed_source', src[3:].rstrip('[]*'), st, '')
    if src.startswith(('G:', '&')):
        if src.startswith('&L:') or not weak_type(st):
            return ('typed_source', src, st, '')
        return ('table_or_global', src.lstrip('&').split(':', 1)[-1].rstrip('[]*'), st, '')
    if src.startswith(('L:', 'P:')):
        if not weak_type(st):
            return ('typed_source', src, st, '')
        if depth <= 0:
            return ('callers_holder' if e['k'] == 'arg' else 'no_source', src, st, '')
        fn_file = e['file']
        sub = source_of(graph, src, e['line'], fn_file, depth - 1, text_of)
        if sub is None:
            return ('callers_holder' if e['k'] == 'arg' else 'no_source', src, st, '')
        kind, name, typ, via, _split = sub
        via = src + ((' <- ' + via) if via else '')
        if e['k'] == 'arg' and kind in ('no_source', 'typed_source'):
            return ('callers_holder', src, st, via)
        return (kind, name, typ, via)
    if src.startswith('FN:'):
        return ('typed_source', src, st, '')
    return ('no_source', src, st, '')


def source_of(graph, node, line, fn_file, depth, text_of):
    """(kind, name, type, via, split) of the value `node` holds at `line`, or None."""
    edges = reaching(graph, node, line, fn_file)
    if not edges:
        if node.startswith('P:'):
            fn = node[2:].rsplit('#', 1)[0]
            if fn in graph.installed:
                return ('callback_slot', graph.installed[fn], '', 'installed: ' + fn.split('@')[0], '')
            return ('no_source', '', '', 'no caller in C (called by address: ask the runtime lookup)', '')
        txt = text_of(node, line) if text_of else ''
        if txt and re.search(r'[-+]\s*[\w(]|\+=|-=', txt):
            return ('address_arithmetic', '', '', txt.strip()[:80], '')
        return ('no_source', '', '', txt.strip()[:80] if txt else '', '')
    got = collections.Counter()
    first = {}
    for e in edges:
        c = classify_edge(graph, e, depth, text_of)
        if c is None:
            continue
        key = (c[0], c[1])
        got[key] += 1
        first.setdefault(key, c)
    if not got:
        return ('no_source', '', '', 'constant only', '')
    # an upstream weak source outranks typed or unknown callers of the same parameter
    order = sorted(got, key=lambda k: (k[0] not in UPSTREAM, -got[k], k))
    best = first[order[0]]
    split = ';'.join('%s:%s=%d' % (k[0], k[1], got[k]) for k in order[1:])
    return best + (split,)


def make_text_of(root, graph):
    cache = {}

    def text_of(node, line):
        """The latest assignment line of a local before `line` in its file (graph-blind fallback)."""
        m = re.match(r'^L:(.+):([A-Za-z_]\w*)@(\d+)$', node)
        if not m or root is None:
            return ''
        fn = graph.functions.get(m.group(1))
        if not fn:
            return ''
        path = root / fn['file']
        if path not in cache:
            try:
                cache[path] = path.read_text(errors='replace').splitlines()
            except OSError:
                cache[path] = []
        lines = cache[path]
        var = re.escape(m.group(2))
        pat = re.compile(r'(?<![\w.>])%s\s*(?:=(?!=)|\+=|-=)' % var)
        for ln in range(min(line, len(lines)), int(m.group(3)) - 1, -1):
            if pat.search(lines[ln - 1]):
                return lines[ln - 1]
        return ''
    return text_of


def load_units(db_path):
    db = sqlite3.connect('file:%s?mode=ro' % db_path, uri=True)
    units = []
    for (blob,) in db.execute('SELECT blob FROM flow_tu'):
        if blob:
            units.append(json.loads(gzip.decompress(blob)))
    rows = collections.defaultdict(list)
    for (row,) in db.execute('SELECT row FROM cast_site'):
        r = json.loads(row)
        if r.get('macro'):
            continue
        rows[(r['file'], int(r.get('line') or 0))].append(r)
    return units, rows


def read_sites(path, classes):
    opener = gzip.open if str(path).endswith('.gz') else open
    with opener(path, 'rt') as fh:
        return [r for r in csv.DictReader(fh, delimiter='\t') if r.get('class') in classes]


def match_row(cands, site, used):
    for strict in (True, False):
        for i, r in enumerate(cands):
            if (id(r), i) in used:
                continue
            if r.get('target') == site.get('target') and (not strict or r.get('operand_type') == site.get('operand_type')):
                used.add((id(r), i))
                return r
    return None


def census(graph, sites, cast_rows, text_of, depth=2):
    out = []
    used = set()
    for s in sites:
        line = int(s['line'])
        r = match_row(cast_rows.get((s['file'], line), []), s, used)
        var = (r or {}).get('base_expr', '') or ''
        kind = (s.get('base_decl') or (r or {}).get('base_decl') or '').split(':')[0]
        fk = graph.fnkey(s['function'], s['file'])
        node = graph.node_for(fk, var, kind, line) if re.match(r'^[A-Za-z_]\w*$', var) else None
        row = {'file': s['file'], 'function': s['function'], 'line': line, 'class': s['class'], 'variable': var,
               'node': node or '', 'cast_type': core_type(s.get('target', ''))}
        if node is None:
            row.update(source_kind='no_source', source_name='', source_type='', via='variable not in graph', split='')
        else:
            res = source_of(graph, node, line, s['file'], depth, text_of) or ('no_source', '', '', '', '')
            row.update(zip(('source_kind', 'source_name', 'source_type', 'via', 'split'), res))
        out.append(row)
    return out


def rank(rows):
    groups = collections.OrderedDict()
    for r in rows:
        k = (r['source_kind'], r['source_name'])
        g = groups.setdefault(k, {'casts': 0, 'types': collections.Counter(), 'vars': set(), 'files': set(),
                                  'stype': collections.Counter()})
        g['casts'] += 1
        if r['cast_type'] not in ('u8*', 's8*', 'char*', 'void*', 'unsigned char*'):
            g['types'][r['cast_type']] += 1
        g['vars'].add((r['file'], r['function'], r['variable']))
        g['files'].add(r['file'])
        if r['source_type']:
            g['stype'][core_type(r['source_type'])] += 1
    out = []
    for (kind, name), g in groups.items():
        top = g['types'].most_common(2)
        if not top:
            agree = 'byte or void only'
        elif len(top) == 1 or top[0][1] >= 0.8 * sum(g['types'].values()):
            agree = '%s (%d of %d)' % (top[0][0], top[0][1], sum(g['types'].values()))
        else:
            agree = 'split %s %d / %s %d' % (top[0][0], top[0][1], top[1][0], top[1][1])
        out.append({'source_kind': kind, 'source_name': name, 'casts': g['casts'], 'variables': len(g['vars']),
                    'files': len(g['files']), 'declared_type': (g['stype'].most_common(1) or [('', 0)])[0][0],
                    'cast_types_agree': agree, 'casts_per_variable': '%.1f' % (g['casts'] / max(len(g['vars']), 1)),
                    'upstream': 'yes' if kind in UPSTREAM else 'no'})
    out.sort(key=lambda r: (r['source_name'] == '' or r['upstream'] == 'no', -r['casts'], r['source_kind'],
                            r['source_name']))
    return out


def write_tsv(path, rows, cols):
    with open(path, 'w', newline='') as fh:
        w = csv.DictWriter(fh, cols, delimiter='\t', lineterminator='\n', extrasaction='ignore')
        w.writeheader()
        w.writerows(rows)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--codemap', required=True)
    ap.add_argument('--sites', required=True)
    ap.add_argument('--classes', default='weak_local,weak_parameter')
    ap.add_argument('--root', default=None, help='tree the code map was built from (text fallback)')
    ap.add_argument('--out', required=True)
    ap.add_argument('--rank', required=True)
    ap.add_argument('--top', type=int, default=50)
    ap.add_argument('--depth', type=int, default=2)
    a = ap.parse_args(argv)
    sites = read_sites(a.sites, set(a.classes.split(',')))
    units, cast_rows = load_units(a.codemap)
    graph = Graph(units)
    rows = census(graph, sites, cast_rows, make_text_of(Path(a.root) if a.root else None, graph), a.depth)
    write_tsv(a.out, rows, COLUMNS)
    ranked = rank(rows)
    write_tsv(a.rank, ranked, RANK_COLUMNS)
    total = len(rows)
    kinds = collections.Counter(r['source_kind'] for r in rows)
    up = [r for r in ranked if r['upstream'] == 'yes' and r['source_name']]
    top = sum(r['casts'] for r in up[:a.top])
    print('casts %d' % total)
    for k, n in kinds.most_common():
        print('  %-20s %5d' % (k, n))
    print('upstream sources %d; top %d cover %d casts (%.1f%%)' % (len(up), a.top, top, 100.0 * top / max(total, 1)))
    return 0


if __name__ == '__main__':
    sys.exit(main())
