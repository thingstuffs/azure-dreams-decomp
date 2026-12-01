#!/usr/bin/env python3
"""Integers that only ever hold a pointer become that pointer: census and compile trial of function locals.

    int_pointer_retire.py census --units-tsv FILE --package NAME ... --out DIR
    int_pointer_retire.py apply  --units-tsv FILE --package NAME ... --out DIR [--skip-file F ...] [--jobs 4]
                                 [--port PORT | --no-native]
    int_pointer_retire.py census|apply --file F ... --out DIR        (every function of the files)

A *site* is an explicit integer-to-pointer cast `(T *)e` in a listed function (re-derived from the clang AST of
the file as it stands, never from a recorded line).  Its integer operand is traced to its root: a local of
the function (`local`, a candidate), a parameter (`parameter`: its contract belongs to the prototype lanes),
a record member (`member`: decided over every store and load of the member, not here), a call return
(`call_return`), a global (`global`), a constant address (`constant_address`) or another expression
(`expression`).  Only locals are retyped by this tool.

A *candidate* is a local (not static or extern, one declarator) whose type is a 32-bit integer.  Every
reference to it is classified from the AST:

  stores   `v = (int)p` / initializer, with p a pointer (votes for p's type; the cast goes), `v = 0` (null),
           `v = v + K`, `v += K`, `v++` (pointer stepping: scaled to the record size, refused when the step
           is not a multiple of it: `cursor_stride`); a copy of an integer member, parameter or global, or
           an integer call return, is held for that source (`needs_member`, `parameter_copy`,
           `global_source`, `call_return`), a nonzero constant is a fixed address (`constant_address`);
           anything else stores an integer: `two_objects`;
  uses     `(T *)v` (votes T; the cast goes when T is the chosen type), `(T *)(v + K)` (byte offset: kept
           as written over a byte pointer, scaled when K is a multiple of the record size, else the offset
           is taken from `(u8 *)v`, which is counted; an offset says what lies at v + K, not what v is, so
           it does not vote), `(T *)(i + v)` with an integer index i (the same rule), a null test (`if (v)`, `!v`, `v != 0`, `&&`, `||`),
           a compare with a converted pointer (`v == (int)p`, the conversion goes), a `(void *)v` that only
           feeds another pointer cast or a prototyped void * parameter (dropped), passing it to a pointer
           parameter, storing it into a pointer, returning it as a pointer (each votes the pointee);
           anything else uses it as an integer: `two_objects` (arithmetic, a flag test, an index, an integer
           parameter: `onward_integer:<callee>`).
  refused  `&v` (`address_taken`), a reference inside a macro (`in_macro`), a function-pointer vote
           (`function_pointer`), several declarators in one declaration (`multi_declarator`), two
           different pointee types (`votes_disagree`), no vote at all (`no_vote`).

The pointee type is the one every vote agrees on; `void *` votes accept any type and a local with only
`void *` votes becomes `void *` only when its stores are `void *` values (the type it holds, not a hiding
place: R9).  A byte pointer is chosen only when every vote is that byte pointer.

apply writes the retypes of a file together and compiles every unit of the file at the recipe's compiler
and flags against a cached baseline (sign_pun_retire.Compiler); a failing set is retried one candidate at a
time from the original text, and the passing ones are combined and compiled again.  A candidate is kept
only when (1) every unit's code is identical (`object_differs`), (2) the function's casts - pointer casts plus
integer-of-pointer casts (tools/lint/debt_check.py) - go down and no debt class, and neither of the two, rises
in any function (`no_gain`), no open bridge cast of ledger/bridge_casts.jsonl (decision 75) goes
(`bridge_cast`), (3) the host build
with the lint census's flags gains no warning site (`warning:<class>`; tools/lint/lint_closure.py, needs
--port or $AZURE_PORT_TREE).  A unit without a build recipe refuses its file (`no_build_recipe`).  Every
file is restored on an error; with --dry-run all are restored at the end.

Outputs under --out: candidates.tsv (one row per candidate: verdict, chosen type, casts before/after),
sites.tsv (one row per integer-to-pointer site: root kind, root name, candidate verdict), summary.json.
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

INT_CANON = {'int', 'unsigned int'}
BYTE_CANON = {'char*', 'signed char*', 'unsigned char*'}
ARITH_THROUGH = {'+', '-', '*', '<<', '>>', '&', '|', '^'}
NULL_TEST_PARENTS = {'IfStmt', 'WhileStmt', 'DoStmt', 'ForStmt'}
COMPARE = {'==', '!=', '<', '>', '<=', '>='}
DECL_TYPE = re.compile(r'^\s*(?:(?:unsigned|signed|int|long|short|s32|u32|const)\s+)*'
                       r'(?:unsigned|signed|int|long|s32|u32)\s*$')


# ---------------------------------------------------------------------------------------------- AST helpers

def qt(e):
    return ((e or {}).get('type') or {}).get('qualType', '')


def parents_of(fn):
    out = {}
    for node, parent in A.walk(fn):
        out[id(node)] = parent
    return out


def climb(ref, parents):
    """(context node, child under it, implicit cast kinds and types passed on the way)."""
    child, ics = ref, []
    p = parents.get(id(ref))
    while p is not None and p.get('kind') in ('ParenExpr', 'ImplicitCastExpr'):
        if p.get('kind') == 'ImplicitCastExpr':
            ics.append((p.get('castKind'), qt(p)))
        child, p = p, parents.get(id(p))
    return p, child, ics


def lift_parens(node, parents):
    p = parents.get(id(node))
    while p is not None and p.get('kind') == 'ParenExpr':
        node, p = p, parents.get(id(p))
    return node


def is_literal(e, value=None):
    e = A.strip_implicit(e)
    if not e or e.get('kind') != 'IntegerLiteral':
        return False
    return value is None or int(e.get('value', '-1'), 0) == value


def literal(e):
    return int(A.strip_implicit(e).get('value'), 0)


def ref_decl(e):
    e = A.strip_implicit(e)
    if e and e.get('kind') == 'DeclRefExpr':
        return e.get('referencedDecl') or {}
    return None


def root_of(e, locals_):
    """Root kind and name of an integer expression."""
    e = A.strip_implicit(e)
    k = (e or {}).get('kind')
    if k == 'DeclRefExpr':
        d = e.get('referencedDecl') or {}
        if d.get('id') in locals_:
            return 'local', d.get('name')
        if d.get('kind') == 'ParmVarDecl':
            return 'parameter', d.get('name')
        if d.get('kind') == 'FunctionDecl':
            return 'expression', d.get('name')
        return 'global', d.get('name')
    if k == 'MemberExpr':
        return 'member', e.get('name')
    if k == 'CallExpr':
        callee = ref_decl(A.kids(e)[0]) if A.kids(e) else None
        return 'call_return', (callee or {}).get('name', '')
    if k == 'IntegerLiteral':
        return 'constant_address', e.get('value')
    if k in ('CStyleCastExpr', 'UnaryOperator') and A.kids(e):
        if k == 'UnaryOperator' and e.get('opcode') not in ('-', '~', '+'):
            return 'expression', e.get('opcode')
        return root_of(A.kids(e)[0], locals_)
    if k in ('BinaryOperator',) and e.get('opcode') in ARITH_THROUGH:
        found = [root_of(x, locals_) for x in A.kids(e)]
        for kind in ('local', 'parameter', 'member', 'call_return', 'global', 'expression'):
            for r in found:
                if r[0] == kind:
                    return r
        return 'constant_address', ''
    if k == 'ArraySubscriptExpr':
        return 'member', 'array element'
    return 'expression', k or ''


# ---------------------------------------------------------------------------------------------- census

class Plan:
    def __init__(self, func, name, decl, decl_type):
        self.func, self.name, self.decl, self.decl_type = func, name, decl, decl_type
        self.votes = []          # (canon, spelling, origin)
        self.store_votes = []
        self.edits = []          # (start, end, text)
        self.steps = []          # (start, end, K) literal step texts to scale
        self.offsets = []        # (cast node range, target canon, operand var range, K, inner range)
        self.uses = []           # (cast range, target canon, var text)
        self.indexes = []        # `(T *)(i + v)`: v stepped by an integer index under a pointer cast
        self.hops = []           # `(void *)v` that only passes v on to a pointer cast or a void * parameter
        self.reason = ''
        self.chosen = None
        self.spelling = None

    def refuse(self, reason):
        if not self.reason:
            self.reason = reason


def local_candidates(fn, unit):
    out = {}
    for node, parent in A.walk(fn):
        if node.get('kind') != 'VarDecl' or parent is None or parent.get('kind') != 'DeclStmt':
            continue
        if node.get('storageClass') in ('static', 'extern'):
            continue
        t = qt(node)
        if unit.canon(t) not in INT_CANON or unit.volatile(t):
            continue
        out[node['id']] = (node, parent)
    return out


def analyze_function(unit, text, fn, only=None):
    """(plans, sites) of one function."""
    parents = parents_of(fn)
    cands = local_candidates(fn, unit)
    plans = {}
    for vid, (decl, stmt) in cands.items():
        if only and decl.get('name') not in only:
            continue
        plans[vid] = plan = Plan(fn.get('name'), decl.get('name'), decl, qt(decl))
        if sum(1 for x in A.kids(stmt) if x.get('kind') == 'VarDecl') != 1:
            plan.refuse('multi_declarator')
    sites = []
    for node, parent in A.walk(fn):
        k = node.get('kind')
        if k == 'CStyleCastExpr' and node.get('castKind') == 'IntegralToPointer':
            kind, name = root_of(A.kids(node)[0], cands)
            line = (node.get('range') or {}).get('begin', {}).get('line') or node.get('_l')
            sites.append(dict(function=fn.get('name'), offset=(node.get('range') or {}).get('begin', {}).get('offset'),
                              root=kind, name=name or '', cast=qt(node)))
        if k == 'DeclRefExpr':
            d = node.get('referencedDecl') or {}
            plan = plans.get(d.get('id'))
            if plan is not None:
                classify_ref(unit, text, node, parents, plan)
    for vid, plan in plans.items():
        decl, _ = cands[vid]
        if A.kids(decl) and decl.get('init'):
            classify_store(unit, text, A.kids(decl)[-1], plan, parents)
        if not plan.reason:
            choose(unit, plan)
        if not plan.reason:
            finish_edits(unit, text, plan, decl)
    roots = {s['name'] for s in sites if s['root'] == 'local'}
    relevant = [p for p in plans.values() if p.votes or p.store_votes or p.name in roots]
    return relevant, sites


def node_text(e, text):
    r = A.node_range(e, text)
    return None if r is None else text[r[0]:r[1]]


def classify_store(unit, text, rhs, plan, parents):
    e = A.strip_parens(rhs)
    while e.get('kind') == 'ImplicitCastExpr' and e.get('castKind') in ('IntegralCast', 'NoOp'):
        e = A.strip_parens(A.kids(e)[0])
    k = e.get('kind')
    if is_literal(e, 0):
        return
    if k == 'CStyleCastExpr' and e.get('castKind') == 'PointerToIntegral':
        inner = A.kids(e)[0]
        t = qt(inner)
        if '(' in t:
            return plan.refuse('function_pointer')
        outer = rhs if A.strip_parens(rhs) is e else e
        r, ri = A.node_range(outer, text), A.node_range(A.strip_parens(inner) if inner.get('kind') == 'ParenExpr' else inner, text)
        if r is None or ri is None:
            return plan.refuse('in_macro')
        plan.store_votes.append((unit.canon(t), t, 'store'))
        plan.edits.append((r[0], r[1], text[ri[0]:ri[1]]))
        return
    if k == 'ImplicitCastExpr' and e.get('castKind') == 'PointerToIntegral':
        t = qt(A.kids(e)[0])
        if '(' in t:
            return plan.refuse('function_pointer')
        plan.store_votes.append((unit.canon(t), t, 'store'))
        return
    if k == 'BinaryOperator' and e.get('opcode') in ('+', '-'):
        a, b = A.kids(e)
        if (ref_decl(a) or {}).get('id') == plan.decl['id'] and is_literal(b):
            r = A.node_range(A.strip_implicit(b), text)
            if r is None:
                return plan.refuse('in_macro')
            plan.steps.append((r[0], r[1], literal(b)))
            return
    detail = e.get('opcode') or k or '?'
    if k == 'ImplicitCastExpr':
        source, name = root_of(e, {})
        held = {'member': 'needs_member', 'parameter': 'parameter_copy', 'global': 'global_source',
                'call_return': 'call_return'}
        if source in held:
            return plan.refuse('%s:%s' % (held[source], name))
        detail = 'value:' + source
    elif k == 'CallExpr':
        return plan.refuse('call_return:' + ((ref_decl(A.kids(e)[0]) or {}).get('name', '?')))
    elif k == 'BinaryOperator' and any(A.strip_parens(x).get('castKind') == 'PointerToIntegral' for x in A.kids(e)):
        detail += ':pointer_operand'
    elif k == 'IntegerLiteral':
        return plan.refuse('constant_address')
    plan.refuse('two_objects:store:' + detail)


def classify_ref(unit, text, ref, parents, plan):
    if A.in_macro(ref):
        return plan.refuse('in_macro')
    p, child, ics = climb(ref, parents)
    kinds = [c for c, _ in ics]
    k = (p or {}).get('kind')
    op = (p or {}).get('opcode')
    kp = A.kids(p) if p else []
    first = kp and kp[0] is child
    if k == 'BinaryOperator' and op == '=' and first:
        return classify_store(unit, text, kp[1], plan, parents)
    if k == 'CompoundAssignOperator' and op in ('+=', '-=') and first:
        if is_literal(kp[1]):
            r = A.node_range(A.strip_implicit(kp[1]), text)
            if r is None:
                return plan.refuse('in_macro')
            plan.steps.append((r[0], r[1], literal(kp[1])))
            return
        return plan.refuse('two_objects:step:' + op)
    if k == 'UnaryOperator' and op in ('++', '--'):
        r = A.node_range(p, text)
        if r is None:
            return plan.refuse('in_macro')
        plan.steps.append((None, None, 1))
        return
    if k == 'UnaryOperator' and op == '&':
        return plan.refuse('address_taken')
    if k == 'CStyleCastExpr' and p.get('castKind') == 'IntegralToPointer':
        t = qt(p)
        if '(' in t:
            return plan.refuse('function_pointer')
        target = lift_parens(p, parents)
        r = A.node_range(target, text)
        if r is None:
            return plan.refuse('in_macro')
        plan.votes.append((unit.canon(t), t, 'cast'))
        plan.uses.append((r, unit.canon(t), plan.name))
        if unit.canon(t) == 'void*' and void_hop(target, parents):
            plan.hops.append((r, plan.name))
        return
    if k == 'BinaryOperator' and op in ('+', '-') and (first or op == '+') and not is_literal(kp[1] if first else kp[0]):
        other = kp[1] if first else kp[0]
        pp, _, _ = climb(p, parents)
        if pp is not None and pp.get('kind') == 'CStyleCastExpr' and pp.get('castKind') == 'IntegralToPointer' \
                and not mentions(other, plan.decl['id']) and '(' not in qt(pp):
            rv = A.node_range(ref, text)
            if rv is None or A.in_macro(p):
                return plan.refuse('in_macro')
            plan.indexes.append(rv)
            return
        if pp is not None and pp.get('kind') == 'BinaryOperator' and pp.get('opcode') == '=' and \
                (ref_decl(A.kids(pp)[0]) or {}).get('id') == plan.decl['id']:
            return plan.refuse('two_objects:step:variable')
        return plan.refuse('two_objects:arith:' + op)
    if k == 'BinaryOperator' and op in ('+', '-') and first and is_literal(kp[1]):
        pp, _, _ = climb(p, parents)
        if pp is not None and pp.get('kind') == 'CStyleCastExpr' and pp.get('castKind') == 'IntegralToPointer':
            t = qt(pp)
            if '(' in t:
                return plan.refuse('function_pointer')
            rc = A.node_range(lift_parens(pp, parents), text)
            rv = A.node_range(ref, text)
            rk = A.node_range(A.strip_implicit(kp[1]), text)
            ri = A.node_range(p, text)
            if None in (rc, rv, rk, ri):
                return plan.refuse('in_macro')
            plan.offsets.append((rc, unit.canon(t), rv, literal(kp[1]) * (-1 if op == '-' else 1), ri, op,
                                 whole_operand(lift_parens(pp, parents), parents)))
            return
        if pp is not None and pp.get('kind') == 'BinaryOperator' and pp.get('opcode') == '=' and \
                (ref_decl(A.kids(pp)[0]) or {}).get('id') == plan.decl['id']:
            return  # `v = v + K`: the step was classified with the store
        return plan.refuse('two_objects:arith:' + op)
    if k == 'VarDecl':
        return plan.refuse('two_objects:initializes:' + p.get('name', ''))
    if 'IntegralToPointer' in kinds:
        t = dict(ics).get('IntegralToPointer')
        if '(' in t:
            return plan.refuse('function_pointer')
        plan.votes.append((unit.canon(t), t, 'implicit:' + (k or '')))
        return
    if k in NULL_TEST_PARENTS or (k == 'UnaryOperator' and op == '!') or \
            (k == 'BinaryOperator' and op in ('&&', '||')) or (k == 'ConditionalOperator' and first):
        return
    if k == 'BinaryOperator' and op in COMPARE:
        other = kp[1] if first else kp[0]
        if is_literal(other, 0) and op in ('==', '!='):
            return
        o = A.strip_parens(other)
        while o.get('kind') == 'ImplicitCastExpr' and o.get('castKind') in ('IntegralCast', 'NoOp'):
            o = A.strip_parens(A.kids(o)[0])
        if o.get('kind') == 'CStyleCastExpr' and o.get('castKind') == 'PointerToIntegral':
            inner = A.kids(o)[0]
            r, ri = A.node_range(o, text), A.node_range(inner, text)
            if r is None or ri is None:
                return plan.refuse('in_macro')
            plan.votes.append((unit.canon(qt(inner)), qt(inner), 'compare'))
            plan.edits.append((r[0], r[1], text[ri[0]:ri[1]]))
            return
        return plan.refuse('two_objects:compare')
    if k == 'CallExpr' and not first:
        callee = (ref_decl(kp[0]) or {}).get('name', '?')
        return plan.refuse('onward_integer:' + callee)
    if k == 'ReturnStmt':
        return plan.refuse('onward_integer:return')
    if k == 'BinaryOperator' and op == '=':
        return plan.refuse('two_objects:stored_as_integer')
    if k == 'CStyleCastExpr':
        return plan.refuse('two_objects:cast:' + qt(p))
    return plan.refuse('two_objects:%s%s' % (k or '?', (':' + op) if op else ''))


def mentions(e, decl_id):
    return any(x.get('kind') == 'DeclRefExpr' and (x.get('referencedDecl') or {}).get('id') == decl_id
               for x, _ in A.walk(e))


def whole_operand(node, parents):
    """True when `node` is a whole right-hand side, argument, initializer or returned value, so a sum that
    replaces it needs no parentheses of its own."""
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


def void_hop(cast, parents):
    """True when a `(void *)` conversion feeds only another explicit pointer cast, or a prototyped void *
    parameter (the conversion is then implicit and the cast says nothing)."""
    p = parents.get(id(cast))
    if p is None:
        return False
    if p.get('kind') == 'CStyleCastExpr' and p.get('castKind') == 'BitCast':
        return True
    if p.get('kind') == 'CallExpr' and A.kids(p) and A.kids(p)[0] is not cast:
        callee = ref_decl(A.kids(p)[0]) or {}
        ftype = qt(callee)
        return callee.get('kind') == 'FunctionDecl' and '(' in ftype and not ftype.rstrip().endswith('()')
    return False


def choose(unit, plan):
    votes = plan.votes + plan.store_votes
    real = [(c, s) for c, s, _ in votes if c != 'void*']
    kinds = {c for c, _ in real}
    if len(kinds) > 1:
        return plan.refuse('votes_disagree:' + '|'.join(sorted(kinds)))
    if kinds:
        plan.chosen = real[0][0]
        plan.spelling = next(s for c, s in real if c == plan.chosen)
        return
    if plan.store_votes and all(c == 'void*' for c, _, _ in plan.store_votes):
        plan.chosen, plan.spelling = 'void*', 'void *'
        return
    plan.refuse('no_vote')


def record_size(unit, plan):
    if plan.chosen in BYTE_CANON:
        return 1
    if plan.chosen == 'void*':
        return None
    return unit.size(plan.spelling.rstrip().rstrip('*').strip())


def finish_edits(unit, text, plan, decl):
    size = record_size(unit, plan)
    if size is None and (plan.steps or plan.offsets):
        return plan.refuse('void_arithmetic')
    for start, end, k in plan.steps:
        if k % size:
            return plan.refuse('cursor_stride:%d vs %d' % (k, size))
        if start is not None and size != 1:
            plan.edits.append((start, end, str(k // size)))
    hops = {r for r, _ in plan.hops}
    for r, target, var_text in plan.uses:
        if target == plan.chosen or r in hops:
            plan.edits.append((r[0], r[1], var_text))
    if plan.indexes and size is None:
        return plan.refuse('void_arithmetic')
    for rv in plan.indexes:
        if size != 1:
            plan.edits.append((rv[0], rv[1], '(u8 *)' + plan.name))
    for rc, target, rv, k, ri, op, whole in plan.offsets:
        wrap = '%s' if whole else '(%s)'
        if size == 1:
            if target == plan.chosen:
                plan.edits.append((rc[0], rc[1], wrap % text[ri[0]:ri[1]]))
        elif k % size == 0 and target == plan.chosen:
            plan.edits.append((rc[0], rc[1], wrap % ('%s %s %d' % (plan.name, op, abs(k) // size))))
        else:
            plan.edits.append((rv[0], rv[1], '(u8 *)' + plan.name))
    # declaration: the type spelling between the declaration's start and its name
    r = decl.get('range') or {}
    start = (r.get('begin') or {}).get('offset')
    loc = (decl.get('loc') or {}).get('offset')
    if start is None or loc is None or A.in_macro(decl):
        return plan.refuse('in_macro')
    spelled = text[start:loc]
    if not DECL_TYPE.match(spelled):
        return plan.refuse('decl_spelling:' + spelled.strip())
    new = plan.spelling.strip()
    if not new.endswith('*'):
        return plan.refuse('decl_spelling:' + new)
    plan.edits.append((start, loc, new))


def apply_edits(text, edits):
    edits = sorted(set(edits), key=lambda e: (e[0], e[1]))
    for a, b in zip(edits, edits[1:]):
        if a[1] > b[0]:
            raise ValueError('overlapping edits')
    for start, end, new in reversed(edits):
        text = text[:start] + new + text[end:]
    return text


def census_file(root, rel, functions=None):
    unit, err = A.clang_unit(root, rel)
    if unit is None:
        return None, [], [], 'clang: ' + (err or '')
    text = unit.text(rel)
    plans, sites = [], []
    for f, fn in unit.functions({rel}):
        if functions and fn.get('name') not in functions:
            continue
        p, s = analyze_function(unit, text, fn)
        plans += p
        sites += s
    return unit, plans, sites, err


# ---------------------------------------------------------------------------------------------- trial

def debt_scopes(rel, text):
    import debt_check as D
    res = D.analyze(rel, text)
    scopes = {k: dict(v['counts'], integer_pointer_casts=0) for k, v in res['scopes'].items()}
    for row in res['integer_pointer_casts']:
        scopes.setdefault(row['function'], {'integer_pointer_casts': 0})['integer_pointer_casts'] += 1
    return scopes, len(res['integer_pointer_casts'])


_BRIDGES = {}


def open_bridges(root, rel):
    """[(function, cast text, ordinal)] of the open decision-75 bridge casts of one file."""
    root = Path(root)
    if root not in _BRIDGES:
        rows = {}
        ledger = root / 'ledger/bridge_casts.jsonl'
        if ledger.is_file():
            for line in ledger.read_text().splitlines():
                if line.strip():
                    row = json.loads(line)
                    if row.get('status') == 'open':
                        rows.setdefault(row['file'], []).append((row['function'], row['cast_text'], row['ordinal']))
        _BRIDGES[root] = rows
    return _BRIDGES[root].get(rel, [])


def bridge_removed(root, rel, text):
    """The first open bridge cast of `rel` that `text` no longer spells in its function, else ''."""
    rows = open_bridges(root, rel)
    if not rows:
        return ''
    from bridge_check import function_texts
    bodies = function_texts(text)
    for func, cast, ordinal in rows:
        if sum(body.count(cast) for body in bodies.get(func, [])) < ordinal:
            return '%s:%s' % (func, cast)
    return ''


def scope_of(scopes, func):
    keys = [k for k in scopes if k.split('#')[0] == func]
    return keys[0] if len(keys) == 1 else None


def cast_total(counts):
    """Pointer casts plus integer-of-pointer casts of one function (neither may rise on its own)."""
    return counts.get('pointer_casts', 0) + counts.get('integer_pointer_casts', 0)


class Trial:
    """Compile, count and lint one file's candidate sets against its original text."""

    def __init__(self, root, rel, compiler, port=None, require_recipe=True):
        import sign_pun_retire as SP
        self.SP, self.root, self.rel, self.compiler, self.port = SP, Path(root), rel, compiler, port
        self.require_recipe = require_recipe
        self.original = (self.root / rel).read_text()
        self.units = [rel]
        self.before = SP.baseline(compiler, self.units)
        self.debt_before, self.ipc_before = debt_scopes(rel, self.original)
        self.lint_before = self.lint() if port else None

    def lint(self):
        import lint_closure as LC
        findings, failures = LC.lint_tree(self.root, self.units, self.port, jobs=2)
        return LC.group_sites(findings), len(failures)

    def check(self, plans):
        """'' when the set is kept, else the reason (and the reason applies to every plan in the set)."""
        text = apply_edits(self.original, [e for p in plans for e in p.edits])
        if any(self.before.get(u) is None for u in self.units):
            return 'baseline_compile_error', text
        if self.require_recipe and any(n.startswith(self.rel + ':') for n in getattr(self.compiler, 'notes', [])):
            return 'no_build_recipe', text
        differ = self.SP.compile_with(self.root, self.compiler, {self.rel: text}, self.units, self.before)
        if differ:
            return 'object_differs', text
        bridge = bridge_removed(self.root, self.rel, text)
        if bridge:
            return 'bridge_cast:' + bridge, text
        debt, ipc = debt_scopes(self.rel, text)
        for key, counts in debt.items():
            was = self.debt_before.get(key, {})
            for cls, n in counts.items():
                if n > was.get(cls, 0):
                    return 'no_gain:%s rises in %s' % (cls, key), text
        if ipc > self.ipc_before:
            return 'no_gain:integer_pointer_casts rise', text
        for p in plans:
            key = scope_of(debt, p.func)
            if key is None or cast_total(debt[key]) >= cast_total(self.debt_before.get(key, {})):
                return 'no_gain', text
        if self.port:
            from_ = self.lint_before
            path = self.root / self.rel
            path.write_text(text)
            try:
                now = self.lint()
            finally:
                path.write_text(self.original)
            rises = sorted({key[2] for key, row in now[0].items()
                            if row[0] > from_[0].get(key, (0, 0))[0] or row[1] > from_[0].get(key, (0, 0))[1]})
            if rises or now[1] > from_[1]:
                return 'warning:' + ','.join(rises or ['compile']), text
        return '', text


