#!/usr/bin/env python3
"""Integer record members that only ever hold a pointer: tree-wide census (and compile trial) per member.

    int_pointer_members.py census --out DIR [--file F ...] [--jobs 4]
    int_pointer_members.py apply  --census DIR [--member KEY ... | --members-file F | --family FILE ...]
                                  [--skip-family FILE ...] --out DIR [--jobs 4] [--port PORT | --no-native]

A member is keyed by its declaration (`include/x.h:LINE:name`, from clang's FieldDecl), never by its
name, so typedef aliases of the record and every spelling of the base reach the same key.  Only 32-bit
integer members are counted (int, unsigned int, long and their typedefs; not volatile, not a bit-field,
not an array).

census parses every unit of src/ once with the mipsel Clang of tools/typing/cast_ast.py and classifies every
access of every such member (function bodies in the unit and in headers, deduplicated by location, and
static initializers):

  stores   `m = (int)p` / initializer (`store_ptr`, votes p's type; the cast goes), an implicit pointer
           conversion (`store_ptr_implicit`, votes), `m = 0` (`store_null`), `m += K` / `m++`
           (`step`, pointer stepping), a copy of another integer member (`store_member:<key>`), of a
           local (`store_local:<function>:<name>`), of a parameter, global or call return
           (`store_param`, `store_global`, `store_call`), a nonzero constant (`store_const`), anything
           else (`store_int`);
  loads    `(T *)m` (`cast_use`, votes T; the cast goes when T is chosen), `(T *)(m + K)` (`offset_use`),
           `(T *)(i + m)` (`index_use`), an implicit pointer conversion (`implicit_ptr`, votes), a null
           test or compare with 0 (`null_test`), a compare with a converted pointer (`compare_ptr`,
           votes), a copy into a local (`to_local:<function>:<name>`: the local is retyped with the
           member or the member is held) or into another member (`to_member:<key>`), an integer argument
           or return (`onward_integer:<callee>`), anything else (`int_use:<what>`);
  refused  `&m` (`address_taken`), an access inside a macro (`in_macro`), a function-pointer vote
           (`function_pointer`); a member of a union (`union_member`, the siblings are views of its
           storage) is counted but never a candidate.

A member whose stores are all `void *` values becomes `void *` only when named with --allow-void (its
installer stores unrelated objects; the report says why); otherwise it is held `void_only`.

Verdicts per member (members.tsv): `candidate` when every store is a pointer value or null and every load
is a pointer use (copies into locals and members are listed and decided at apply); `via_local` when its
only accesses are copies into and out of locals (apply tries it when such a local is cast to a pointer in
its unit, taking the pointee from the locals' pointer uses); else the first holding
reason: `two_objects` (an integer store or use, with the site), `union_member`, `address_taken`,
`in_macro`, `function_pointer`, `onward_integer`, `votes_disagree`, `no_pointer_evidence` (no access says
pointer), `census_incomplete` (a unit of the owning header's include closure did not parse).

Outputs under --out: members.tsv (one row per member with any pointer evidence, or every member with
--all), sites.tsv (every access of those members: file, line, function, kind, detail, vote),
failed.tsv (units clang refused), summary.json.  The raw per-unit rows are written to --cache when given.
"""
from __future__ import annotations

import argparse
import csv
import json
import os
from pathlib import Path
import re
import subprocess
import sys

HERE = Path(__file__).resolve().parent
TOOLS = HERE.parent
sys.path[:0] = [str(TOOLS), str(HERE), str(TOOLS / 'lint')]

import cast_ast as A  # noqa: E402
import field_census as C  # noqa: E402

INT32 = {'int', 'unsigned int', 'long', 'unsigned long', 'signed int', 'unsigned', 'long int',
         'unsigned long int', 'signed long', 'signed'}
NULL_TEST_PARENTS = {'IfStmt', 'WhileStmt', 'DoStmt', 'ForStmt'}
COMPARE = {'==', '!=', '<', '>', '<=', '>='}
POINTER_EVIDENCE = {'store_ptr', 'store_ptr_implicit', 'cast_use', 'offset_use', 'index_use', 'implicit_ptr',
                    'compare_ptr', 'init_ptr'}
FINE = POINTER_EVIDENCE | {'store_null', 'step', 'null_test', 'init_null'}
LINKS = ('store_member', 'to_member', 'store_local', 'to_local')
EXPLICIT = {'store_ptr', 'cast_use', 'compare_ptr', 'offset_use', 'index_use'}
ALLOW_VOID = set()       # members whose installer stores unrelated objects (--allow-void, reason in the report)


def qt(e):
    return ((e or {}).get('type') or {}).get('qualType', '')


def dqt(e):
    t = (e or {}).get('type') or {}
    return t.get('desugaredQualType') or t.get('qualType', '')


def is_int32(t):
    t = re.sub(r'\b(?:const)\b', '', t or '').strip()
    return t in INT32


def is_literal(e, value=None):
    e = A.strip_implicit(e)
    if not e or e.get('kind') != 'IntegerLiteral':
        return False
    return value is None or int(e.get('value', '-1'), 0) == value


# ------------------------------------------------------------------------------------------- fields

def collect_fields(tree):
    """{FieldDecl id: info} for every 32-bit integer member of every complete record of the unit."""
    typedef_of = {}
    for d in tree.get('inner', []):
        if d.get('kind') == 'TypedefDecl':
            inner = (d.get('inner') or [{}])[0]
            owned = (inner.get('ownedTagDecl') or {}).get('id') or \
                ((inner.get('decl') or {}).get('id') if inner.get('kind') == 'ElaboratedType' else None)
            if owned:
                typedef_of.setdefault(owned, d.get('name'))
    fields = {}

    def visit(rec, name, in_union):
        union = in_union or rec.get('tagUsed') == 'union'
        for f in rec.get('inner') or []:
            k = f.get('kind')
            if k == 'RecordDecl' and f.get('completeDefinition'):
                visit(f, '%s.%s' % (name, f.get('name') or '<anon>'), union)
            elif k == 'FieldDecl':
                t = qt(f)
                if f.get('isBitfield') or '[' in t or 'volatile' in t or not is_int32(dqt(f)):
                    continue
                path = f.get('_f') or ''
                fields[f['id']] = dict(key='%s:%s:%s' % (path, f.get('_l'), f.get('name')), record=name,
                                       member=f.get('name'), file=path, line=f.get('_l'), type=t, union=union)

    for d in tree.get('inner', []):
        if d.get('kind') == 'RecordDecl' and d.get('completeDefinition'):
            visit(d, d.get('name') or typedef_of.get(d['id']) or '@%s:%s' % (d.get('_f'), d.get('_l')), False)
    return fields


