#!/usr/bin/env python3
"""A literal address cast to a pointer becomes the named object that lives there: census and compile trial.

    fixed_address_retire.py census --units-tsv FILE --package NAME ... --out DIR
    fixed_address_retire.py apply  --units-tsv FILE --package NAME ... --out DIR [--jobs 4] [--port PORT | --no-native]
    fixed_address_retire.py census|apply --file F ... --out DIR        (every function of the files)

A *site* is an explicit `(T *)A` with A an integer literal outside any macro, in a listed function (re-derived
from the clang AST of the file as it stands).  Classes:

  hardware_register  A in the PS1 I/O window (0x1F000000-0x1F7FFFFF, 0x1F801000-0x1F802FFF) or above
                     0xA0000000: left as written.
  scratch_area       A in the 1 KB scratchpad (0x1F800000-0x1F8003FF) without an accessor of type T at A.
  inside_record      A inside the resident game state block (GAME_STATE, include/shared/game_state.h) at a
                     member of type T (or an array of T: its first element), or A at the base of an existing
                     scratch accessor macro whose type is T: respelled `&GAME_STATE->member` /
                     the accessor.  The cast moves into the header accessor: counted MOVED, not removed.
  named_same_type    a name the tree already gives address A (config/names.tsv new names, or the D_<A>
                     spelling) is declared in a header the unit includes with type T or T[]: `&name` / `name`.
  named_other_type   such a name exists, of another type (listed with both types), or the address is in the
                     resident game state block in a unit that does not include shared/game_state.h.
  named_not_included the address has a name declared elsewhere in the tree (an extern in a header or a
                     source file) that this unit does not see, or only a config/names.tsv name.
  record_offset      the address is inside a named record but starts pointer arithmetic, an index, a
                     byte cursor (stored into a variable) or is converted back to an integer: an offset into
                     the block or its address as a number, not the member there.
  no_name            nothing named at A anywhere in the tree (a list for the declaration-homes work; no name
                     is invented here).

apply rewrites only inside_record and named_same_type sites, compiles every unit against its cached baseline
(sign_pun_retire.Compiler), keeps a file's set only when every unit's code is identical (a site whose
compiled code differs is reported `object_differs`), the counted casts do not rise in any function, and the
host build gains no warning; a failing set is retried one site at a time.

Outputs under --out: sites.tsv (one row per site: class, address, type, name, its type, verdict) and
summary.json.
"""
from __future__ import annotations

import argparse
import csv
import json
import os
from pathlib import Path
import re
import sys

HERE = Path(__file__).resolve().parent
TOOLS = HERE.parent
sys.path[:0] = [str(TOOLS), str(HERE), str(TOOLS / 'lint')]

import cast_ast as A  # noqa: E402

GAME_STATE_BASE = 0x80010000
GAME_STATE_CLEARED = 0x5C84      # the block's cleared size (include/shared/game_state.h)
SCRATCH = (0x1F800000, 0x1F800400)
DECLARED_NAMES = {}
ACCESSOR = re.compile(r'^\s*#\s*define\s+([A-Z_][A-Z0-9_]*)\s+\(\(\s*([A-Za-z_]\w*)\s*\*\s*\)\s*(0x[0-9A-Fa-f]+)\s*\)\s*$')


def qt(e):
    return ((e or {}).get('type') or {}).get('qualType', '')


def hardware(a):
    return 0x1F000000 <= a < SCRATCH[0] or 0x1F801000 <= a < 0x1F803000 or a >= 0xA0000000


def load_names(root):
    """{address: [names]} from config/names.tsv (new names of data rows)."""
    out = {}
    with open(Path(root) / 'config/names.tsv', newline='') as f:
        for line in f:
            if line.startswith('#'):
                continue
            parts = line.rstrip('\n').split('\t')
            if len(parts) < 3 or not parts[0].startswith('0x'):
                continue
            try:
                a = int(parts[0], 16)
            except ValueError:
                continue
            if parts[1].startswith('D_'):
                out.setdefault(a, []).append(parts[2])
    return out