def trial_file(root, rel, plans, compiler, port, log, require_recipe=True):
    """Decide each plan of one file; write the kept text.  {plan: verdict}."""
    verdicts = {}
    todo = [p for p in plans if not p.reason]
    if not todo:
        return verdicts
    trial = Trial(root, rel, compiler, port, require_recipe)
    reason, text = trial.check(todo)
    if not reason:
        (Path(root) / rel).write_text(text)
        return {p: 'kept' for p in todo}
    if len(todo) == 1:
        return {todo[0]: reason}
    passing = []
    for p in todo:
        r, _ = trial.check([p])
        verdicts[p] = r or 'kept'
        if not r:
            passing.append(p)
    kept = []
    for p in passing:
        r, _ = trial.check(kept + [p])
        if r:
            verdicts[p] = 'combined:' + r
        else:
            kept.append(p)
    if kept:
        _, text = trial.check(kept)
        (Path(root) / rel).write_text(text)
    log('%s: %d kept of %d' % (rel, len(kept), len(todo)))
    return verdicts


# ---------------------------------------------------------------------------------------------- driver

def package_scope(units_tsv, packages):
    scope = {}
    with open(units_tsv, newline='') as f:
        for row in csv.DictReader(f, delimiter='\t'):
            if row['package'] in packages:
                scope.setdefault(row['file'], {}).setdefault(row['function'], []).append(row)
    return scope


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('mode', choices=('census', 'apply'))
    ap.add_argument('--root', default='.')
    ap.add_argument('--units-tsv')
    ap.add_argument('--package', nargs='*', default=[])
    ap.add_argument('--file', nargs='*', default=[])
    ap.add_argument('--skip-file', nargs='*', default=[], help='files other lanes hold (left as they are)')
    ap.add_argument('--out', required=True)
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--port', default=os.environ.get('AZURE_PORT_TREE'))
    ap.add_argument('--no-native', action='store_true')
    ap.add_argument('--dry-run', action='store_true')
    args = ap.parse_args(argv)
    root = Path(args.root).resolve()
    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    scope = package_scope(args.units_tsv, set(args.package)) if args.units_tsv else {}
    for f in args.file:
        scope.setdefault(f, {})
    port = None if args.no_native else args.port
    if args.mode == 'apply' and port and not (Path(port) / 'tools/build.py').is_file():
        sys.exit('no native port tree at %s (use --port or --no-native)' % port)

    def log(msg):
        print(msg, file=sys.stderr)

    compiler = None
    if args.mode == 'apply':
        import sign_pun_retire as SP
        compiler = SP.Compiler(root, jobs=args.jobs)
    cand_rows, site_rows = [], []
    saved = {}
    try:
        for rel in sorted(scope):
            functions = set(scope[rel]) or None
            pkgs = sorted({r['package'] for rows in scope[rel].values() for r in rows}) or ['-']
            unit, plans, sites, err = census_file(root, rel, functions)
            if unit is None:
                log('%s: %s' % (rel, err))
                cand_rows.append(dict(package=pkgs[0], file=rel, function='', variable='', declared='',
                                      chosen='', verdict='clang_failed', casts_before='', casts_after=''))
                continue
            if rel in args.skip_file:
                for p in plans:
                    p.refuse('claimed')
            verdicts = {}
            if args.mode == 'apply':
                saved[rel] = (root / rel).read_text()
                verdicts = trial_file(root, rel, plans, compiler, port, log)
            before, _ = debt_scopes(rel, saved.get(rel) or (root / rel).read_text())
            after, _ = debt_scopes(rel, (root / rel).read_text())
            by_var = {}
            for p in plans:
                verdict = p.reason or verdicts.get(p, 'planned')
                by_var[(p.func, p.name)] = verdict
                key = scope_of(before, p.func)
                cand_rows.append(dict(package=pkgs[0], file=rel, function=p.func, variable=p.name,
                                      declared=p.decl_type, chosen=p.spelling or '', verdict=verdict,
                                      casts_before=before.get(key, {}).get('pointer_casts', '') if key else '',
                                      casts_after=after.get(scope_of(after, p.func), {}).get('pointer_casts', '')
                                      if key else ''))
            for s in sites:
                site_rows.append(dict(package=pkgs[0], file=rel, function=s['function'], root=s['root'],
                                      name=s['name'], cast=s['cast'],
                                      candidate=by_var.get((s['function'], s['name']), '') if s['root'] == 'local' else ''))
    finally:
        if args.dry_run:
            for rel, text in saved.items():
                (root / rel).write_text(text)
    fields = ['package', 'file', 'function', 'variable', 'declared', 'chosen', 'verdict', 'casts_before', 'casts_after']
    with (out / 'candidates.tsv').open('w', newline='') as f:
        w = csv.DictWriter(f, fields, delimiter='\t', lineterminator='\n')
        w.writeheader()
        w.writerows(cand_rows)
    with (out / 'sites.tsv').open('w', newline='') as f:
        w = csv.DictWriter(f, ['package', 'file', 'function', 'root', 'name', 'cast', 'candidate'], delimiter='\t',
                           lineterminator='\n')
        w.writeheader()
        w.writerows(site_rows)
    summary = dict(files=len(scope), candidates=len(cand_rows),
                   verdicts=dict(sorted(collect(r['verdict'] for r in cand_rows).items())),
                   sites=len(site_rows), site_roots=dict(sorted(collect(r['root'] for r in site_rows).items())))
    (out / 'summary.json').write_text(json.dumps(summary, indent=1) + '\n')
    print(json.dumps(summary))


def collect(values):
    out = {}
    for v in values:
        v = v.split(':')[0]
        out[v] = out.get(v, 0) + 1
    return out


if __name__ == '__main__':
    main()