# ------------------------------------------------------------------------------------------- classify

def climb(ref, parents):
    child, kinds = ref, []
    p = parents.get(id(ref))
    while p is not None and p.get('kind') in ('ParenExpr', 'ImplicitCastExpr'):
        if p.get('kind') == 'ImplicitCastExpr':
            kinds.append((p.get('castKind'), qt(p)))
        child, p = p, parents.get(id(p))
    return p, child, kinds


def source_of(e, fields):
    """Classify a stored value: (kind, detail, vote type)."""
    e = A.strip_parens(e)
    while e.get('kind') == 'ImplicitCastExpr' and e.get('castKind') in ('IntegralCast', 'NoOp', 'LValueToRValue'):
        e = A.strip_parens(A.kids(e)[0])
    k = e.get('kind')
    if is_literal(e, 0):
        return 'store_null', '', ''
    if k == 'CStyleCastExpr' and e.get('castKind') == 'PointerToIntegral':
        t = qt(A.kids(e)[0])
        return ('function_pointer' if '(' in t else 'store_ptr'), '', t
    if k == 'ImplicitCastExpr' and e.get('castKind') == 'PointerToIntegral':
        t = qt(A.kids(e)[0])
        return ('function_pointer' if '(' in t else 'store_ptr_implicit'), '', t
    if k == 'MemberExpr':
        f = fields.get(e.get('referencedMemberDecl'))
        return ('store_member', f['key'], '') if f else ('store_int', 'member:' + (e.get('name') or ''), '')
    if k == 'DeclRefExpr':
        d = e.get('referencedDecl') or {}
        if d.get('kind') == 'ParmVarDecl':
            return 'store_param', d.get('name', ''), ''
        return 'store_var', d.get('name', ''), ''
    if k == 'CallExpr':
        callee = A.strip_implicit(A.kids(e)[0]) if A.kids(e) else {}
        return 'store_call', ((callee or {}).get('referencedDecl') or {}).get('name', ''), ''
    if k == 'IntegerLiteral':
        return 'store_const', e.get('value', ''), ''
    return 'store_int', (e.get('opcode') or k or ''), ''


def classify(ref, parents, fields, fn_name, local_ids):
    """(kind, detail, vote type) of one access."""
    if A.in_macro(ref):
        return 'in_macro', '', ''
    me = fields[ref['referencedMemberDecl']]['key']
    p, child, ics = climb(ref, parents)
    kinds = [c for c, _ in ics]
    k = (p or {}).get('kind')
    op = (p or {}).get('opcode')
    kp = A.kids(p) if p else []
    first = bool(kp) and kp[0] is child
    if k == 'BinaryOperator' and op == '=' and first:
        kind, detail, vote = source_of(kp[1], fields)
        if kind == 'store_var':
            d = (A.strip_implicit(kp[1]) or {}).get('referencedDecl') or {}
            kind = 'store_local' if d.get('id') in local_ids else 'store_global'
            detail = ('%s:%s' % (fn_name, detail)) if kind == 'store_local' else detail
        if kind == 'store_member' and detail == me:
            kind = 'store_self'
        if kind == 'store_int':
            r = A.strip_parens(kp[1])
            if r.get('kind') == 'BinaryOperator' and r.get('opcode') in ('+', '-') and is_literal(A.kids(r)[1]):
                a = A.strip_implicit(A.kids(r)[0])
                if a.get('kind') == 'MemberExpr' and a.get('referencedMemberDecl') == ref['referencedMemberDecl']:
                    return 'step', str(int(A.strip_implicit(A.kids(r)[1]).get('value'), 0)), ''
        return kind, detail, vote
    if k == 'CompoundAssignOperator' and first:
        if op in ('+=', '-=') and is_literal(kp[1]):
            return 'step', op + A.strip_implicit(kp[1]).get('value', ''), ''
        return 'store_int', op, ''
    if k == 'UnaryOperator' and op in ('++', '--'):
        return 'step', op, ''
    if k == 'UnaryOperator' and op == '&':
        return 'address_taken', '', ''
    if k == 'CStyleCastExpr' and p.get('castKind') == 'IntegralToPointer':
        t = qt(p)
        return ('function_pointer' if '(' in t else 'cast_use'), '', t
    if k == 'BinaryOperator' and op in ('+', '-'):
        other = kp[1] if first else kp[0]
        pp, _, _ = climb(p, parents)
        under_cast = pp is not None and pp.get('kind') == 'CStyleCastExpr' and pp.get('castKind') == 'IntegralToPointer'
        if under_cast and (first or op == '+'):
            if '(' in qt(pp):
                return 'function_pointer', '', ''
            return ('offset_use' if is_literal(other) else 'index_use'), op, ''
        if pp is not None and pp.get('kind') == 'BinaryOperator' and pp.get('opcode') == '=':
            tgt = A.strip_implicit(A.kids(pp)[0])
            if tgt.get('kind') == 'MemberExpr' and tgt.get('referencedMemberDecl') == ref['referencedMemberDecl']:
                return 'step_read', '', ''
        return 'int_use', 'arith:' + op, ''
    if k == 'VarDecl':
        if p.get('id') in local_ids:
            return 'to_local', '%s:%s' % (fn_name, p.get('name')), ''
        return 'int_use', 'initializes:' + (p.get('name') or ''), ''
    if 'IntegralToPointer' in kinds:
        t = dict(ics).get('IntegralToPointer')
        return ('function_pointer' if '(' in t else 'implicit_ptr'), k or '', t
    if k in NULL_TEST_PARENTS or (k == 'UnaryOperator' and op == '!') or \
            (k == 'BinaryOperator' and op in ('&&', '||')) or (k == 'ConditionalOperator' and first):
        return 'null_test', '', ''
    if k == 'BinaryOperator' and op in COMPARE:
        other = A.strip_parens(kp[1] if first else kp[0])
        if is_literal(other, 0) and op in ('==', '!='):
            return 'null_test', op, ''
        while other.get('kind') == 'ImplicitCastExpr' and other.get('castKind') in ('IntegralCast', 'NoOp', 'LValueToRValue'):
            other = A.strip_parens(A.kids(other)[0])
        if other.get('kind') == 'CStyleCastExpr' and other.get('castKind') == 'PointerToIntegral':
            return 'compare_ptr', op, qt(A.kids(other)[0])
        if other.get('kind') == 'MemberExpr' and other.get('referencedMemberDecl') in fields:
            return 'compare_member', fields[other['referencedMemberDecl']]['key'], ''
        return 'int_use', 'compare:' + op, ''
    if k == 'BinaryOperator' and op == '=' and not first:
        tgt = A.strip_implicit(kp[0])
        if tgt.get('kind') == 'DeclRefExpr' and (tgt.get('referencedDecl') or {}).get('id') in local_ids:
            return 'to_local', '%s:%s' % (fn_name, tgt['referencedDecl'].get('name')), ''
        if tgt.get('kind') == 'MemberExpr':
            f = fields.get(tgt.get('referencedMemberDecl'))
            if f:
                return 'to_member', f['key'], ''
        return 'int_use', 'stored_as_integer', ''
    if k == 'CallExpr' and not first:
        callee = A.strip_implicit(kp[0]) if kp else {}
        return 'onward_integer', ((callee or {}).get('referencedDecl') or {}).get('name', '?'), ''
    if k == 'ReturnStmt':
        return 'onward_integer', 'return', ''
    if k == 'CStyleCastExpr':
        return 'int_use', 'cast:' + qt(p), ''
    return 'int_use', '%s%s' % (k or '?', (':' + op) if op else ''), ''


