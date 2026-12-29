#!/usr/bin/env python3
"""Family view swap: replace generated layout views (S_<addr>...) with shared game types, proven by the build graph.

    layout_swap.py plan   --family F.json --out DIR [--workers 8]
    layout_swap.py apply  --family F.json --out DIR [--workers 8] [--no-fold] [--raw-fold] [--keep-on-warning]
    layout_swap.py prove  --out DIR [--workers 8]          (after apply; reverts failing files, re-proves)
    layout_swap.py revert --out DIR --files F...           (restore files from DIR/originals)

A *family* lists the generated views that census evidence identifies as views of one real object
(tools/typing/layout_census.py `assign` writes candidate files).  family.json:

    {"groups": [{"type": "TownPositionState", "header": "shared/town_pointees.h",
                 "views": ["src/town/scene/player_home/toggle_active_scene_event.c:S_8077DC0C_1", "include/town/bar.h:S_800B0000_2"]}],
     "retype_fields": [{"header": "shared/resident_resources.h", "struct": "TownResourceContext", "field": "position",
                        "type": "TownPositionState *"}],
     "pointer_locals": true,                    (plain local copying a pointer between records)
     "pointer_sinks": true,                     (word loaded directly into a data pointer)
     "word_copies": true,                       (match both ends of a standalone opaque word copy)
     "require_anchor": true,                     (require typed flow and reject integer-sourced view pointers)
     "hold": ["src/dungeon", "include/dungeon"]} (never edit these prefixes; their users refuse the view)
A single-type file ({"type", "header", "views"}) is one group.

Every listed view V must describe the same object at the same base as its type T (delta 0).  A view is
**accepted** only when every use the compiler sees can be respelled through T without changing any access:

  - each member access through V (`p->unk_1E`, `p->unk_04.s`, `s.unk_08`, `&p->unk_10`) reaches a member of T
    at the same byte offset whose type gives the same access (cast_fold.same_access: the same canonical type;
    a plain store whose value is unused may take a same-width integer of the other signedness; a pointer store
    may move between void * and a data pointer when the value needs no cast; a pointer read whose value only
    feeds an explicit cast, a void * conversion or a truth test may take any data-pointer member).  Union
    views reached through a named member (`unk_04.s`) map leaf by leaf.  Padding members are never named;
  - when V is used with a stride or a size (`p[i]`, `p + 1`, `((V *)x)[-1]`, `sizeof(V)`, a V object or
    array), sizeof(V) == sizeof(T);
  - no use lies inside a macro expansion, and every user file is compiled by a registered recipe.
Identity evidence per view: `anchored` (a T-typed value reaches the view: a cast of a T * expression, a load
of a T * global through a byte view, a T * member, or a one-level void * local assigned from one of those),
`conflict` / `mixed` (another record reaches it, including `(V *)((W *)x)->f` where W's member f points at
another record), `shape` (layout fit only).  A refused view keeps its typedef and every use.

`apply` (one batch, many files; every touched file is snapshotted to DIR/originals first):
  1. listed struct members are retyped in their headers (views are planned afterwards, so the new member
     type is identity evidence);
  2. member names through each accepted V become T member paths (exact Clang source ranges); every other
     token V (casts, declarators, prototypes, `struct V`) becomes T; V's typedef is deleted; a file that does
     not see T includes T's header after its last #include;
  3. folding (default): a cast converting a record expression to its own type is removed (`((T *)p)->f` ->
     `p->f`); view_swap.retype then retypes `void *` / `u8 *` locals whose record casts all name T, except
     variables that hold two objects (merged views, or values that would need a cast); then folds again.
     `--raw-fold` also runs cast_fold's `*(T *)p` folds (these can change gcc 2.x alias decisions, so
     cast_wave proves them site by site instead);
  4. guards: Clang pointer-conversion warnings are counted per physical TU before and after (any rise
     restores the whole batch unless --keep-on-warning); a C file whose per-function lexical debt
     (tools/lint/debt_check) rises is restored.
`prove` refreshes ledger/layout_inline.jsonl (merged TUs), runs tools/build/affected.py prove over every
edited file (rows, modules, placement copies, image relinks), reverts the files whose recipes are not PASS
(with the edited headers whose deleted views they use) and repeats until PASS.  Commit, then `make -j8`.

Outputs under --out: decisions.jsonl (one row per view: verdict, reason, evidence, every use), summary.json,
swap.patch, swap.log, originals/, prove-N.json, prove_summary.json.
"""
from __future__ import annotations

import argparse
import collections
from concurrent.futures import ProcessPoolExecutor
import difflib
import json
from pathlib import Path
import re
import sys

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent), str(HERE.parent / 'lint')]
import cast_ast as A  # noqa: E402
import cast_fold as F  # noqa: E402
import field_census as C  # noqa: E402

GENERATED = re.compile(r'^S_(?:func_)?[0-9A-Fa-f]{8}(?:_\w+)?$')
WORK = 'build/.layout_swap'
SIZEOF_KINDS = ('UnaryExprOrTypeTraitExpr',)


# ---------------------------------------------------------------------------------------------- shared type

def shared_type(root, type_name, header):
    """{'size', 'leaves': {off: [(path, canon, size, volatile)]}} of T from a two-line synthetic TU."""
    work = Path(root) / WORK
    work.mkdir(parents=True, exist_ok=True)
    probe = work / ('probe_%s.c' % re.sub(r'\W', '_', type_name))
    probe.write_text('#include "common.h"\n#include "%s"\n%s *layout_swap_probe;\n' % (header, type_name))
    rel = probe.relative_to(root).as_posix()
    unit, error = A.clang_unit(root, rel)
    if unit is None:
        raise SystemExit('cannot parse %s: %s' % (header, error))
    key = unit.T.record(type_name)
    if not key or key not in unit.layouts:
        raise SystemExit('%s is not a complete record in %s' % (type_name, header))
    size = unit.layouts[key].get('size') or 0
    leaves = collections.defaultdict(list)
    for off in range(size):
        for path, t, _ in unit.leaves_at(key, off):
            if F.PAD.search(path):
                continue
            leaves[off].append((path, unit.canon(t), unit.size(t), unit.volatile(t)))
    return {'type': type_name, 'header': header, 'key': key, 'size': size, 'leaves': dict(leaves)}


def same_access(unit, want, have, store_only, rhs):
    """cast_fold.same_access over T's precomputed leaf (canon, size, volatile)."""
    path, h, hsize, hvol = have
    if unit.volatile(want) != hvol:
        return False, 'volatile_differs'
    w = unit.canon(want)
    if '[' in w or '[' in h:
        return (w == h, 'array_member')
    if w.endswith('*') or h.endswith('*'):
        if not (w.endswith('*') and h.endswith('*')):
            return False, 'pointer_vs_integer'
        if 'fnptr*' in (w, h):
            return (w == h and w != 'fnptr*', 'function_pointer_differs')
        if w == h:
            return True, ''
        if store_only and 'void*' in (w, h) and rhs is not None:
            value = rhs
            while value.get('kind') in ('ParenExpr', 'ImplicitCastExpr') and A.kids(value) and \
                    value.get('castKind') in (None, 'BitCast', 'NoOp'):
                value = A.kids(value)[0]
            r = unit.canon(C.qtype(value))
            if C.int_value(rhs) == 0 or r in (h, 'void*') or (h == 'void*' and r.endswith('*')):
                return True, ''
        return False, 'pointer_type_differs'
    if w.startswith('rec:') or h.startswith('rec:'):
        return (w == h, 'aggregate_differs')
    if w == h:
        return True, ''
    if store_only and unit.size(want) == hsize and hsize in (1, 2, 4) and 'float' not in (w, h):
        return True, ''
    return False, 'signedness_differs' if unit.size(want) == hsize else 'width_differs'