DECLARED = re.compile(r'^\s*extern\s+([^;()=]*?)\b(\w+)\s*(\[[^\]]*\])?\s*;', re.M)


def load_declared(root, names):
    """{name: (type spelling, file)} of every file-scope extern in include/ and src/ whose name is a name the
    tree gives an address (config/names.tsv) or an address spelling D_<A>: names known tree-wide."""
    wanted = {n for ns in names.values() for n in ns}
    out = {}
    for top in ('include', 'src'):
        for path in sorted((Path(root) / top).rglob('*.[ch]')):
            text = path.read_text(errors='replace')
            if 'extern' not in text:
                continue
            for m in DECLARED.finditer(text):
                name = m.group(2)
                if name in wanted or re.fullmatch(r'D_[0-9A-F]{8}', name):
                    out.setdefault(name, ((m.group(1) + (m.group(3) or '')).strip(), str(path.relative_to(root))))
    return out


def load_accessors(root):
    """{(address, type name): (macro, header)} for header accessor macros `#define X ((T *)0xADDR)`."""
    out = {}
    for path in sorted((Path(root) / 'include').rglob('*.h')):
        text = path.read_text(errors='replace')
        if '#define' not in text or '0x1F8' not in text.upper().replace('0X1F8', '0x1F8'):
            continue
        for line in text.splitlines():
            m = ACCESSOR.match(line)
            if m:
                out.setdefault((int(m.group(3), 16), m.group(2)), (m.group(1), str(path.relative_to(root))))
    return out


class Site:
    def __init__(self, rel, func, cast, addr, ptype, offset):
        self.rel, self.func, self.cast, self.addr, self.ptype, self.offset = rel, func, cast, addr, ptype, offset
        self.cls = self.name = self.name_type = self.replacement = ''
        self.array = False
        self.verdict = ''
        self.edit = None


def externs_of(unit):
    """{name: type spelling} of file-scope declarations the unit sees."""
    out = {}
    for d in unit.tree.get('inner', []):
        if d.get('kind') == 'VarDecl' and d.get('name'):
            out.setdefault(d['name'], qt(d))
    return out


def game_state_member(unit, off, ptype):
    """`member path` of GameState at `off` whose type is ptype (or an array of ptype: '[0]' path)."""
    key = unit.T.record('GameState')
    if not key:
        return None
    want = unit.canon(ptype)
    for path, t, _ in unit.leaves_at(key, off):
        if unit.canon(t) == want:
            return 'GAME_STATE->' + path, False
        m = A.ARRAY.match(t.strip())
        if m and unit.canon(m.group(1)) == want:
            return 'GAME_STATE->' + path, True
    return None


def classify(unit, site, names, accessors, externs, gs_size):
    a = site.addr
    if hardware(a):
        site.cls = 'hardware_register'
        return
    if SCRATCH[0] <= a < SCRATCH[1]:
        for (addr, tname), (macro, path) in accessors.items():
            if addr == a and unit.canon(tname) == unit.canon(site.ptype):
                site.cls, site.name, site.replacement = 'inside_record', macro, '*' + macro
                return
        site.cls = 'scratch_area'
        return
    if gs_size and GAME_STATE_BASE <= a < GAME_STATE_BASE + gs_size:
        rep = game_state_member(unit, a - GAME_STATE_BASE, site.ptype)
        if rep:
            site.cls, site.name = 'inside_record', 'GAME_STATE'
            site.replacement, site.array = rep
        else:
            site.cls, site.name = 'named_other_type', 'GAME_STATE+0x%X' % (a - GAME_STATE_BASE)
        return
    if not gs_size and GAME_STATE_BASE <= a < GAME_STATE_BASE + GAME_STATE_CLEARED:
        site.cls, site.name = 'named_other_type', 'GAME_STATE (shared/game_state.h not included)'
        return
    cands = list(names.get(a, [])) + ['D_%08X' % a]
    for n in cands:
        if n in externs:
            t = externs[n]
            site.name, site.name_type = n, t
            want = unit.canon(site.ptype)
            m = A.ARRAY.match(t.strip())
            if unit.canon(t) == want:
                site.cls, site.replacement = 'named_same_type', n
            elif m and unit.canon(m.group(1)) == want:
                site.cls, site.replacement, site.array = 'named_same_type', n, True
            else:
                site.cls = 'named_other_type'
            return
    for n in cands:
        if n in DECLARED_NAMES:
            t, where = DECLARED_NAMES[n]
            site.cls, site.name, site.name_type = 'named_not_included', '%s (%s)' % (n, where), t
            return
    if names.get(a):
        site.cls, site.name = 'named_not_included', names[a][0] + ' (config/names.tsv; no declaration)'
        return
    site.cls = 'no_name'