def census_unit(root, rel):
    """(fields, rows, error) of one unit: rows are dicts keyed by member key."""
    rc, out, err = C.clang_run(root, rel, ['-Xclang', '-ast-dump=json'])
    if not out.strip():
        return {}, [], (err.strip().splitlines() or ['no output'])[-1][:200]
    tree = json.loads(out)
    del out
    C.annotate(tree)
    fields = collect_fields(tree)
    rows = []
    ids = None
    for d in tree.get('inner', []):
        kind = d.get('kind')
        if kind == 'FunctionDecl' and any(x.get('kind') == 'CompoundStmt' for x in d.get('inner', [])):
            parents = {}
            local_ids = set()
            refs = []
            for node, parent in A.walk(d):
                parents[id(node)] = parent
                nk = node.get('kind')
                if nk == 'VarDecl' and parent is not None and parent.get('kind') == 'DeclStmt' and \
                        node.get('storageClass') not in ('static', 'extern'):
                    local_ids.add(node['id'])
                elif nk == 'MemberExpr' and node.get('referencedMemberDecl') in fields:
                    refs.append(node)
            for ref in refs:
                kind_, detail, vote = classify(ref, parents, fields, d.get('name'), local_ids)
                rows.append(dict(key=fields[ref['referencedMemberDecl']]['key'], file=ref.get('_f') or d.get('_f'),
                                 line=ref.get('_l'), col=((ref.get('range') or {}).get('begin') or {}).get('col'),
                                 function=d.get('name'), kind=kind_, detail=detail, vote=vote))
        elif kind == 'VarDecl' and A.kids(d):
            if ids is None:
                ids = record_ids(tree)
            init_rows(d, fields, ids, rows)
    keep = {r['key'] for r in rows}
    return {f['key']: f for f in fields.values() if f['key'] in keep}, rows, (None if rc == 0 else 'rc=%d' % rc)


def record_ids(tree):
    """({struct name or typedef name: RecordDecl id}, {RecordDecl id: [FieldDecl id in order]})."""
    names, order = {}, {}
    for d, _ in A.walk(tree):
        if d.get('kind') == 'RecordDecl' and d.get('completeDefinition') and d.get('tagUsed') == 'struct':
            order[d['id']] = [f['id'] for f in d.get('inner') or [] if f.get('kind') == 'FieldDecl']
            if d.get('name'):
                names.setdefault('struct ' + d['name'], d['id'])
    for d in tree.get('inner', []):
        if d.get('kind') == 'TypedefDecl':
            inner = (d.get('inner') or [{}])[0]
            owned = (inner.get('ownedTagDecl') or {}).get('id') or \
                ((inner.get('decl') or {}).get('id') if inner.get('kind') in ('ElaboratedType', 'RecordType') else None)
            if owned in order:
                names.setdefault(d['name'], owned)
    return names, order


def init_rows(var, fields, ids, rows):
    """Static initializers: each struct InitListExpr's inits map to the record's fields in order."""
    names, order = ids
    for node, _ in A.walk(var):
        if node.get('kind') != 'InitListExpr':
            continue
        spell = re.sub(r'\bconst\b', '', qt(node)).strip()
        rid = names.get(spell) or names.get(re.sub(r'\bconst\b', '', dqt(node)).strip())
        fids = order.get(rid)
        inits = A.kids(node)
        if not fids or len(fids) != len(inits) or not any(f in fields for f in fids):
            continue
        for fid, init in zip(fids, inits):
            if fid not in fields:
                continue
            if init.get('kind') == 'ImplicitValueInitExpr':
                kind, detail, vote = 'store_null', '', ''
            else:
                kind, detail, vote = source_of(init, fields)
            kind = {'store_null': 'init_null', 'store_ptr': 'init_ptr', 'store_ptr_implicit': 'init_ptr'}.get(kind, 'init_int')
            rows.append(dict(key=fields[fid]['key'], file=var.get('_f'), line=init.get('_l') or var.get('_l'), col='',
                             function='<data:%s>' % var.get('name'), kind=kind, detail=detail, vote=vote))


def _worker(args):
    root, rel = args
    try:
        fields, rows, err = census_unit(root, rel)
    except Exception as exc:  # noqa: BLE001 - a crash is a recorded failure, never an empty census
        return rel, {}, [], 'crash: %s' % exc
    return rel, fields, rows, err


def all_units(root):
    out = subprocess.run(['git', 'ls-files', 'src/*.c'], cwd=root, capture_output=True, text=True, check=True)
    return sorted(out.stdout.split())