# ---------------------------------------------------------------------------------------------- per-TU scan

def view_keys(unit, assign):
    """{record key: 'file:name'} for the assigned views this TU declares (matched by defining file)."""
    out = {}
    names = collections.defaultdict(set)
    for spec in assign:
        file, name = spec.rsplit(':', 1)
        names[name].add(file)
    for name, files in names.items():
        key = None
        if name in unit.typedefs:
            key = unit.T.record(name)
        elif name in unit.layouts:
            key = name
        if not key or key not in unit.layouts:
            continue
        where = unit.record_files.get(key) or unit.record_files.get(name) or ''
        if where.startswith('@'):
            where = where[1:]
        hit = [f for f in files if where == f or where.endswith('/' + f) or f == where.lstrip('./')]
        if hit:
            out[key] = hit[0] + ':' + name
        elif len(files) == 1 and not where:
            out[key] = next(iter(files)) + ':' + name
    return out


def store_context(parents, node):
    outer = node
    while parents.get(id(outer)) is not None and parents[id(outer)].get('kind') == 'ParenExpr':
        outer = parents[id(outer)]
    holder = parents.get(id(outer))
    if holder is not None and holder.get('kind') == 'BinaryOperator' and holder.get('opcode') == '=' \
            and A.kids(holder)[0] is outer:
        above = parents.get(id(holder))
        return above is None or above.get('kind') in F.STATEMENT_PARENTS, A.kids(holder)[1], 'w'
    if holder is not None and (holder.get('kind') == 'CompoundAssignOperator' or (
            holder.get('kind') == 'UnaryOperator' and holder.get('opcode') in ('++', '--'))):
        return False, None, 'rw'
    if holder is not None and holder.get('kind') == 'UnaryOperator' and holder.get('opcode') == '&':
        return False, None, 'addr'
    return False, None, 'r'


def opaque_pointer_read(unit, parents, leaf):
    """True when a pointer member read is consumed only by an explicit cast, a conversion to void *, a truth
    test or a comparison with null: its pointee type is then never observed."""
    node, p = leaf, parents.get(id(leaf))
    while p is not None and (p.get('kind') == 'ParenExpr' or (p.get('kind') == 'ImplicitCastExpr'
                                                              and p.get('castKind') == 'LValueToRValue')):
        node, p = p, parents.get(id(p))
    if p is None:
        return False
    k = p.get('kind')
    if k == 'CStyleCastExpr':
        return True
    if k == 'ImplicitCastExpr':
        if p.get('castKind') == 'PointerToBoolean':
            return True
        return p.get('castKind') in ('BitCast', 'NoOp') and unit.canon(C.qtype(p)) == 'void*'
    if k == 'UnaryOperator' and p.get('opcode') == '!':
        return True
    if k == 'BinaryOperator' and p.get('opcode') in ('==', '!=', '&&', '||'):
        if p.get('opcode') in ('&&', '||'):
            return True
        other = [x for x in A.kids(p) if x is not node]
        return bool(other) and C.int_value(other[0]) == 0
    return False


def anchor_record(unit, e, flow=None):
    """Record key of the typed value underneath casts: `(V *)p` with p a `T *`, `*(void **)&g` with g a
    `T *`, `(V *)s->f` with f a `T *` member.  None when the value is untyped all the way down."""
    for _ in range(12):
        if e is None:
            return None
        k = e.get('kind')
        if k in ('ParenExpr', 'ImplicitCastExpr', 'CStyleCastExpr'):
            key = pointee_key(unit, C.qtype(e)) if k != 'CStyleCastExpr' else None
            inner = A.kids(e)[0] if A.kids(e) else None
            if k == 'ImplicitCastExpr' and key and not GENERATED.match(key):
                return key
            e = inner
            continue
        if k == 'UnaryOperator' and e.get('opcode') == '*':
            inner = A.kids(e)[0]
            # *(void **)((s8 *)&g + 0): the load of a pointer global through a byte view.
            x = inner
            while x is not None and x.get('kind') in ('ParenExpr', 'ImplicitCastExpr', 'CStyleCastExpr') \
                    or (x is not None and x.get('kind') == 'BinaryOperator' and x.get('opcode') == '+'
                        and C.int_value(A.kids(x)[1]) == 0):
                x = A.kids(x)[0] if A.kids(x) else None
            if x is not None and x.get('kind') == 'UnaryOperator' and x.get('opcode') == '&':
                return pointee_key(unit, C.qtype(A.kids(x)[0]))
            return None
        if flow and k == 'DeclRefExpr':
            got = flow.get((e.get('referencedDecl') or {}).get('id'))
            if got and len(got) == 1:
                return next(iter(got))
        return pointee_key(unit, C.qtype(e))
    return None


def variable_flow(unit, nodes):
    """{variable decl id: {record keys}}: one-level flow of typed values into untyped pointer variables."""
    flow = collections.defaultdict(set)
    for node, parent in nodes:
        k = node.get('kind')
        if k == 'VarDecl' and node.get('init') and A.kids(node):
            var, value = node.get('id'), A.kids(node)[-1]
            t = C.qtype(node)
        elif k == 'BinaryOperator' and node.get('opcode') == '=':
            lhs = A.strip_parens(A.kids(node)[0])
            if lhs.get('kind') != 'DeclRefExpr':
                continue
            var, value = (lhs.get('referencedDecl') or {}).get('id'), A.kids(node)[1]
            t = C.qtype(lhs)
        else:
            continue
        r = unit.canon(t)
        if not (r == 'void*' or r.endswith('*') and r[:-1] in A.BYTE_POINTEES):
            continue
        got = anchor_record(unit, value)
        flow[var].add(got)
    return {v: {g for g in gs if g} for v, gs in flow.items() if None not in gs}


def pointee_key(unit, t):
    """Record key of a pointer-to-record type, complete or not."""
    r = unit.T.resolve(t)
    if not r.endswith('*') or r.endswith('**'):
        return None
    return unit.T.record(t)


def pointer_sink(unit, parents, leaf, candidates):
    """An integer view immediately converted back to the stored data pointer.

    Accept only a full-width read and direct pointer conversion. On this
    target both have the same representation. No integer value is observed
    and the new member needs no integer conversion. Never infer a record
    from this access alone.
    """
    t = C.qtype(leaf)
    if unit.volatile(t) or unit.canon(t) not in ('int', 'unsigned int') or unit.size(t) != 4:
        return None
    consumer = parents.get(id(leaf))
    while consumer and (consumer.get('kind') == 'ParenExpr' or consumer.get('castKind') == 'LValueToRValue'):
        consumer = parents.get(id(consumer))
    if not consumer or consumer.get('castKind') != 'IntegralToPointer' or A.in_macro(consumer):
        return None
    target = unit.canon(C.qtype(consumer))
    if not target.endswith('*') or target.startswith('fnptr') or unit.size(C.qtype(consumer)) != 4:
        return None
    for have in candidates:
        if have[1] in ('void*', target) and have[2] == 4 and not have[3]:
            return have
    return None