def census_file(root, rel, functions, names, accessors):
    unit, err = A.clang_unit(root, rel)
    if unit is None:
        return None, [], 'clang: ' + (err or '')
    text = unit.text(rel)
    externs = externs_of(unit)
    gs = unit.T.record('GameState')
    gs_size = (unit.layouts.get(gs) or {}).get('size') if gs else None
    sites = []
    for f, fn in unit.functions({rel}):
        if functions and fn.get('name') not in functions:
            continue
        parents = {}
        for node, parent in A.walk(fn):
            parents[id(node)] = parent
            if node.get('kind') != 'CStyleCastExpr' or node.get('castKind') != 'IntegralToPointer':
                continue
            lit = A.strip_implicit(A.kids(node)[0])
            if not lit or lit.get('kind') != 'IntegerLiteral' or A.in_macro(node):
                continue
            t = qt(node)
            if not t.rstrip().endswith('*') or '(' in t:
                continue
            a = int(lit.get('value'), 0) & 0xFFFFFFFF
            site = Site(rel, fn.get('name'), node, a, t.rstrip()[:-1].strip(), None)
            classify(unit, site, names, accessors, externs, gs_size)
            sites.append(site)
        for site in sites:
            how = stepped(site.cast, parents) if site.replacement and site.func == fn.get('name') else ''
            if how == 'arith' or (how == 'stored' and unit.canon(site.ptype) in ('char', 'signed char', 'unsigned char')):
                # the address starts a byte or element walk over the block, it is not the member there
                site.cls, site.name, site.replacement = 'record_offset', site.name + ' (pointer arithmetic)', ''
                continue
            if site.replacement and site.func == fn.get('name'):
                site.edit = respell(site, parents, text)
                if site.edit is None:
                    site.verdict = 'in_macro'
    return unit, sites, err


def stepped(cast, parents):
    """'arith' when the cast's pointer is an operand of + or - or is subscripted (an offset into the block),
    'stored' when it initialises or is assigned to a variable (a byte cursor walks the block from there)."""
    node, p = cast, parents.get(id(cast))
    while p is not None and p.get('kind') in ('ParenExpr', 'ImplicitCastExpr'):
        node, p = p, parents.get(id(p))
    k = (p or {}).get('kind')
    if k == 'BinaryOperator' and p.get('opcode') in ('+', '-'):
        return 'arith'
    if k == 'CompoundAssignOperator':
        return 'arith'
    if k == 'ArraySubscriptExpr' and A.kids(p) and A.kids(p)[0] is node:
        idx = A.strip_implicit(A.kids(p)[1])
        return '' if idx.get('kind') == 'IntegerLiteral' and int(idx.get('value'), 0) == 0 else 'arith'
    if k == 'CStyleCastExpr' and p.get('castKind') == 'PointerToIntegral':
        return 'arith'      # the address used as a number
    if k == 'VarDecl' or (k == 'BinaryOperator' and p.get('opcode') == '='):
        return 'stored'
    return ''