def decide(rows):
    """(verdict, first holding site) of one member over its census rows."""
    kinds = [r['kind'] for r in rows]
    for bad in ('in_macro', 'address_taken', 'function_pointer'):
        if bad in kinds:
            r = rows[kinds.index(bad)]
            return bad, r
    for r in rows:
        if r['kind'] in ('store_int', 'store_const', 'int_use', 'init_int'):
            return 'two_objects', r
    held = {'store_param': 'parameter_source', 'store_call': 'call_return', 'store_global': 'global_source',
            'onward_integer': 'onward_integer', 'compare_member': 'compare_member'}
    for r in rows:
        if r['kind'] in held:
            return held[r['kind']], r
    if not any(k in POINTER_EVIDENCE for k in kinds):
        if any(k in ('to_local', 'store_local') for k in kinds):
            return 'via_local', None     # a pointer only if the locals it is copied through are
        return 'no_pointer_evidence', None
    return 'candidate', None


def site_text(r):
    return '%s:%s %s %s%s' % (r['file'], r['line'], r['function'], r['kind'], (':' + r['detail']) if r['detail'] else '')


def census(root, units, out, jobs, cache=None, from_cache=None):
    from concurrent.futures import ProcessPoolExecutor
    fields, rows, failed = {}, [], []
    seen = set()
    if from_cache:
        saved = json.loads(Path(from_cache).read_text())
        fields, rows, failed = saved['fields'], saved['rows'], [tuple(x) for x in saved['failed']]
        units = []
    with ProcessPoolExecutor(max(1, min(jobs, 4))) as pool:
        for n, (rel, f, r, err) in enumerate(pool.map(_worker, [(str(root), u) for u in units], chunksize=4)
                                             if units else []):
            if err and not r and not f:
                failed.append((rel, err))
            elif err:
                failed.append((rel, 'partial: ' + err))
            fields.update(f)
            for row in r:
                loc = (row['key'], row['file'], row['line'], row['col'], row['function'], row['kind'])
                if loc in seen:
                    continue
                seen.add(loc)
                row['unit'] = rel
                rows.append(row)
            if n % 250 == 0:
                print('%d/%d units' % (n, len(units)), file=sys.stderr)
    by_key = {}
    for r in rows:
        by_key.setdefault(r['key'], []).append(r)
    from layout_dependencies import consumer_paths, include_parents
    parents = include_parents(root)
    failed_set = {rel for rel, e in failed}      # a partial parse may have missed accesses: incomplete too
    closure_cache = {}
    members = []
    for key, rs in sorted(by_key.items()):
        f = fields[key]
        kinds = {}
        for r in rs:
            kinds[r['kind']] = kinds.get(r['kind'], 0) + 1
        evidence = sum(v for k, v in kinds.items() if k in POINTER_EVIDENCE)
        verdict, site = decide(rs)
        if f['union'] and verdict in ('candidate', 'via_local'):
            verdict = 'union_member'
        if verdict in ('candidate', 'via_local'):
            hdr = f['file']
            if hdr not in closure_cache:
                closure_cache[hdr] = consumer_paths(root, {hdr}, parents=parents) if hdr.endswith('.h') else {hdr}
            missing = sorted(u for u in closure_cache[hdr] if u in failed_set)
            if missing:
                verdict, site = 'census_incomplete', dict(file=missing[0], line='', function='', kind='clang_failed',
                                                           detail='%d units' % len(missing))
            votes = sorted({r['vote'] for r in rs if r['vote']})
            canon = sorted({re.sub(r'\s+', ' ', v) for v in votes if v not in ('void *',)})
            if len(canon) > 1:
                verdict = 'votes_disagree'
        members.append(dict(key=key, record=f['record'], member=f['member'], type=f['type'], file=f['file'],
                            line=f['line'], accesses=len(rs), units=len({r['unit'] for r in rs}),
                            pointer_evidence=evidence, verdict=verdict,
                            votes='|'.join(sorted({r['vote'] for r in rs if r['vote']})),
                            links='|'.join(sorted({'%s:%s' % (r['kind'], r['detail']) for r in rs
                                                   if r['kind'] in LINKS})),
                            site=site_text(site) if site else '',
                            kinds=','.join('%s=%d' % kv for kv in sorted(kinds.items()))))
    out.mkdir(parents=True, exist_ok=True)
    keep = {m['key'] for m in members if m['pointer_evidence'] or m['verdict'] in ('candidate', 'via_local')}
    mfields = list(members[0]) if members else ['key']
    with (out / 'members.tsv').open('w', newline='') as fh:
        w = csv.DictWriter(fh, mfields, delimiter='\t', lineterminator='\n')
        w.writeheader()
        w.writerows(sorted((m for m in members if m['key'] in keep), key=lambda m: -m['pointer_evidence']))
    with (out / 'sites.tsv').open('w', newline='') as fh:
        w = csv.DictWriter(fh, ['key', 'unit', 'file', 'line', 'col', 'function', 'kind', 'detail', 'vote'],
                           delimiter='\t', lineterminator='\n')
        w.writeheader()
        w.writerows(r for r in rows if r['key'] in keep)
    with (out / 'failed.tsv').open('w', newline='') as fh:
        fh.write('unit\terror\n')
        for rel, e in failed:
            fh.write('%s\t%s\n' % (rel, e.replace('\t', ' ')))
    if cache:
        Path(cache).parent.mkdir(parents=True, exist_ok=True)
        with open(cache, 'w') as fh:
            json.dump(dict(fields=fields, rows=rows, failed=failed), fh)
    summary = dict(units=len(units) or len({r['unit'] for r in rows}),
                   failed=sum(1 for _, e in failed if not e.startswith('partial')),
                   partial=sum(1 for _, e in failed if e.startswith('partial')),
                   members_accessed=len(members), with_pointer_evidence=len(keep),
                   verdicts=collect(m['verdict'] for m in members if m['key'] in keep))
    (out / 'summary.json').write_text(json.dumps(summary, indent=1) + '\n')
    print(json.dumps(summary))
    return members, rows



# ------------------------------------------------------------------------------------------- apply

BYTE_CANON = {'char*', 'signed char*', 'unsigned char*'}
DECL_TYPE = re.compile(r'^\s*(?:(?:unsigned|signed|int|long|short|s32|u32|const)\s+)*'
                       r'(?:unsigned|signed|int|long|s32|u32)\s*$')


class Member:
    def __init__(self, row, sites):
        self.row, self.key, self.sites = row, row['key'], sites
        self.reason = ''
        self.canon = self.spelling = None
        self.size = None
        self.locals = sorted({s['detail'] for s in sites if s['kind'] in ('to_local', 'store_local')})
        self.links = sorted({s['detail'] for s in sites if s['kind'] in ('to_member', 'store_member')})
        self.unit_canon = lambda t: re.sub(r'\s+', '', t)

    def refuse(self, why):
        if not self.reason:
            self.reason = why