def pointer_local(unit, parents, sources, decl, refs, file):
    """A plain word relaying one view's pointer fields to void pointers.

    Every write must be a standalone load of a matched field. Reject any
    other observation of the word, including passing its address. Return
    edits only for a complete chain in one source file.
    """
    stmt = parents.get(id(decl)) or {}
    text = unit.text(file)
    span = A.node_range(decl, text)
    if not span or stmt.get('kind') != 'DeclStmt' or len(A.kids(stmt)) != 1 or A.kids(decl) or \
            decl.get('storageClass') or unit.volatile(C.qtype(decl)) or unit.size(C.qtype(decl)) != 4:
        return None
    name = decl['name']
    if not re.fullmatch(r'(?:s32|u32|int|unsigned int)\s+' + re.escape(name), text[span[0]:span[1]]):
        return None
    edits = [(*span, 'void *' + name)]
    writes, reads = [], 0
    for ref in refs:
        if A.in_macro(ref):
            return None
        p = parents.get(id(ref)) or {}
        if p.get('castKind') == 'LValueToRValue':
            use = parents.get(id(p)) or {}
            if use.get('castKind') != 'IntegralToPointer' or unit.canon(C.qtype(use)) != 'void*' or A.in_macro(use):
                return None
            reads += 1
            continue
        if p.get('kind') != 'BinaryOperator' or p.get('opcode') != '=' or A.kids(p)[0] is not ref or \
                (parents.get(id(p)) or {}).get('kind') != 'CompoundStmt' or A.in_macro(p):
            return None
        rhs = A.strip_parens(A.kids(p)[1])
        if rhs.get('kind') == 'CStyleCastExpr' and rhs.get('castKind') == 'NoOp':
            outer, inner = A.node_range(rhs, text), A.node_range(A.kids(rhs)[0], text)
            if not outer or not inner or not re.fullmatch(r'\(\s*(?:s32|u32|int|unsigned int)\s*\)\s*',
                                                         text[outer[0]:inner[0]]):
                return None
            edits.append((outer[0], inner[0], ''))
            rhs = A.kids(rhs)[0]
        source = sources.get(id(A.strip_implicit(rhs)))
        if not source or source['file'] != file or unit.canon(C.qtype(rhs)) != unit.canon(C.qtype(decl)):
            return None
        writes.append(source)
    if reads and len({w['view'] for w in writes}) == 1:
        return writes, [(s, e, text[s:e], new) for s, e, new in edits]


def resolve_pointer_locals(unit, nodes, parents, sources, rel):
    refs = collections.defaultdict(list)
    for n, _ in nodes:
        if n.get('kind') == 'DeclRefExpr':
            refs[(n.get('referencedDecl') or {}).get('id')].append(n)
    for decl, _ in nodes:
        if decl.get('kind') != 'VarDecl' or not decl.get('name'):
            continue
        file = decl.get('_f') or rel
        if file != rel or unit.canon(C.qtype(decl)) not in ('int', 'unsigned int'):
            continue
        result = pointer_local(unit, parents, sources, decl, refs[decl['id']], file)
        if result:
            writes, edits = result
            for w in writes:
                w.update(ok=True, pointer_local=decl['name'])
                w.pop('why')
            writes[0]['local_edits'] = edits


def word_copy_peer(unit, parents, leaf, keys, assign):
    """Recognize only a direct, unused void-pointer copy between two typed bases.

    On this target a data pointer occupies a word. Neither operand interprets
    that word as a pointer. The two new accesses must use the same integer
    member of the same record, and both views must be replaced together.
    """
    node = leaf
    p = parents.get(id(node))
    while p and (p.get('kind') == 'ParenExpr' or p.get('castKind') == 'LValueToRValue'):
        node, p = p, parents.get(id(p))
    if not p or p.get('kind') != 'BinaryOperator' or p.get('opcode') != '=' or A.in_macro(p):
        return None
    if (parents.get(id(p)) or {}).get('kind') != 'CompoundStmt':
        return None
    specs = []
    for operand in A.kids(p):
        member = A.strip_implicit(operand)
        t = C.qtype(member)
        if member.get('kind') != 'MemberExpr' or not member.get('isArrow') or A.in_macro(member) or \
                unit.canon(t) != 'void*' or unit.size(t) != 4 or unit.volatile(t):
            return None
        cast = A.strip_parens(A.kids(member)[0])
        if cast.get('kind') != 'CStyleCastExpr' or A.in_macro(cast):
            return None
        key = unit.record_of_pointer(C.qtype(cast))
        if key not in keys:
            return None
        spec = keys[key]
        base = A.strip_implicit(A.kids(cast)[0])
        if base.get('kind') != 'DeclRefExpr' or unit.record_of_pointer(C.qtype(base)) != unit.T.record(assign[spec]):
            return None
        specs.append((spec, A.member_offset(unit, key, member.get('name')), member is leaf))
    (left, lo, lhs), (right, ro, rhs) = specs
    if lhs == rhs or lo is None or lo != ro or assign[left] != assign[right]:
        return None
    return right if lhs else left


def guard_word_copies(decisions):
    """A refused partner invalidates the whole connected set of copies."""
    accepted = {d['view'] for d in decisions if d['accepted'] and d['evidence'] == 'anchored'}
    while True:
        changed = False
        for d in decisions:
            if d['accepted'] and any('copy_peer' in u and (u['copy_peer'] not in accepted or d['view'] not in accepted)
                                     for u in d['uses']):
                d.update(accepted=False, reason='incomplete_word_copy')
                accepted.discard(d['view'])
                changed = True
        if not changed:
            return