def whole_operand(node, parents):
    p = parents.get(id(node))
    while p is not None and p.get('kind') == 'ImplicitCastExpr':
        node, p = p, parents.get(id(p))
    k = (p or {}).get('kind')
    kp = A.kids(p) if p else []
    if k in ('ReturnStmt', 'VarDecl'):
        return True
    if k == 'CallExpr':
        return bool(kp) and kp[0] is not node
    if k in ('BinaryOperator', 'CompoundAssignOperator') and p.get('opcode') in ('=', '+=', '-=', ','):
        return len(kp) == 2 and kp[1] is node
    return False


def respell(site, parents, text):
    """(start, end, text) that names the object instead of its address; None inside a macro."""
    lv = site.replacement
    target = site.cast
    p = parents.get(id(target))
    while p is not None and p.get('kind') == 'ParenExpr':
        target, p = p, parents.get(id(p))
    r = A.node_range(target, text)
    if r is None:
        return None
    elem = lv + '[0]' if site.array else lv
    if lv.startswith('*'):               # a scratch accessor macro is already the pointer
        if p is not None and p.get('kind') == 'MemberExpr' and p.get('isArrow'):
            return (r[0], r[1], lv[1:])
        return (r[0], r[1], lv[1:])
    if p is not None and p.get('kind') == 'MemberExpr' and p.get('isArrow') and A.kids(p)[0] is target:
        rm = A.node_range(p, text)
        if rm is None:
            return None
        return (r[0], rm[1], '%s.%s' % (elem, p.get('name')))
    if p is not None and p.get('kind') == 'UnaryOperator' and p.get('opcode') == '*':
        rd = A.node_range(p, text)
        if rd is None:
            return None
        return (rd[0], rd[1], elem)
    if site.array:
        return (r[0], r[1], lv)
    if whole_operand(target, parents):
        return (r[0], r[1], '&' + lv)
    return (r[0], r[1], '(&%s)' % lv)


def debt_scopes(rel, text):
    import int_pointer_retire as I
    return I.debt_scopes(rel, text)


def trial_file(root, rel, sites, compiler, port, log):
    """Keep the largest passing set of a file's sites; {site: verdict}."""
    import int_pointer_retire as I
    import sign_pun_retire as SP
    todo = [s for s in sites if s.edit and not s.verdict]
    if not todo:
        return {}
    original = (Path(root) / rel).read_text()
    units = [rel]
    before = SP.baseline(compiler, units)
    debt_before, ipc_before = debt_scopes(rel, original)
    lint_before = None
    if port:
        import lint_closure as LC
        f, fail = LC.lint_tree(Path(root), units, port, jobs=2)
        lint_before = (LC.group_sites(f), len(fail))

    def check(ss):
        try:
            text = I.apply_edits(original, [s.edit for s in ss])
        except ValueError:
            return 'overlap', None
        if before.get(rel) is None:
            return 'baseline_compile_error', None
        if SP.compile_with(Path(root), compiler, {rel: text}, units, before):
            return 'object_differs', None
        bridge = I.bridge_removed(root, rel, text)
        if bridge:
            return 'bridge_cast:' + bridge, None
        debt, ipc = debt_scopes(rel, text)
        for key, counts in debt.items():
            was = debt_before.get(key, {})
            for cls, n in counts.items():
                if n > was.get(cls, 0):
                    return 'no_gain:%s rises in %s' % (cls, key), None
        if port:
            import lint_closure as LC
            path = Path(root) / rel
            path.write_text(text)
            try:
                f, fail = LC.lint_tree(Path(root), units, port, jobs=2)
            finally:
                path.write_text(original)
            now = LC.group_sites(f)
            rises = sorted({k[2] for k, row in now.items() if row[0] > lint_before[0].get(k, (0, 0))[0]})
            if rises or len(fail) > lint_before[1]:
                return 'warning:' + ','.join(rises or ['compile']), None
        return '', text

    verdicts = {}
    why, text = check(todo)
    if not why:
        (Path(root) / rel).write_text(text)
        return {s: 'kept' for s in todo}
    if len(todo) == 1:
        return {todo[0]: why}
    passing = []
    for s in todo:
        r, _ = check([s])
        verdicts[s] = r or 'kept'
        if not r:
            passing.append(s)
    kept = []
    for s in passing:
        r, _ = check(kept + [s])
        if r:
            verdicts[s] = 'combined:' + r
        else:
            kept.append(s)
    if kept:
        _, text = check(kept)
        (Path(root) / rel).write_text(text)
    log('%s: %d kept of %d' % (rel, len(kept), len(todo)))
    return verdicts