def canon_of(unit, t):
    return unit.canon(t) if unit is not None else re.sub(r'\s+', '', t)


def choose(member, unit):
    """Pointee from the votes: one non-void pointer type, or void * when its stores are void * values."""
    real = {}
    for s in member.sites:
        if s['vote'] and canon_of(unit, s['vote']) != 'void*':
            real.setdefault(canon_of(unit, s['vote']), s['vote'])
    if len(real) > 1:
        return member.refuse('votes_disagree:' + '|'.join(sorted(real)))
    if real:
        member.canon, member.spelling = next(iter(real.items()))
        if '(' in member.canon:
            return member.refuse('function_pointer')
    else:
        stores = [s for s in member.sites if s['kind'] in ('store_ptr', 'store_ptr_implicit', 'init_ptr')]
        local = local_votes(member, unit)
        if local:
            if len(local) > 1:
                return member.refuse('votes_disagree:local:' + '|'.join(sorted(local)))
            member.canon, member.spelling = next(iter(local.items()))
        elif stores and all(canon_of(unit, s['vote']) == 'void*' for s in stores):
            if member.key not in ALLOW_VOID:
                return member.refuse('void_only')
            member.canon, member.spelling = 'void*', 'void *'
        else:
            return member.refuse('no_vote' if not stores else 'void_only')
    if member.canon in BYTE_CANON:
        member.size = 1
    elif member.canon != 'void*' and unit is not None:
        member.size = unit.size(member.spelling.rstrip().rstrip('*').strip())


def pointer_use_of_local(root, member, loc):
    """Cheap screen: the local is cast to a pointer (`*)` before its name) somewhere in its unit."""
    fn, name = loc.split(':', 1)
    rel = next((s['unit'] for s in member.sites if s['detail'] == loc), None)
    if rel is None:
        return False
    text = (Path(root) / rel).read_text(errors='replace')
    return re.search(r'\*\s*\)\s*\(*\s*' + re.escape(name) + r'\b', text) is not None


def local_votes(member, unit):
    """{canon: spelling} the locals the member is copied through vote for (their pointer uses), void * left out."""
    import int_pointer_retire as I
    out = {}
    root = unit.root
    for loc in member.locals:
        fn, name = loc.split(':', 1)
        rel = next((s['unit'] for s in member.sites if s['detail'] == loc), None)
        if rel is None:
            continue
        u, plans, _, _ = I.census_file(root, rel, {fn})
        for p in plans if u is not None else []:
            if p.func == fn and p.name == name:
                for c, spelling, _ in p.votes:
                    if c != 'void*':
                        out.setdefault(c, spelling)
    return out


def lifted(node, parents):
    p = parents.get(id(node))
    while p is not None and p.get('kind') == 'ParenExpr':
        node, p = p, parents.get(id(p))
    return node


def slice_edit(outer, inner, text):
    """Replace `outer` by the original text of `inner` (edits inside `inner` still apply)."""
    ro, ri = A.node_range(outer, text), A.node_range(inner, text)
    if ro is None or ri is None:
        return None
    return (ro[0], ro[1], (ri[0], ri[1]))


def render(text, edits):
    """Apply (start, end, new) edits; new is a string or an original slice (s0, s1) whose inner edits apply."""
    edits = sorted(set(edits), key=lambda e: (e[0], -e[1]))
    out, pos, i = [], 0, 0

    def emit(lo, hi, pool):
        parts, cur = [], lo
        j = 0
        while j < len(pool):
            a, b, new = pool[j]
            if a < cur:
                raise ValueError('overlapping edits')
            inside = [e for e in pool[j + 1:] if e[0] >= a and e[1] <= b]
            parts.append(text[cur:a])
            if isinstance(new, tuple):
                sub = [e for e in inside if e[0] >= new[0] and e[1] <= new[1]]
                if len(sub) != len(inside):
                    raise ValueError('overlapping edits')
                parts.append(emit(new[0], new[1], sub))
            else:
                if inside:
                    raise ValueError('overlapping edits')
                parts.append(new)
            cur = b
            j += 1 + len(inside)
        parts.append(text[cur:hi])
        return ''.join(parts)

    return emit(0, len(text), edits)


def is_void_hop(cast, parents):
    p = parents.get(id(cast))
    if p is None:
        return False
    if p.get('kind') == 'CStyleCastExpr' and p.get('castKind') == 'BitCast':
        return True
    if p.get('kind') == 'CallExpr' and A.kids(p) and A.kids(p)[0] is not cast:
        callee = (A.strip_implicit(A.kids(p)[0]) or {}).get('referencedDecl') or {}
        ftype = qt(callee)
        return callee.get('kind') == 'FunctionDecl' and '(' in ftype and not ftype.rstrip().endswith('()')
    return False


def plan_unit(root, rel, members, fields_by_key=None):
    """Edits {file: [edit]} for every access of `members` ({key: Member}) in one unit, and refusals
    {key: reason}.  The declarations are edited from the unit that holds them."""
    rc, out, err = C.clang_run(root, rel, ['-Xclang', '-ast-dump=json'])
    if not out.strip():
        return None, {k: 'clang_failed' for k in members}
    tree = json.loads(out)
    del out
    C.annotate(tree)
    fields = collect_fields(tree)
    want = {fid: f['key'] for fid, f in fields.items() if f['key'] in members}
    edits, refused, texts = {}, {}, {}

    def text_of(path):
        if path not in texts:
            texts[path] = (Path(root) / path).read_text()
        return texts[path]

    # declarations
    for d, _ in A.walk(tree):
        if d.get('kind') == 'FieldDecl' and d.get('id') in want:
            key = want[d['id']]
            m = members[key]
            path = d.get('_f')
            text = text_of(path)
            r = d.get('range') or {}
            start = (r.get('begin') or {}).get('offset')
            loc = (d.get('loc') or {}).get('offset')
            if start is None or loc is None or A.in_macro(d):
                refused[key] = 'in_macro'
                continue
            spelled = text[start:loc]
            if not DECL_TYPE.match(spelled):
                refused[key] = 'decl_spelling:' + spelled.strip()
                continue
            after = text[loc + len(d.get('name', '')):].lstrip()
            if not after.startswith(';'):
                refused[key] = 'multi_declarator'
                continue
            edits.setdefault(path, set()).add((start, loc, m.spelling.strip() if m.spelling.strip().endswith('*')
                                                else m.spelling.strip() + ' '))
    for d in tree.get('inner', []):
        if d.get('kind') != 'FunctionDecl' or not any(x.get('kind') == 'CompoundStmt' for x in d.get('inner', [])):
            continue
        parents = {}
        refs = []
        for node, parent in A.walk(d):
            parents[id(node)] = parent
            if node.get('kind') == 'MemberExpr' and node.get('referencedMemberDecl') in want:
                refs.append(node)
        for ref in refs:
            key = want[ref['referencedMemberDecl']]
            m = members[key]
            path = ref.get('_f') or d.get('_f')
            text = text_of(path)
            why = edit_ref(ref, parents, text, m, edits.setdefault(path, set()))
            if why:
                refused.setdefault(key, why)
    return {p: sorted(e, key=lambda x: (x[0], x[1])) for p, e in edits.items() if e}, refused