def scan_tu(args):
    root, rel, recipe, assign, files, shareds = args
    try:
        unit, error = A.clang_unit(root, rel, recipe)
    except Exception as exc:
        return {'tu': rel, 'error': str(exc)[-300:], 'uses': [], 'sees': {}}
    if unit is None:
        return {'tu': rel, 'error': error, 'uses': [], 'sees': {}}
    keys = view_keys(unit, assign)
    uses = []
    leaves_of = {t: {int(k): v for k, v in info['leaves'].items()} for t, info in shareds.items()}
    present = {n.get('_f') for n, _ in A.walk(unit.tree) if n.get('_f')} | {rel}
    sees = {f: sorted(t for t in shareds if t in unit.typedefs) for f in files if f in present}
    nodes = []
    for node, parent in A.walk(unit.tree):
        nodes.append((node, parent))
    parents = {id(n): p for n, p in nodes}
    sources = {}
    flow = variable_flow(unit, nodes)
    for node, parent in nodes:
        k = node.get('kind')
        f = node.get('_f') or rel
        if f not in files:
            continue
        if k in ('CStyleCastExpr', 'ImplicitCastExpr') and node.get('castKind') == 'IntegralToPointer':
            # A later typed assignment cannot justify an earlier integer
            # held in the same view pointer. NullToPointer is distinct.
            key = unit.record_of_pointer(C.qtype(node))
            if key in keys:
                uses.append({'view': keys[key], 'file': f, 'line': node.get('_l'), 'kind': 'integer_source'})
        elif k == 'MemberExpr':
            base = A.kids(node)[0]
            bt = C.qtype(base)
            key = unit.record_of_pointer(bt) if node.get('isArrow') else unit.T.record(bt)
            if key not in keys:
                continue
            view = keys[key]
            off = A.member_offset(unit, key, node.get('name'))
            if off is None:
                uses.append({'view': view, 'file': f, 'line': node.get('_l'), 'kind': 'member', 'ok': False,
                             'why': 'member_offset_unknown'})
                continue
            leaf, p, chain = node, parents.get(id(node)), [node]
            while p is not None and p.get('kind') == 'MemberExpr' and not p.get('isArrow') and A.kids(p)[0] is leaf:
                inner = unit.T.record(C.qtype(leaf))
                sub = A.member_offset(unit, inner, p.get('name')) if inner else None
                if sub is None:
                    break
                off += sub
                leaf, p = p, parents.get(id(p))
                chain.append(leaf)
            text = unit.text(f)
            rec = {'view': view, 'file': f, 'line': leaf.get('_l'), 'kind': 'member', 'offset': off,
                   'leaf_type': C.qtype(leaf), 'old_path': '.'.join(n.get('name') for n in chain)}
            if A.in_macro(leaf) or A.in_macro(node):
                uses.append(dict(rec, ok=False, why='macro'))
                continue
            first = A.node_range(node, text)
            rng = A.node_range(leaf, text)
            if rng is None or first is None:
                uses.append(dict(rec, ok=False, why='source_range_unavailable'))
                continue
            # The first member name ends where its MemberExpr ends; the chain ends at the leaf.
            start, end = first[1] - len(node.get('name')), rng[1]
            old = text[start:end]
            if re.sub(r'\s+', '', old) != rec['old_path']:
                uses.append(dict(rec, ok=False, why='member_text_mismatch'))
                continue
            store_only, rhs, rw = store_context(parents, leaf)
            cands = leaves_of[assign[view]].get(off, [])
            chosen, why = None, 'no_member_at_offset' if not cands else None
            for exact in (True, False):
                for have in cands:
                    ok, reason = same_access(unit, C.qtype(leaf), have, store_only and not exact, rhs)
                    if ok:
                        chosen = have
                        break
                    why = why or reason
                if chosen:
                    break
            if chosen is None and rw == 'r' and unit.T.resolve(C.qtype(leaf)).endswith('*') \
                    and opaque_pointer_read(unit, parents, leaf):
                # The read value only feeds an explicit cast or a void * conversion: any data-pointer member
                # at the same offset gives the same load and the same converted value.
                for have in cands:
                    if have[1].endswith('*') and have[1] != 'fnptr*' and not have[3] \
                            and unit.T.resolve(C.qtype(leaf)) != 'fnptr*':
                        chosen = have
                        break
            if chosen is None and rw == 'r' and shareds[assign[view]].get('pointer_sinks'):
                chosen = pointer_sink(unit, parents, leaf, cands)
                if chosen:
                    rec['pointer_sink'] = True
            if chosen is None and shareds[assign[view]].get('word_copies') and leaf is node:
                peer = word_copy_peer(unit, parents, leaf, keys, assign)
                if peer:
                    chosen = next((h for h in cands if h[1] in ('int', 'unsigned int') and h[2] == 4 and not h[3]), None)
                    if chosen:
                        rec['copy_peer'] = peer
            if chosen is None:
                refused = dict(rec, rw=rw, ok=False, why=why or 'no_exact_member')
                uses.append(refused)
                if rw == 'r' and shareds[assign[view]].get('pointer_locals') and leaf is node and \
                        unit.canon(C.qtype(leaf)) in ('int', 'unsigned int') and not unit.volatile(C.qtype(leaf)) \
                        and unit.size(C.qtype(leaf)) == 4:
                    field = next((h for h in cands if h[1] == 'void*' and h[2] == 4 and not h[3]), None)
                    if field:
                        refused.update(start=start, end=end, old=old, new=field[0])
                        sources[id(leaf)] = refused
                continue
            uses.append(dict(rec, rw=rw, ok=True, start=start, end=end, old=old, new=chosen[0]))
        elif k == 'CStyleCastExpr' and unit.record_of_pointer(C.qtype(node)) in keys:
            view = keys[unit.record_of_pointer(C.qtype(node))]
            got = anchor_record(unit, A.kids(node)[0], flow)
            if got and got not in keys:
                uses.append({'view': view, 'file': f, 'line': node.get('_l'), 'kind': 'anchor',
                             'anchor': _type_name(unit, got)})
            inner = A.kids(node)[0]
            while inner.get('kind') in ('ParenExpr', 'ImplicitCastExpr') and A.kids(inner):
                inner = A.kids(inner)[0]
            if inner.get('kind') == 'MemberExpr' and inner.get('isArrow'):
                bkey = unit.record_of_pointer(C.qtype(A.kids(inner)[0]))
                if bkey in keys:
                    # (V *)((W *)x)->f: the object f points at.  Under W's shared type, f's declared pointee
                    # is the evidence (a self link keeps one identity; another record is a second object).
                    off = A.member_offset(unit, bkey, inner.get('name'))
                    pointee = None
                    for have in leaves_of[assign[keys[bkey]]].get(off, []) if off is not None else []:
                        if have[1].startswith('rec:') and have[1].endswith('*') and not have[1].endswith('**'):
                            pointee = have[1][4:-1]
                    uses.append({'view': view, 'file': f, 'line': node.get('_l'), 'kind': 'anchor',
                                 'anchor': pointee or ('<pointee of %s+%s>' % (assign[keys[bkey]], off))})
        elif (k == 'VarDecl' and A.kids(node) and node.get('init')) or (
                k == 'BinaryOperator' and node.get('opcode') == '='):
            lhs_t = C.qtype(node) if k == 'VarDecl' else C.qtype(A.kids(node)[0])
            key = unit.record_of_pointer(lhs_t)
            if key in keys:
                got = anchor_record(unit, A.kids(node)[-1], flow)
                if got and got not in keys:
                    uses.append({'view': keys[key], 'file': f, 'line': node.get('_l'), 'kind': 'anchor',
                                 'anchor': _type_name(unit, got)})
            if k == 'VarDecl':
                t = C.qtype(node)
                r = unit.T.resolve(t)
                key = unit.T.record(t)
                if key in keys and not r.endswith('*'):
                    uses.append({'view': keys[key], 'file': f, 'line': node.get('_l'), 'kind': 'size',
                                 'size': unit.layouts[key].get('size')})
        elif k in SIZEOF_KINDS:
            t = (node.get('argType') or {}).get('qualType') or ''
            key = unit.T.record(t) if t else None
            if key in keys and not unit.T.resolve(t).endswith('*'):
                uses.append({'view': keys[key], 'file': f, 'line': node.get('_l'), 'kind': 'size',
                             'size': unit.layouts[key].get('size')})
        elif k in ('BinaryOperator', 'ArraySubscriptExpr', 'UnaryOperator', 'CompoundAssignOperator'):
            if k == 'BinaryOperator' and node.get('opcode') not in ('+', '-'):
                continue
            if k == 'UnaryOperator' and node.get('opcode') == '*':
                # `*(V *)p` read or written as a whole object (a struct copy): its size is V's
                t = C.qtype(node)
                key = unit.T.record(t) if t else None
                if key in keys and not unit.T.resolve(t).endswith('*'):
                    uses.append({'view': keys[key], 'file': f, 'line': node.get('_l'), 'kind': 'size',
                                 'size': unit.layouts[key].get('size')})
                continue
            if k == 'UnaryOperator' and node.get('opcode') not in ('++', '--'):
                continue
            for x in A.kids(node)[:2]:
                key = unit.record_of_pointer(C.qtype(x))
                if key in keys:
                    uses.append({'view': keys[key], 'file': f, 'line': node.get('_l'), 'kind': 'size',
                                 'size': unit.layouts[key].get('size')})
        elif k in ('VarDecl', 'FieldDecl'):
            t = C.qtype(node)
            r = unit.T.resolve(t)
            key = unit.T.record(t)
            if key in keys and not r.endswith('*'):
                uses.append({'view': keys[key], 'file': f, 'line': node.get('_l'), 'kind': 'size',
                             'size': unit.layouts[key].get('size')})
    if sources:
        resolve_pointer_locals(unit, nodes, parents, sources, rel)
    sizes = {spec: unit.layouts[key].get('size') for key, spec in keys.items()}
    return {'tu': rel, 'error': error, 'uses': uses, 'sees': sees, 'sizes': sizes}