def main(argv=None):
    import int_pointer_retire as I
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('mode', choices=('census', 'apply'))
    ap.add_argument('--root', default='.')
    ap.add_argument('--units-tsv')
    ap.add_argument('--package', nargs='*', default=[])
    ap.add_argument('--file', nargs='*', default=[])
    ap.add_argument('--skip-file', nargs='*', default=[])
    ap.add_argument('--out', required=True)
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--port', default=os.environ.get('AZURE_PORT_TREE'))
    ap.add_argument('--no-native', action='store_true')
    args = ap.parse_args(argv)
    root = Path(args.root).resolve()
    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    scope = I.package_scope(args.units_tsv, set(args.package)) if args.units_tsv else {}
    for f in args.file:
        scope.setdefault(f, {})
    port = None if args.no_native else args.port
    if args.mode == 'apply' and port and not (Path(port) / 'tools/build.py').is_file():
        sys.exit('no native port tree at %s (use --port or --no-native)' % port)
    names = load_names(root)
    accessors = load_accessors(root)
    DECLARED_NAMES.update(load_declared(root, names))
    compiler = None
    if args.mode == 'apply':
        import sign_pun_retire as SP
        compiler = SP.Compiler(root, jobs=args.jobs)
    rows = []

    def log(msg):
        print(msg, file=sys.stderr)

    for rel in sorted(scope):
        pkg = sorted({r['package'] for rows_ in scope[rel].values() for r in rows_}) or ['-']
        unit, sites, err = census_file(root, rel, set(scope[rel]) or None, names, accessors)
        if unit is None:
            rows.append(dict(package=pkg[0], file=rel, function='', address='', type='', cls='clang_failed',
                             name='', name_type='', replacement='', verdict=err))
            continue
        verdicts = {}
        if rel in args.skip_file:
            for s in sites:
                s.verdict = s.verdict or 'claimed'
        if args.mode == 'apply':
            verdicts = trial_file(root, rel, [s for s in sites if s.cls in ('inside_record', 'named_same_type')],
                                  compiler, port, log)
        for s in sites:
            rows.append(dict(package=pkg[0], file=rel, function=s.func, address='0x%08X' % s.addr, type=s.ptype,
                             cls=s.cls, name=s.name, name_type=s.name_type, replacement=s.edit[2] if s.edit else '',
                             verdict=s.verdict or verdicts.get(s, 'planned' if s.edit else '')))
    fields = ['package', 'file', 'function', 'address', 'type', 'cls', 'name', 'name_type', 'replacement', 'verdict']
    with (out / 'sites.tsv').open('w', newline='') as f:
        w = csv.DictWriter(f, fields, delimiter='\t', lineterminator='\n')
        w.writeheader()
        w.writerows(rows)
    summary = dict(files=len(scope), sites=len(rows), classes=I.collect(r['cls'] for r in rows),
                   verdicts=I.collect(r['verdict'] for r in rows if r['verdict']))
    (out / 'summary.json').write_text(json.dumps(summary, indent=1) + '\n')
    print(json.dumps(summary))


if __name__ == '__main__':
    main()