def edit_ref(ref, parents, text, m, edits):
    """Add the edits one access needs once the member is `m.spelling`; '' or the refusal."""
    if A.in_macro(ref):
        return 'in_macro'
    p, child, ics = climb(ref, parents)
    k = (p or {}).get('kind')
    op = (p or {}).get('opcode')
    kp = A.kids(p) if p else []
    first = bool(kp) and kp[0] is child
    size = m.size
    if k == 'BinaryOperator' and op == '=' and first:
        e = A.strip_parens(kp[1])
        while e.get('kind') == 'ImplicitCastExpr' and e.get('castKind') in ('IntegralCast', 'NoOp'):
            e = A.strip_parens(A.kids(e)[0])
        if e.get('kind') == 'CStyleCastExpr' and e.get('castKind') == 'PointerToIntegral':
            outer = kp[1] if A.strip_parens(kp[1]) is e else e
            inner = A.kids(e)[0]
            inner = A.kids(inner)[0] if inner.get('kind') == 'ParenExpr' and A.kids(inner) else inner
            ed = slice_edit(outer, inner, text)
            if ed is None:
                return 'in_macro'
            edits.add(ed)
            return ''
        if e.get('kind') == 'BinaryOperator' and e.get('opcode') in ('+', '-') and is_literal(A.kids(e)[1]):
            K = int(A.strip_implicit(A.kids(e)[1]).get('value'), 0)
            return step_edit(A.strip_implicit(A.kids(e)[1]), K, m, text, edits)
        return ''
    if k == 'CompoundAssignOperator' and first:
        return step_edit(A.strip_implicit(kp[1]), int(A.strip_implicit(kp[1]).get('value'), 0), m, text, edits)
    if k == 'UnaryOperator' and op in ('++', '--'):
        return '' if size else 'void_arithmetic'
    if k == 'CStyleCastExpr' and p.get('castKind') == 'IntegralToPointer':
        target = lifted(p, parents)
        if canon_of(None, qt(p)) == re.sub(r'\s+', '', m.spelling) or m.unit_canon(qt(p)) == m.canon or \
                (m.unit_canon(qt(p)) == 'void*' and is_void_hop(target, parents)):
            ed = slice_edit(target, ref, text)
            if ed is None:
                return 'in_macro'
            edits.add(ed)
        return ''
    if k == 'BinaryOperator' and op in ('+', '-'):
        other = kp[1] if first else kp[0]
        pp, _, _ = climb(p, parents)
        if pp is None or pp.get('kind') != 'CStyleCastExpr':
            if pp is not None and pp.get('kind') == 'BinaryOperator' and pp.get('opcode') == '=':
                return ''      # `m = m + K`: edited with the store
            return 'two_objects:arith'
        if size == 1:
            if m.unit_canon(qt(pp)) == m.canon and is_literal(other):
                ed = slice_edit(lifted(pp, parents), p, text)
                if ed is None:
                    return 'in_macro'
                edits.add(ed)
            return ''
        if size is None:
            return 'void_arithmetic'
        if is_literal(other) and m.unit_canon(qt(pp)) == m.canon and int(A.strip_implicit(other).get('value'), 0) % size == 0:
            ro = A.node_range(lifted(pp, parents), text)
            rv, rk = A.node_range(ref, text), A.node_range(A.strip_implicit(other), text)
            if None in (ro, rv, rk):
                return 'in_macro'
            whole = whole_operand(lifted(pp, parents), parents)
            edits.add((ro[0], ro[1], ('%s' if whole else '(%s)') % ('%s %s %d' % (
                text[rv[0]:rv[1]], op, int(A.strip_implicit(other).get('value'), 0) // size))))
            return ''
        rv = A.node_range(ref, text)
        if rv is None:
            return 'in_macro'
        edits.add((rv[0], rv[0], '(u8 *)'))
        return ''
    if k == 'BinaryOperator' and op in COMPARE:
        other = A.strip_parens(kp[1] if first else kp[0])
        while other.get('kind') == 'ImplicitCastExpr' and other.get('castKind') in ('IntegralCast', 'NoOp'):
            other = A.strip_parens(A.kids(other)[0])
        if other.get('kind') == 'CStyleCastExpr' and other.get('castKind') == 'PointerToIntegral':
            inner = A.kids(other)[0]
            inner = A.kids(inner)[0] if inner.get('kind') == 'ParenExpr' and A.kids(inner) else inner
            ed = slice_edit(other, inner, text)
            if ed is None:
                return 'in_macro'
            edits.add(ed)
        return ''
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


def step_edit(lit, K, m, text, edits):
    if not m.size:
        return 'void_arithmetic'
    if K % m.size:
        return 'cursor_stride:%d vs %d' % (K, m.size)
    if m.size != 1:
        r = A.node_range(lit, text)
        if r is None:
            return 'in_macro'
        edits.add((r[0], r[1], str(K // m.size)))
    return ''



def debt_counts(rel, text):
    import int_pointer_retire as I
    return I.debt_scopes(rel, text)


class FamilyTrial:
    """Compile, count and lint member sets of one owning file against the original texts."""

    def __init__(self, root, compiler, members, parents, port=None, log=print):
        import sign_pun_retire as SP
        self.SP, self.root, self.compiler, self.port, self.log = SP, Path(root), compiler, port, log
        self.members = members
        self.parents = parents
        self.plans = {}          # key -> ({file: edits}, refusal)
        self.original = {}

    def text(self, rel):
        if rel not in self.original:
            self.original[rel] = (self.root / rel).read_text()
        return self.original[rel]

    def plan(self, m):
        if m.key in self.plans:
            return self.plans[m.key]
        edits, why = {}, ''
        units = sorted({s['unit'] for s in m.sites})
        for u in units:
            got, refused = plan_unit(self.root, u, {m.key: m})
            if got is None:
                why = 'clang_failed:' + u
                break
            if refused.get(m.key):
                why = refused[m.key]
                break
            for path, es in got.items():
                edits.setdefault(path, set()).update(es)
        if not why and not any(e for path, es in edits.items() for e in es if path == m.row['file']):
            why = 'declaration_not_found'
        self.plans[m.key] = (edits, why)
        return self.plans[m.key]

    def texts_for(self, ms):
        merged = {}
        for m in ms:
            edits, _ = self.plan(m)
            for path, es in edits.items():
                merged.setdefault(path, set()).update(es)
        return {path: render(self.text(path), es) for path, es in merged.items()}

    def linked_locals(self, ms, texts):
        """Retype the locals the members' values are copied through (int_pointer_retire's local plans on the
        edited text).  (texts, refusal)."""
        import int_pointer_retire as I
        want = {}
        for m in ms:
            for loc in m.locals:
                fn, name = loc.split(':', 1)
                unit = next((s['unit'] for s in m.sites if s['detail'] == loc), None)
                want.setdefault(unit, {}).setdefault(fn, set()).add(name)
        if not want:
            return texts, ''
        out = dict(texts)
        with self.SP.ST.Edits(self.root) as ed:
            for rel, txt in texts.items():
                ed.write(rel, txt)
            for unit, fns in want.items():
                u, plans, _, err = I.census_file(self.root, unit, set(fns))
                if u is None:
                    return texts, 'local_clang_failed:' + unit
                text = (self.root / unit).read_text()
                got = {}
                for p in plans:
                    if p.name in fns.get(p.func, ()):
                        got[(p.func, p.name)] = p
                edits = []
                for fn, names in fns.items():
                    for name in names:
                        p = got.get((fn, name))
                        if p is None:
                            return texts, 'local_untouched:%s:%s' % (fn, name)
                        if p.reason:
                            return texts, 'local:%s:%s:%s' % (fn, name, p.reason)
                        edits += p.edits
                try:
                    out[unit] = I.apply_edits(text, edits)
                except ValueError:
                    return texts, 'local_overlap:' + unit
        return out, ''

    def closure(self, files):
        import sign_pun_retire as SP
        units = set()
        for f in files:
            units |= set(SP.closure_units(self.root, SP.closure_of(self.root, f, self.parents)))
        return sorted(units)

    def lint(self, units):
        import lint_closure as LC
        findings, failures = LC.lint_tree(self.root, units, self.port, jobs=4)
        return LC.group_sites(findings), len(failures)

    def check(self, ms):
        """('' or reason, texts, detail)."""
        for m in ms:
            _, why = self.plan(m)
            if why:
                return why, {}, {}
        try:
            texts = self.texts_for(ms)
        except ValueError as exc:
            return 'overlap:%s' % exc, {}, {}
        texts, why = self.linked_locals(ms, texts)
        if why:
            return why, texts, {}
        units = self.closure(texts)
        before = self.SP.baseline(self.compiler, units)
        orphans = sorted(r for r in texts if r.endswith('.c') and
                         any(n.startswith(r + ':') for n in getattr(self.compiler, 'notes', [])))
        if orphans:
            return 'no_build_recipe:' + ','.join(orphans), texts, {}
        broken = [u for u in units if before.get(u) is None]
        differ = self.SP.compile_with(self.root, self.compiler, texts, units, before)
        if differ:
            return 'object_differs:' + ','.join(differ[:3]), texts, {}
        import int_pointer_retire as I
        for rel, txt in texts.items():
            bridge = I.bridge_removed(self.root, rel, txt) if rel.endswith('.c') else ''
            if bridge:
                return 'bridge_cast:%s:%s' % (rel, bridge), texts, {}
        removed = 0
        for rel, txt in texts.items():
            if not rel.endswith('.c'):
                continue
            was, _ = debt_counts(rel, self.text(rel))
            now, _ = debt_counts(rel, txt)
            for key, counts in now.items():
                for cls, n in counts.items():
                    if n > was.get(key, {}).get(cls, 0):
                        return 'no_gain:%s rises in %s' % (cls, key), texts, {}
            removed += sum(c.get('pointer_casts', 0) + c.get('integer_pointer_casts', 0) for c in was.values()) - \
                sum(c.get('pointer_casts', 0) + c.get('integer_pointer_casts', 0) for c in now.values())
        if removed <= 0:
            return 'no_gain', texts, {}
        detail = dict(removed=removed, units=len(units), unbuildable=len(broken))
        if self.port:
            site_units = sorted({s['unit'] for m in ms for s in m.sites} | {r for r in texts if r.endswith('.c')})
            was = self.lint(site_units)
            with self.SP.ST.Edits(self.root) as ed:
                for rel, txt in texts.items():
                    ed.write(rel, txt)
                now = self.lint(site_units)
            rises = sorted({key[2] for key, row in now[0].items()
                            if row[0] > was[0].get(key, (0, 0))[0]})
            if rises or now[1] > was[1]:
                return 'warning:' + ','.join(rises or ['compile']), texts, detail
            detail['lint_units'] = len(site_units)
        return '', texts, detail


def trial_family(trial, ms):
    """{key: (verdict, detail)}; the kept texts are written."""
    out = {}
    todo = [m for m in ms if not m.reason]
    for m in ms:
        if m.reason:
            out[m.key] = (m.reason, {})
    if not todo:
        return out
    why, texts, detail = trial.check(todo)
    if not why:
        for rel, txt in texts.items():
            (trial.root / rel).write_text(txt)
        for m in todo:
            out[m.key] = ('kept', detail)
        return out
    if len(todo) == 1:
        out[todo[0].key] = (why, detail)
        return out
    passing = []
    for m in todo:
        r, _, d = trial.check([m])
        out[m.key] = (r or 'kept', d)
        if not r:
            passing.append(m)
    kept = []
    for m in passing:
        r, _, d = trial.check(kept + [m])
        if r:
            out[m.key] = ('combined:' + r, d)
        else:
            kept.append(m)
    if kept:
        r, texts, d = trial.check(kept)
        for rel, txt in texts.items():
            (trial.root / rel).write_text(txt)
        for m in kept:
            out[m.key] = ('kept', d)
    return out


def load_census(cdir):
    with open(Path(cdir) / 'members.tsv', newline='') as f:
        members = list(csv.DictReader(f, delimiter='\t'))
    sites = {}
    with open(Path(cdir) / 'sites.tsv', newline='') as f:
        for r in csv.DictReader(f, delimiter='\t'):
            sites.setdefault(r['key'], []).append(r)
    return members, sites


def home_unit(root, m):
    u = sorted({s['unit'] for s in m.sites})[0]
    unit, err = A.clang_unit(root, u)
    return unit


def apply_members(root, cdir, keys, out, jobs, port, families=None, log=print):
    import sign_pun_retire as SP
    from layout_dependencies import include_parents
    rows, sites = load_census(cdir)
    by_key = {r['key']: r for r in rows}
    if not keys:
        keys = [r['key'] for r in rows if r['verdict'] in ('candidate', 'via_local')]
    members = []
    for k in keys:
        if k not in by_key:
            log('%s: not in the census' % k)
            continue
        m = Member(by_key[k], sites.get(k, []))
        if by_key[k]['verdict'] not in ('candidate', 'via_local'):
            m.refuse(by_key[k]['verdict'])
        elif by_key[k]['verdict'] == 'via_local' and not any(pointer_use_of_local(root, m, loc) for loc in m.locals):
            m.refuse('local_not_pointer')
        members.append(m)
    for m in members:
        if not any(s['kind'] in EXPLICIT for s in m.sites) and not m.locals:
            # every pointer conversion is implicit: a retype removes a host warning but no counted cast
            m.refuse('implicit_only')
    keyset = {m.key for m in members}
    for m in members:
        for link in m.links:
            if link not in keyset:
                m.refuse('linked_member:' + link)
    for m in members:
        if m.reason:
            continue
        unit = home_unit(root, m)
        if unit is None:
            m.refuse('clang_failed')
            continue
        m.unit_canon = unit.canon
        choose(m, unit)
    compiler = SP.Compiler(root, jobs=jobs)
    trial = FamilyTrial(root, compiler, members, include_parents(root), port, log)
    groups = {}
    for m in members:
        groups.setdefault(m.row['file'], []).append(m)
    results = {}
    saved = {}
    for fam, ms in sorted(groups.items(), key=lambda kv: -sum(int(m.row['pointer_evidence']) for m in kv[1])):
        log('%s: %d members' % (fam, len(ms)))
        res = trial_family(trial, ms)
        results.update(res)
        trial.original.clear()
        trial.plans.clear()
    out.mkdir(parents=True, exist_ok=True)
    fields = ['key', 'record', 'member', 'type', 'chosen', 'accesses', 'units', 'pointer_evidence', 'verdict',
              'removed', 'closure_units', 'lint_units', 'links']
    with (out / 'trial.tsv').open('w', newline='') as f:
        w = csv.DictWriter(f, fields, delimiter='\t', lineterminator='\n')
        w.writeheader()
        for m in members:
            verdict, detail = results.get(m.key, (m.reason or 'not_tried', {}))
            w.writerow(dict(key=m.key, record=m.row['record'], member=m.row['member'], type=m.row['type'],
                            chosen=m.spelling or '', accesses=m.row['accesses'], units=m.row['units'],
                            pointer_evidence=m.row['pointer_evidence'], verdict=verdict,
                            removed=detail.get('removed', ''), closure_units=detail.get('units', ''),
                            lint_units=detail.get('lint_units', ''), links='|'.join(m.locals + m.links)))
    summary = collect(v.split(':')[0] for v, _ in results.values())
    (out / 'summary.json').write_text(json.dumps(summary, indent=1) + '\n')
    print(json.dumps(summary))


def collect(values):
    out = {}
    for v in values:
        out[v] = out.get(v, 0) + 1
    return dict(sorted(out.items()))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('mode', choices=('census', 'apply'))
    ap.add_argument('--census', help='census directory (apply)')
    ap.add_argument('--member', nargs='*', default=[], help='member keys (apply; default: every candidate)')
    ap.add_argument('--members-file', help='file with one member key per line (apply)')
    ap.add_argument('--family', nargs='*', default=[], help='owning files (apply): only their members')
    ap.add_argument('--skip-family', nargs='*', default=[], help='owning files other lanes hold (apply: left out)')
    ap.add_argument('--allow-void', nargs='*', default=[],
                    help='member keys that may become void * (their installer stores unrelated objects)')
    ap.add_argument('--port', default=os.environ.get('AZURE_PORT_TREE'))
    ap.add_argument('--no-native', action='store_true')
    ap.add_argument('--root', default='.')
    ap.add_argument('--file', nargs='*', default=[])
    ap.add_argument('--out', required=True)
    ap.add_argument('--cache')
    ap.add_argument('--from-cache', help='re-aggregate a saved --cache instead of parsing the units')
    ap.add_argument('--jobs', type=int, default=4)
    args = ap.parse_args(argv)
    root = Path(args.root).resolve()
    if args.mode == 'apply':
        ALLOW_VOID.update(args.allow_void)
        port = None if args.no_native else args.port
        if port and not (Path(port) / 'tools/build.py').is_file():
            sys.exit('no native port tree at %s (use --port or --no-native)' % port)
        keys = list(args.member)
        if args.members_file:
            keys += [k.strip() for k in open(args.members_file) if k.strip() and not k.startswith('#')]
        if args.family:
            rows, _ = load_census(args.census)
            keys += [r['key'] for r in rows if r['file'] in args.family and r['verdict'] in ('candidate', 'via_local')]
        if args.skip_family:
            rows, _ = load_census(args.census)
            skip = {r['key'] for r in rows if r['file'] in args.skip_family}
            keys = [k for k in (keys or [r['key'] for r in rows if r['verdict'] in ('candidate', 'via_local')])
                    if k not in skip]
        apply_members(root, args.census, keys, Path(args.out), args.jobs, port,
                      log=lambda msg: print(msg, file=sys.stderr))
        return
    units = args.file or all_units(root)
    census(root, [] if args.from_cache else units, Path(args.out), args.jobs, args.cache, args.from_cache)


if __name__ == '__main__':
    main()