def _type_name(unit, key):
    """Typedef name of a record key when one exists (anonymous records), else the key."""
    if key.startswith('@'):
        for name, t in unit.typedefs.items():
            if unit.T.record(name) == key:
                return name
    return key


# ---------------------------------------------------------------------------------------------- planning

TOKEN = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|\b(?:struct\s+|union\s+)?([A-Za-z_]\w*)\b',
                   re.S)


def files_naming(root, names):
    """{name: [files]} over src/**/*.c and include/**/*.h by token (comments and literals skipped)."""
    want = set(names)
    out = collections.defaultdict(list)
    pattern = re.compile(r'\b(' + '|'.join(sorted(map(re.escape, want))) + r')\b') if want else None
    for top, glob in (('src', '*.c'), ('include', '*.h')):
        for p in sorted((Path(root) / top).rglob(glob)):
            if p.is_symlink() or p.stat().st_size > 4 * 1024 * 1024:
                continue
            text = p.read_text(errors='replace')
            hits = set(pattern.findall(text)) if pattern else set()
            for name in hits:
                out[name].append(p.relative_to(root).as_posix())
    return out


def load_family(root, family):
    """(assign {'file:name': type}, shareds {type: layout}) from a single- or multi-type family file."""
    shareds, assign = {}, {}
    groups = family['groups'] if 'groups' in family else [family]
    for g in groups:
        if g['type'] not in shareds:
            shareds[g['type']] = shared_type(root, g['type'], g['header'])
        for spec in g['views']:
            assign[spec] = g['type']
    for info in shareds.values():
        info['word_copies'] = family.get('word_copies', False)
        info['pointer_locals'] = family.get('pointer_locals', False)
        info['pointer_sinks'] = family.get('pointer_sinks', False)
    return assign, shareds


def view_files(root, spec, naming):
    """Files where view `spec` is the visible definition: its own file, plus (for a header view) every file
    naming it that does not define a same-named view of its own."""
    file, name = spec.rsplit(':', 1)
    if file.endswith('.c'):
        return [file]
    out = [file]
    for g in naming.get(name, []):
        if g == file:
            continue
        if typedef_span((Path(root) / g).read_text(errors='replace'), name) is None:
            out.append(g)
    return out


def plan(root, family, workers):
    import layout_compile_identity as L  # noqa: F401  (physical_for needs it importable)
    assign, shareds = load_family(root, family)
    naming = files_naming(root, {spec.rsplit(':', 1)[1] for spec in assign})
    vfiles = {spec: view_files(root, spec, naming) for spec in assign}
    files = sorted({f for fs in vfiles.values() for f in fs})
    src_files = [f for f in files if f.startswith('src/')]
    tus, _ = F.physical_for(root, src_files)
    module_text = {tu: (Path(root) / tu).read_text(errors='replace') for tu in tus if tu not in src_files}
    covered = {f for f in src_files if f in tus or any(Path(f).name in t for t in module_text.values())}
    jobs = [(str(root), tu, recipe, assign, files, shareds) for tu, recipe in sorted(tus.items())]
    with ProcessPoolExecutor(max_workers=max(1, workers)) as ex:
        results = list(ex.map(scan_tu, jobs, chunksize=2))
    errors = [(r['tu'], r['error']) for r in results if r['error']]
    by_view = collections.defaultdict(list)
    sees = collections.defaultdict(set)
    sizes = {}
    for r in results:
        for u in r['uses']:
            by_view[u['view']].append(u)
        for f, s in r['sees'].items():
            sees[f].update(s)
        sizes.update(r.get('sizes', {}))
    decisions = []
    for spec, t in sorted(assign.items()):
        file, name = spec.rsplit(':', 1)
        used = by_view.get(spec, [])
        size = shareds[t]['size']
        reason = None
        if file not in naming.get(name, []):
            reason = 'view_not_found'
        elif any(f.startswith('include/') and f != file for f in vfiles[spec]):
            reason = 'named_in_other_header'
        elif any(f.startswith('src/') and f not in covered for f in vfiles[spec]):
            reason = 'uncompiled_user'
        elif spec not in sizes:
            reason = 'not_seen_by_compiler'
        elif family.get('hold') and any(f.startswith(tuple(family['hold'])) for f in vfiles[spec]):
            reason = 'held_user'
        bad = [u for u in used if u['kind'] == 'member' and not u['ok']]
        if not reason and bad:
            reason = 'member:%s@%s' % (bad[0]['why'], hex(bad[0].get('offset', -1)))
        if not reason and any(u['kind'] == 'size' for u in used) and sizes.get(spec) != size:
            reason = 'size_%s_vs_%s' % (sizes.get(spec), size)
        anchors = collections.Counter(u['anchor'] for u in used if u['kind'] == 'anchor')
        evidence = 'anchored' if anchors.get(t) and len(anchors) == 1 else (
            'conflict' if anchors and t not in anchors else ('mixed' if len(anchors) > 1 else 'shape'))
        needs_anchor = family.get('require_anchor') or any(
            u.get('pointer_sink') or u.get('pointer_local') or u.get('copy_peer') for u in used)
        if not reason and needs_anchor and any(u['kind'] == 'integer_source' for u in used):
            reason = 'integer_pointer_source'
        if not reason and needs_anchor and evidence != 'anchored':
            reason = 'identity_' + evidence
        decisions.append({'view': spec, 'name': name, 'file': file, 'type': t, 'accepted': reason is None,
                          'evidence': evidence, 'anchors': dict(anchors),
                          'reason': reason, 'files': vfiles[spec],
                          'members': sum(1 for u in used if u['kind'] == 'member'),
                          'size_uses': sum(1 for u in used if u['kind'] == 'size'), 'size': sizes.get(spec),
                          'uses': used})
    guard_word_copies(decisions)
    return shareds, decisions, {f: sorted(s) for f, s in sees.items()}, errors, files


# ---------------------------------------------------------------------------------------------- applying

def typedef_span(text, name):
    """(start, end) of `typedef struct|union [name] { ... } name;  /* comment */\\n` (or an alias typedef)."""
    for m in re.finditer(r'typedef\s+(?:struct|union)\s+(?:%s\s*)?\{' % re.escape(name), text):
        depth, i = 0, m.end() - 1
        while i < len(text):
            c = text[i]
            if c == '/' and text.startswith('/*', i):
                i = text.find('*/', i) + 2
                continue
            if c == '{':
                depth += 1
            elif c == '}':
                depth -= 1
                if depth == 0:
                    break
            i += 1
        tail = re.match(r'\s*%s\s*;[ \t]*(?:/\*.*?\*/)?[ \t]*\n?' % re.escape(name), text[i + 1:], re.S)
        if tail:
            start = text.rfind('\n', 0, m.start()) + 1
            return start, i + 1 + tail.end()
    m = re.search(r'^[ \t]*typedef\s+(?:struct\s+|union\s+)?\w+\s+%s\s*;[^\n]*\n' % re.escape(name), text, re.M)
    if m:
        return m.start(), m.end()
    return None


def rename_tokens(text, name, new):
    def sub(m):
        if m.group(1) == name:
            return new
        return m.group(0)
    return TOKEN.sub(sub, text)


def drop_forward_declaration(text, name):
    """A forward declaration `struct V;` goes with V in every file that has one (renaming it would leave a bare
    `T;`, an empty declaration)."""
    return re.sub(r'^[ \t]*(?:struct|union)\s+%s\s*;[ \t]*\n' % re.escape(name), '', text, flags=re.M)


def add_include(text, header):
    line = '#include "%s"\n' % header
    if line in text:
        return text
    last = None
    for m in re.finditer(r'^#include[^\n]*\n', text, re.M):
        last = m
    if last is None:
        return line + text
    return text[:last.end()] + line + text[last.end():]


def apply(root, shareds, decisions, sees, out):
    root = Path(root)
    accepted = [d for d in decisions if d['accepted']]
    member_edits = collections.defaultdict(dict)
    for d in accepted:
        for u in d['uses']:
            if u['kind'] == 'member':
                member_edits[u['file']][(u['start'], u['end'])] = (u['old'], u['new'])
                for s, e, old, new in u.get('local_edits', []):
                    member_edits[u['file']][(s, e)] = (old, new)
    touched = sorted({f for d in accepted for f in d['files']})
    originals = {f: (root / f).read_text() for f in touched}
    for f in touched:
        text = originals[f]
        for (s, e), (old, new) in sorted(member_edits.get(f, {}).items(), reverse=True):
            if text[s:e] != old:
                raise SystemExit('stale member range %s:%d' % (f, s))
            text = text[:s] + new + text[e:]
        visible = [d for d in accepted if f in d['files']]
        for d in visible:
            if d['file'] == f:
                span = typedef_span(text, d['name'])
                if span:
                    text = text[:span[0]] + text[span[1]:]
            text = drop_forward_declaration(text, d['name'])
        for d in visible:
            text = rename_tokens(text, d['name'], d['type'])
        # A header must see T on its own; a C file when its TU did not already declare T.
        for t in sorted({d['type'] for d in visible}):
            header = shareds[t]['header']
            own = f == 'include/' + header
            if text != originals[f] and not own and (f.startswith('include/') or t not in sees.get(f, [])) \
                    and not _sees_through_include(root, text, header):
                text = add_include(text, header)
        (root / f).write_text(text)
    return originals


def _sees_through_include(root, text, header):
    return ('"%s"' % header) in text


# ---------------------------------------------------------------------------------------------- folding

def redundant_casts_tu(args):
    root, rel, recipe, files, tnames = args
    unit, error = A.clang_unit(root, rel, recipe)
    if unit is None:
        return {'tu': rel, 'error': error, 'edits': []}
    edits = []
    for f, fn in unit.functions(set(files)):
        text = unit.text(f)
        for node, parent in A.walk(fn):
            if node.get('kind') != 'CStyleCastExpr':
                continue
            target = C.qtype(node)
            wanted = {unit.T.record(t) for t in tnames} - {None}
            if unit.T.record(target) is None or unit.T.record(target) not in wanted or \
                    not unit.T.resolve(target).endswith('*') or unit.T.resolve(target).endswith('**'):
                continue
            op = A.kids(node)[0]
            inner = A.strip_parens(op if op.get('kind') != 'ImplicitCastExpr' or op.get('castKind') != 'NoOp'
                                   else A.kids(op)[0])
            inner = A.strip_implicit(inner) if inner.get('kind') == 'ImplicitCastExpr' and \
                inner.get('castKind') == 'LValueToRValue' else inner
            if unit.canon(C.qtype(inner)) != unit.canon(target) or not A.pure(inner) or A.in_macro(node):
                continue
            # ((T *)p)->f  /  (T *)p : drop the cast; keep grouping only where needed.
            rng = A.node_range(node, text)
            irng = A.node_range(inner, text)
            if rng is None or irng is None:
                continue
            outer = node
            p = parent
            if p is not None and p.get('kind') == 'ParenExpr':
                prng = A.node_range(p, text)
                if prng and inner.get('kind') in A.POSTFIX_KINDS:
                    rng = prng
            new = text[irng[0]:irng[1]]
            if inner.get('kind') not in A.POSTFIX_KINDS:
                new = '(' + new + ')'
            edits.append({'file': f, 'start': rng[0], 'end': rng[1], 'old': text[rng[0]:rng[1]], 'new': new,
                          'line': node.get('_l')})
    return {'tu': rel, 'error': error, 'edits': edits}


def fold(root, files, tnames, workers):
    src = [f for f in files if f.startswith('src/')]
    tus, _ = F.physical_for(root, src)
    jobs = [(str(root), tu, recipe, src, tnames) for tu, recipe in sorted(tus.items())]
    edits = collections.defaultdict(dict)
    with ProcessPoolExecutor(max_workers=max(1, workers)) as ex:
        for r in ex.map(redundant_casts_tu, jobs, chunksize=2):
            for e in r['edits']:
                edits[e['file']][(e['start'], e['end'])] = e
    done = 0
    for f, es in edits.items():
        text = (Path(root) / f).read_text()
        last = None
        for (s, e), ed in sorted(es.items(), reverse=True):
            if last is not None and e > last:
                continue  # nested in an edit already applied
            if text[s:e] != ed['old']:
                continue
            text = text[:s] + ed['new'] + text[e:]
            last = s
            done += 1
        (Path(root) / f).write_text(text)
    return done


# ---------------------------------------------------------------------------------------------- field retype

def retype_field(root, spec):
    """Retype one pointer member of a shared struct in its header: {"header", "struct", "field", "type"}.
    Returns the header path edited, or raises when the member is not a single plain pointer declaration."""
    path = Path(root) / 'include' / spec['header']
    text = path.read_text()
    m = re.search(r'typedef\s+struct\s+(?:%s\s*)?\{' % re.escape(spec['struct']), text)
    if not m:
        raise SystemExit('struct %s not found in %s' % (spec['struct'], spec['header']))
    close = m.end()
    depth = 1
    while depth and close < len(text):
        depth += {'{': 1, '}': -1}.get(text[close], 0)
        close += 1
    body = text[m.end():close]
    member = re.compile(r'^(?P<lead>[ \t]*(?:/\*[^\n]*?\*/[ \t]*)?)(?P<type>(?:struct\s+)?[A-Za-z_]\w*\s*\*+)\s*'
                        r'(?P<name>%s)\s*;' % re.escape(spec['field']), re.M)
    hits = list(member.finditer(body))
    if len(hits) != 1:
        raise SystemExit('member %s.%s: %d plain pointer declarations' % (spec['struct'], spec['field'], len(hits)))
    h = hits[0]
    new_type = spec['type'].strip()
    new_type = new_type if new_type.endswith('*') else new_type + ' *'
    old_type = h.group('type')
    body = body[:h.start('type')] + new_type + body[h.end('type'):]
    path.write_text(text[:m.end()] + body + text[close:])
    spec['old_type'] = old_type
    return 'include/' + spec['header']


def dependents(root, header):
    """src/ files whose production recipe closure contains `header` (tools/build/affected.Graph)."""
    sys.path.insert(0, str(Path(root) / 'tools' / 'build'))
    import affected
    g = affected.Graph(root)
    out = set()
    for rid in g.by_dep().get(g.real(header), ()):
        src = g.own_source(g.recipes[rid])
        if src and src.startswith('src/'):
            out.add(src)
    return sorted(out)


# ---------------------------------------------------------------------------------------------- warning guard

WARNINGS = ['-Wincompatible-pointer-types', '-Wint-conversion', '-Wincompatible-pointer-types-discards-qualifiers',
            '-Wpointer-sign', '-Wincompatible-function-pointer-types']


def warning_count_tu(args):
    """Pointer-conversion warnings Clang reports for one physical TU (types the swap could disturb)."""
    root, rel, recipe = args
    import subprocess
    cmd = [C.CLANG, '--target=mipsel-unknown-none', '-fsyntax-only', '-ferror-limit=0', '-Wno-everything',
           *WARNINGS, '-I', 'include']

    def run(source):
        res = subprocess.run(cmd + [str(source)], cwd=root, capture_output=True, text=True, errors='replace')
        lines = [l for l in res.stderr.splitlines() if ' warning: ' in l or ' error: ' in l]
        return {'warnings': sum(' warning: ' in l for l in lines), 'errors': sum(' error: ' in l for l in lines)}
    if recipe and 'slus_unit' in recipe:
        import tempfile
        import layout_compile_identity as L
        with tempfile.TemporaryDirectory(prefix='layout-swap-', dir=Path(root) / 'build_ovl') as td:
            with L.compilation_input(root, rel, recipe, Path(td)) as source:
                return rel, run(source)
    return rel, run(rel)


def warning_counts(root, files, workers):
    tus, _ = F.physical_for(root, [f for f in files if f.startswith('src/')])
    with ProcessPoolExecutor(max_workers=max(1, workers)) as ex:
        return dict(ex.map(warning_count_tu, [(str(root), tu, r) for tu, r in sorted(tus.items())]))


def disjoint_plans(plans):
    """view_swap.retype plans whose edits do not overlap an earlier plan in the same file."""
    taken, out = collections.defaultdict(list), []
    for p in plans:
        spans = sorted({(a, b) for a, b, _ in p['edits']})
        if any(b > c for (a, b), (c, d) in zip(spans, spans[1:])):
            continue  # the plan's own edits nest (a value cast inside a removed cast): leave it
        if any(a < d and c < b for a, b in spans for c, d in taken[p['file']]):
            continue
        taken[p['file']].extend(spans)
        out.append(p)
    return out


# ---------------------------------------------------------------------------------------------- proof

def refresh_layout_inline(root, log):
    """Merged (LL7) TUs: re-map ledger/layout_inline.jsonl member extents to the edited text (placement copies
    are projected from them), exactly as sig_txn does before its proof."""
    import subprocess
    res = subprocess.run(['nice', '-n', '10', sys.executable, 'tools/typing/refresh_layout_inline.py', '--root', '.',
                          '--base', 'HEAD'], cwd=root, capture_output=True, text=True)
    if res.returncode:
        raise RuntimeError('refresh_layout_inline failed: ' + (res.stderr or res.stdout)[-800:])
    log('layout_inline: ' + (res.stdout.strip().splitlines() or [''])[-1][:160])


def prove_batch(root, out, workers, log, rounds=4):
    """affected.py prove over every file this batch edited; files whose own recipes (or placement copies) are
    not PASS go back to their original text and the rest is proved again.  Returns the final report."""
    import subprocess
    orig_dir = out / 'originals'
    originals = {p.relative_to(orig_dir).as_posix(): p.read_text() for p in orig_dir.rglob('*') if p.is_file()}
    reverted = []
    report = {}
    for r in range(rounds):
        edited = sorted(f for f, t in originals.items() if (root / f).read_text() != t)
        if not edited:
            log('nothing left to prove')
            return {'verdict': 'EMPTY', 'reverted': reverted}
        refresh_layout_inline(root, log)
        path = out / ('prove-%d.json' % r)
        cmd = ['nice', '-n', '10', sys.executable, 'tools/build/affected.py', 'prove', '--root', '.',
               '--workers', str(workers), '--json', str(path), *edited]
        res = subprocess.run(cmd, cwd=root, capture_output=True, text=True)
        (out / 'prove.log').open('a').write(res.stdout[-6000:] + res.stderr[-3000:])
        report = json.loads(path.read_text()) if path.is_file() else {'verdict': 'ERROR', 'recipes': {}}
        log('proof round %d: %s %s' % (r, report.get('verdict'), report.get('counts')))
        if report.get('verdict') == 'PASS':
            report['reverted'] = reverted
            return report
        bad = {v.get('owner') or v.get('source') for v in report.get('recipes', {}).values()
               if v.get('verdict') != 'PASS'}
        culprits = sorted(f for f in bad if f in edited)
        if not culprits:
            log('failures outside edited sources (header effect): %s' % sorted(bad)[:5])
            break
        # A reverted C file needs the views its edited headers deleted: revert those headers with it.
        for f in list(culprits):
            for inc in re.findall(r'^[ \t]*#[ \t]*include[ \t]*"([^"]+)"', originals[f], re.M):
                h = 'include/' + inc
                if h in edited and h not in culprits and any(
                        d.strip() for d in [originals[h]] if typedef_span(originals[h], 'S_') is None):
                    if any(re.search(r'\b%s\b' % re.escape(n), originals[f])
                           for n in re.findall(r'\}\s*(S_\w+)\s*;', originals[h])):
                        culprits.append(h)
        for f in culprits:
            (root / f).write_text(originals[f])
        reverted.extend(culprits)
        log('reverted %d files: %s' % (len(culprits), culprits[:8]))
    report['reverted'] = reverted
    return report


# ---------------------------------------------------------------------------------------------- debt guard

def debt(rel, text):
    import debt_check as D
    return {k: dict(v['counts']) for k, v in D.analyze(rel, text)['scopes'].items()}


def debt_rises(before, after):
    """Per function, every class whose count rises: {function: {class: [before, after]}} plus the falls beside."""
    out = {}
    for k, c in after.items():
        up = {cls: [before.get(k, {}).get(cls, 0), n] for cls, n in c.items() if n > before.get(k, {}).get(cls, 0)}
        if up:
            down = {cls: [n, c.get(cls, 0)] for cls, n in before.get(k, {}).items() if c.get(cls, 0) < n}
            out[k] = dict(rises=up, falls=down)
    return out


def guard(root, originals, out, log, keep=False):
    """Restore any edited src file where some function's debt rises (or, with keep, record it); returns
    per-file deltas.  Every rise is written to DIR/debt_rises.json with the class counts before and after."""
    import debt_check as D  # noqa: F401
    deltas = {}
    record = {}
    for f, before in originals.items():
        after = (Path(root) / f).read_text()
        if after == before or not f.endswith('.c'):
            continue
        b, a = debt(f, before), debt(f, after)
        rises = debt_rises(b, a)
        if rises:
            record[f] = rises
            detail = '; '.join('%s %s' % (k, ' '.join('%s %d->%d' % (cls, x, y) for cls, (x, y) in v['rises'].items()))
                               for k, v in list(rises.items())[:3])
            if not keep:
                log('debt rise in %s %s: restored (%s)' % (f, list(rises)[:3], detail))
                (Path(root) / f).write_text(before)
                continue
            log('debt rise in %s %s: kept (%s)' % (f, list(rises)[:3], detail))
        tot = lambda d, cls: sum(v.get(cls, 0) for v in d.values())
        deltas[f] = {cls: tot(a, cls) - tot(b, cls) for cls in ('generated_layouts', 'pointer_casts')}
    (Path(out) / 'debt_rises.json').write_text(json.dumps(record, indent=1, sort_keys=True) + '\n')
    return deltas


# ---------------------------------------------------------------------------------------------- main

def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('mode', choices=('plan', 'apply', 'prove', 'revert'))
    ap.add_argument('--root', type=Path, default=HERE.parents[1])
    ap.add_argument('--family', type=Path)
    ap.add_argument('--out', type=Path, required=True)
    ap.add_argument('--workers', type=int, default=6)
    ap.add_argument('--no-fold', action='store_true')
    ap.add_argument('--raw-fold', action='store_true', help='also fold raw *(T *)p sites (cast_fold)')
    ap.add_argument('--files', nargs='*', default=[])
    ap.add_argument('--keep-on-warning', action='store_true', help='keep edits even if pointer warnings rise')
    ap.add_argument('--keep-on-debt', action='store_true',
                    help='keep files whose per-function debt rises (each rise is listed in DIR/debt_rises.json)')
    args = ap.parse_args(argv)
    root = args.root.resolve()
    out = args.out
    out.mkdir(parents=True, exist_ok=True)
    sys.path.insert(0, str(root / 'tools'))

    def log(msg):
        print(msg, flush=True)
        with open(out / 'swap.log', 'a') as fh:
            fh.write(msg + '\n')

    if args.mode == 'revert':
        for f in args.files:
            src = out / 'originals' / f
            if src.exists():
                (root / f).write_text(src.read_text())
                log('reverted %s' % f)
        return 0
    if args.mode == 'prove':
        report = prove_batch(root, out, args.workers, log)
        (out / 'prove_summary.json').write_text(json.dumps({k: report.get(k) for k in (
            'verdict', 'counts', 'reverted')}, indent=2) + '\n')
        return 0 if report.get('verdict') == 'PASS' else 1
    family = json.loads(args.family.read_text())
    fields = family.get('retype_fields', [])
    has_views = bool(family.get('groups') or family.get('views'))
    originals, before_warn = {}, {}
    if args.mode == 'apply':
        # Snapshot (and measure warnings of) every file the batch may touch, before any edit.
        names = {spec.rsplit(':', 1)[1] for g in (family.get('groups') or [family]) for spec in g.get('views', [])}
        touched = {f for fs in files_naming(root, names).values() for f in fs} if names else set()
        for spec in fields:
            touched.add('include/' + spec['header'])
            touched.update(dependents(root, 'include/' + spec['header']))
        hold = tuple(family.get('hold', ()))
        if hold:
            # Held areas (other lanes' files) are never edited; their proofs still run through the graph.
            touched = {f for f in touched if not f.startswith(hold) or f in
                       {'include/' + spec['header'] for spec in fields}}
        touched = sorted(touched)
        before_warn = warning_counts(root, touched, args.workers)
        originals = {f: (root / f).read_text() for f in touched}
        (out / 'originals').mkdir(parents=True, exist_ok=True)
        for f, text in originals.items():
            dest = out / 'originals' / f
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_text(text)

    def restore(why):
        for f, text in originals.items():
            if (root / f).read_text() != text:
                (root / f).write_text(text)
        log('restored every file (%s)' % why)

    summary = {'retype_fields': fields}
    try:
        types = []
        if args.mode == 'apply':
            for spec in fields:
                retype_field(root, spec)
                log('retyped %s.%s: %s -> %s' % (spec['struct'], spec['field'], spec['old_type'], spec['type']))
                types.append(spec['type'].rstrip(' *'))
        # Views are planned on the retyped text: a retyped field is identity evidence (an anchor).
        if has_views:
            shareds, decisions, sees, errors, files = plan(root, family, args.workers)
        else:
            shareds, decisions, sees, errors, files = {}, [], {}, [], []
        with open(out / 'decisions.jsonl', 'w') as fh:
            for d in decisions:
                fh.write(json.dumps(d, sort_keys=True) + '\n')
        reasons = collections.Counter((d['reason'] or 'accepted').split('@')[0] for d in decisions)
        summary.update({'types': {t: [i['header'], i['size']] for t, i in shareds.items()},
                        'views': len(decisions), 'accepted': sum(d['accepted'] for d in decisions),
                        'evidence': dict(collections.Counter(d['evidence'] for d in decisions if d['accepted'])),
                        'reasons': dict(reasons.most_common()), 'parse_errors': errors[:20]})
        log(json.dumps({k: summary[k] for k in ('views', 'accepted', 'evidence', 'reasons')}))
        if args.mode != 'apply':
            (out / 'summary.json').write_text(json.dumps(summary, indent=2, default=str) + '\n')
            return 0
        if summary['accepted']:
            missing = [f for d in decisions if d['accepted'] for f in d['files'] if f not in originals]
            if missing:
                raise RuntimeError('unsnapshotted files: %s' % missing[:5])
            apply(root, shareds, decisions, sees, out)
        types = sorted(set(types) | {d['type'] for d in decisions if d['accepted']})
        src = [f for f in originals if f.startswith('src/')]
        if not args.no_fold and types:
            n = fold(root, src, types, args.workers)
            log('folded %d redundant casts' % n)
            if args.raw_fold:
                # Raw `*(T *)p` folds can change gcc 2.x alias decisions (MEM_IN_STRUCT_P); cast_wave proves
                # them site by site, so the batch leaves them out unless asked.
                edits, refused, ferrors = F.plan(root, src, args.workers)
                edits = {f: [e for e in es if e['record'] in set(types)] for f, es in edits.items()}
                edits = {f: es for f, es in edits.items() if es}
                F.apply_edits(root, edits)
                log('folded %d raw offset sites' % sum(map(len, edits.values())))
            import view_swap as V
            plans, pool, rerrors = V.retype(root, src, args.workers)
            # One record type per variable: view_swap's merge of a second view onto the chosen type renames
            # members at equal offsets, which is wrong when the variable is reused for another object.
            # A plan that must cast an assigned value is a variable reused for another object: leave it.
            plans = disjoint_plans([p for p in plans if p['type'] in types and not p.get('merged_views')
                                    and not p.get('added_casts')])
            V.apply_plans(root, plans)
            log('retyped %d locals (%d casts)' % (len(plans), sum(p['casts'] for p in plans)))
            if plans:
                n = fold(root, sorted({p['file'] for p in plans}), types, args.workers)
                log('folded %d casts made redundant by the retyped locals' % n)
        after_warn = warning_counts(root, list(originals), args.workers)
        rises = {tu: (before_warn.get(tu), w) for tu, w in after_warn.items()
                 if before_warn.get(tu) is None or w['warnings'] > before_warn[tu]['warnings']
                 or w['errors'] > before_warn[tu]['errors']}
        summary['warning_rises'] = rises
        if rises:
            log('pointer-conversion warnings rose in %d TUs: %s' % (len(rises), sorted(rises)[:8]))
            if not args.keep_on_warning:
                raise RuntimeError('warning rise')
    except BaseException as exc:
        if args.mode == 'apply':
            restore(exc)
        (out / 'summary.json').write_text(json.dumps(summary, indent=2, default=str) + '\n')
        if isinstance(exc, (RuntimeError, KeyboardInterrupt)):
            return 1
        raise
    if args.mode == 'apply':
        deltas = guard(root, originals, out, log, keep=args.keep_on_debt)
        summary['files'] = len(deltas)
        summary['generated_layouts_delta'] = sum(d['generated_layouts'] for d in deltas.values())
        summary['pointer_casts_delta'] = sum(d['pointer_casts'] for d in deltas.values())
        patch = []
        for f in sorted(originals):
            now = (root / f).read_text()
            if now != originals[f]:
                patch.extend(difflib.unified_diff(originals[f].splitlines(True), now.splitlines(True),
                                                  'a/' + f, 'b/' + f))
        (out / 'swap.patch').write_text(''.join(patch))
        log('edited %d files: generated_layouts %+d, pointer_casts %+d' % (
            sum(1 for f in originals if (root / f).read_text() != originals[f]),
            summary['generated_layouts_delta'], summary['pointer_casts_delta']))
    (out / 'summary.json').write_text(json.dumps(summary, indent=2, default=str) + '\n')
    return 0


if __name__ == '__main__':
    sys.exit(main())
