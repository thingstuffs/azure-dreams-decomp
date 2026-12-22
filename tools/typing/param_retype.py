#!/usr/bin/env python3
"""Parameter retype for refused prototypes: the parameter sibling of the cast wave.

    param_retype.py census --scope src/town src/dungeon/actor ... --out DIR [--symbols S...] [--exclude P...]
    param_retype.py apply  --scope ... --out DIR [--symbols S...] [--exclude P...] [--census DIR/census.tsv]
                           [--max-closure 400] [--workers 4] [--no-decls]
    param_retype.py callbacks --spec SPEC.json --scope ... --out DIR [--exclude P...]
    param_retype.py own-view --scope src/dungeon/monster --out DIR [--apply] [--min-casts 3]
    param_retype.py own-view --trial --scope src/dungeon/effect --exclude ... --out DIR [--limit 0] [--jobs 2]
    param_retype.py rows --rows ROWS.tsv --out DIR [--dry-run | --apply] [--workers 4] [--no-proof]

A callee whose real prototype tools/proto cannot publish because a caller passes a value of another
type ('u8 *' to 's32 *', 'int' to 'void *', 'u8 *' to 'Rec_D_80082E80 *', ...) usually carries a
placeholder parameter type from the original decompiler output.  On this MIPS target every pointer
and int is one 32-bit register, so retyping a parameter (or the caller's holder) is normally
byte-identical, and the body then reads fields through the typed parameter instead of casts.

census  (read-only)
  1. tools/proto/prototypes.candidates proposes every declaration in --scope; each source site is
     rewritten in a sibling temp file and compiled with the strict native check (clang mipsel,
     -Werror=incompatible-pointer-types -Werror=int-conversion, as tools/proto/probe_sources); header
     sites are probed in their calling consumers.  A site that adds an error is a refusal.
  2. For every refused (callee, parameter): the definition's current type, the types callers pass
     (clang AST of each caller, with counts and the holder of each failing argument), how the body uses
     the parameter (member offsets through its record, record casts, raw/byte arithmetic, integer use,
     onward conversions), the candidate types that would satisfy every caller, and a proposal:
        callee          retype the definition's parameter (every caller already passes a compatible value)
        callee+callers  retype the parameter and the failing callers' holders (locals / own parameters)
        callers         keep the parameter, retype or un-cast the failing callers' holders
        none            no type satisfies the callers without a new cast (reason recorded)
  Output: census.tsv (one row per refused parameter), sites.tsv (one row per failing argument),
  refusals.tsv (probe result per refused declaration site), probes.jsonl (every probe, with its edit),
  holds.tsv (sites tools/proto cannot even propose: binding, private types, SDK/no definition), summary.json.

apply  (opt-in; writes sources in --root, which must be a private lane root)
  Families are processed one at a time on the current text (one callee and its failing holders):
    - the definition's parameter is respelled, member accesses through its old record are renamed to the
      new record's member at the same offset and type (exact type; constant-store width-only like
      cast_fold), explicit casts to the new type are dropped (`((X *)p)->f` -> `p->f`); every typed
      declaration of the callee (owner/folder header or source) is respelled the same way;
    - each failing caller holder is retyped the same way (or its redundant argument cast dropped);
    - a type header is added where the new type is not yet visible (shared include/ headers only);
    - cast_fold then folds raw `*(T *)((u8 *)p + K)` sites inside the touched functions.
  No call-site cast is ever added.  A family is rolled back (and the reason recorded) when:
    any touched function's lexical debt rises (tools/lint/debt_check classes, so casts never increase),
    the strict native check gains an error in any TU of the consumer closure,
    any registered physical TU whose dependency closure contains a changed file is not raw-, canonical-
    assembly- and canonical-object-identical to its original (tu_identity / layout_compile_identity),
    or the closure is larger than --max-closure.
  Then the prototypes for the accepted callees are proposed again (prototypes.candidates) and each
  declaration site is applied with the same closure identity + native check, one site at a time.
  Output: families.jsonl (verdict per family, with the edits kept), decls.tsv, receipt.jsonl
  (per proven TU), summary.json, changed_files.txt.  Nothing is staged or committed.

callbacks  (opt-in, writes sources like apply)
  Indirectly dispatched functions (object update/draw callbacks) have no callers to vote for a parameter type;
  tools/typing/object_kinds.py supplies it instead.  SPEC is {"type": "SceneTileObject *", "param": 0,
  "symbols": [callbacks of one object kind]}.  Each callback whose parameter is still a placeholder (void *,
  a byte pointer or a generated S_ view) is retyped with the same planner, typed declarations are respelled,
  and the change is proven with the same transaction (debt, closure identity, native check); any direct
  caller must already pass a compatible value.  Optional spec keys:
    "replace": [names]   named partial views (e.g. "EntityRec") also accepted as the current parameter type,
                         for views a census proved are the target object;
    "sign_remap": true   a load may map to the same-width integer member of the other signedness (only
                         remaps the complete-TU identity proof accepts survive; retry without on rollback);
    "alias_cast": true   `V *a = p;` aliases keep their view through an explicit `(V *)` (kept only when the
                         function's casts still fall).

rows  (opt-in, writes sources like apply; src/ and include/ must be committed)
  Caller-agreed parameter rows as ONE batch (tools/typing/caller_types.py class A after review: every caller,
  callback slot or installer passes the record).  ROWS.tsv has id, function, file (the definition), param,
  type ('ActorRecord *'), optional replace (a named current parameter type the evidence proves is the same
  object, comma-separated) and evidence. Optional type_header names a header under include/ if only callers
  see the record. Every non-null direct argument must then provide that very type from that header.
  An optional slot names a file-scope constant function pointer initialized directly from the definition.
  Optional sync lists other zero-based parameter indices where void pointer declarations must follow
  an existing record pointer in the definition. All direct arguments must be compatible.
  --dry-run reports planned rows and restores the input texts without compiling. --apply is the default.
  Every row is planned like a callback (plan_callback: definition,
  member renames, dropped casts, typed declarations, type include) on the text the earlier rows left, then
  cast_fold folds the touched functions; a row whose files' debt rises is held.  The whole set is proven by ONE
  tools/build/affected.py prove over every written file and its includers, and failures are settled the way
  tools/typing/sig_batch.py settles them (sig_batch.Runner: names the compiler or the failing recipes attribute,
  then halves by folder and name, each accepted state one whole-set PASS).  A name is a function; its rows are
  its parameters.  Output: rows.tsv (verdict and reason per row: accepted, refused at planning, backed_off by
  the proof), summary.json (proofs, back-offs, casts removed), changed_files.txt.
"""
from __future__ import annotations

import argparse
import collections
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
from dataclasses import asdict
import difflib
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import time

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path[:0] = [str(HERE), str(HERE.parent), str(ROOT), str(HERE.parent / 'lint')]
import cast_ast as A  # noqa: E402
import field_census as C  # noqa: E402

NATIVE = ['clang', '--target=mipsel-unknown-none', '-fsyntax-only', '-std=gnu89', '-Wno-everything',
          '-Werror=incompatible-pointer-types', '-Werror=int-conversion', '-ferror-limit=0', '-Iinclude']
DIAG = re.compile(r'(?m)^(.*?):(\d+):(\d+): (?:fatal )?error: (.*)$')
PASSING = re.compile(r"passing '([^']*)'(?: \(aka '[^']*'\))? to parameter of type '([^']*)'")
INT_SIZES = {'char': 1, 'signed char': 1, 'unsigned char': 1, '_Bool': 1, 'short': 2, 'unsigned short': 2,
             'int': 4, 'unsigned int': 4, 'long long': 8, 'unsigned long long': 8}
GENERATED = re.compile(r'^(?:S_(?:func_)?[0-9A-Fa-f]{8}\w*|Rec_\w+|Row_\w+|R\d+_\w+)$')
PAD = re.compile(r'(?:^|\.)(?:pad|_pad|padding|unused_pad)\w*(?:\[|$|\.)', re.I)
STATEMENT_PARENTS = {'CompoundStmt', 'IfStmt', 'ForStmt', 'WhileStmt', 'DoStmt', 'CaseStmt', 'DefaultStmt',
                     'LabelStmt', 'SwitchStmt'}
SDK = 'SDK stand-in'
ALIAS_CAST = False  # callbacks spec "alias_cast": `V *a = p;` aliases get an explicit cast (net debt guarded)
SIGN_REMAP = False  # callbacks spec "sign_remap": same-width loads may change signedness (identity-proven)
# kit_v2 (an automated lane) callbacks spec keys; all default off, every change still goes through the transaction
TAIL_TYPE = ''  # "tail_type": "PlayerRecord *": an access past the target's size maps to ((TAIL *)p)->member ...
TAIL_ANY = False  # ... only inside `if (p == <player global>)` unless the symbol is listed in "tail_symbols"
PLAYER_GLOBALS = {'dungeon_actor_ring_anchor', 'primary_actor_record', 'D_800814A8', 'D_800E3D7C'}  # all the player body (record_ptrs.h)
INT_PLACEHOLDER = False  # "int_placeholder": an int/u32 parameter holding the pointer is a placeholder too
BYTE_ARITH = False  # "byte_arith": p+K / p-K / p[K] / *p on a byte or void * parameter keep a (u8 *) view
COMPARE_UNCAST = False  # "compare_uncast": `p == (s32)q` drops the cast when q already has a pointer type
BYTE_MACROS = False  # "byte_macros": a use as the pointer argument of U8_AT/S16_AT/PTR_AT... (they cast it to u8 *)
TRIAL = False  # own-view --trial: a use the new type cannot serve keeps the old type through an inserted (counted)
#                value cast instead of refusing the retype; the compile trial (identity + falling casts) decides


def own_view_candidate(unit, file, fn, decl, min_casts=3):
    """Find a parameter's single existing record view without inferring a new record identity.

    The target comes only from casts on this parameter in its own body.  A second
    record view is a semantic question and is always held, even when its layout
    happens to match.  Direct member accesses through a different current record
    are held for the same reason.  Return (spelling, member casts, reason).
    """
    parents, nodes = parents_of(fn)
    did = decl.get('id')
    views = collections.Counter()
    spellings = {}
    direct = 0
    for ref in nodes:
        if ref.get('kind') != 'DeclRefExpr' or (ref.get('referencedDecl') or {}).get('id') != did:
            continue
        node, p = up(parents, ref)
        if (p or {}).get('kind') == 'ImplicitCastExpr' and p.get('castKind') == 'LValueToRValue':
            node, p = up(parents, p)
        if (p or {}).get('kind') == 'MemberExpr' and p.get('isArrow'):
            direct += 1
        if (p or {}).get('kind') != 'CStyleCastExpr':
            continue
        key = unit.record_of_pointer(C.qtype(p))
        if not key:
            continue
        outer, member = up(parents, p)
        if (member or {}).get('kind') == 'ImplicitCastExpr' and member.get('castKind') in ('BitCast', 'NoOp'):
            outer, member = up(parents, member)
        if (member or {}).get('kind') != 'MemberExpr' or not member.get('isArrow'):
            continue
        views[key] += 1
        spellings.setdefault(key, C.qtype(p))
    if not views:
        return '', 0, 'no_member_cast'
    if len(views) != 1:
        return '', sum(views.values()), 'two_type:' + ','.join(sorted(views))
    key, count = next(iter(views.items()))
    if count < min_casts:
        return '', count, 'below_min_casts'
    if unit.layouts[key].get('kind') != 'struct':
        return '', count, 'union_view'
    old_key = unit.record_of_pointer(C.qtype(decl))
    if direct and old_key != key:
        return '', count, 'two_type:' + ','.join(sorted((old_key or 'untyped', key)))
    spelling = spelled(spellings[key])
    if decay(unit.canon(C.qtype(decl))) == decay(unit.canon(spelling)):
        return '', count, 'already_typed'
    return spelling, count, ''


def plan_entry_hoist(unit, file, fn, decl, spelling):
    """Keep a generic callback signature and convert once at entry (R18).

    Only the parameter's existing casts to its own record view are replaced.
    Other uses of the generic parameter retain their original contract.
    """
    text = unit.text(file)
    parents, nodes = parents_of(fn)
    did = decl.get('id')
    target = Target(unit, spelling)
    name = (decl.get('name') or 'arg')
    alias = 'own_view_' + name
    body = next((n for n in A.kids(fn) if n.get('kind') == 'CompoundStmt'), None)
    br = A.node_range(body, text) if body else None
    if br is None or text[br[0]] != '{':
        return None, 'body_range_unknown'
    body_text = text[br[0]:br[1]]
    while re.search(r'\b' + re.escape(alias) + r'\b', body_text):
        alias += '_'
    edits = [(br[0] + 1, br[0] + 1,
              '\n    %s %s = (%s)%s;' % (target.spelling, alias, target.spelling, name))]
    removed = 0
    for ref in nodes:
        if ref.get('kind') != 'DeclRefExpr' or (ref.get('referencedDecl') or {}).get('id') != did:
            continue
        node, p = up(parents, ref)
        if (p or {}).get('kind') == 'ImplicitCastExpr' and p.get('castKind') == 'LValueToRValue':
            node, p = up(parents, p)
        if (p or {}).get('kind') != 'CStyleCastExpr' or decay(unit.canon(C.qtype(p))) != target.canon:
            continue
        edit = cast_removal_edit(parents, p, ref, text)
        if edit is None:
            return None, 'cast_in_macro'
        edits.append((edit[0], edit[1], alias))
        removed += 1
    if removed < 2:
        return None, 'too_few_casts_for_entry_hoist'
    try:
        result = apply_text_edits(text, edits)
    except ValueError:
        return None, 'overlapping_cast_edits'
    return dict(texts={file: result}, touched={file: {fn['name']}}, headers={},
                summary=dict(casts_dropped=removed - 1, entry_casts=1)), ''


# ----------------------------------------------------------------------------------- type helpers

def decay(c):
    """Canonical spelling with arrays decayed to pointers ('u8[4]' -> 'unsigned char*')."""
    c = (c or '').replace(' ', ' ').strip()
    m = re.match(r'^(.*?)\s*\[\d*\]$', c)
    return (m.group(1).strip() + '*') if m else c


def is_ptr(c):
    return c.endswith('*')


def assignable(dst, src, null=False):
    """Can a value of canonical type `src` initialise a `dst` under the strict native check?

    Mirrors clang's -Werror=incompatible-pointer-types / -Werror=int-conversion: pointer <-> integer
    needs a null constant, distinct object pointers are incompatible unless one is void * or they differ
    only in the signedness of a same-width integer pointee (-Wpointer-sign, not an error)."""
    dst, src = decay(dst), decay(src)
    if dst == src:
        return True
    if is_ptr(dst):
        if not is_ptr(src):
            return null
        if dst == 'void*' or src == 'void*':
            return True
        pd, ps = dst[:-1].replace('const ', '').strip(), src[:-1].replace('const ', '').strip()
        if pd == ps:
            return True
        return pd in INT_SIZES and ps in INT_SIZES and INT_SIZES[pd] == INT_SIZES[ps]
    if is_ptr(src):
        return False
    if dst.startswith('rec:') or src.startswith('rec:'):
        return False
    return True


def type_name(spelling):
    """'struct Foo *' / 'Foo *' / 'const Foo *' -> 'Foo' (the record or typedef name), else ''."""
    s = re.sub(r'\b(?:const|volatile)\b', '', spelling or '').replace('*', ' ').split()
    if s[:1] and s[0] in ('struct', 'union'):
        s = s[1:]
    return s[0] if len(s) == 1 and re.match(r'^[A-Za-z_]\w*$', s[0]) else ''


def spelled(spelling):
    """Normalised C spelling of a pointer type: 'TileObject *', 's32', 'struct Foo *'."""
    t = re.sub(r'\s+', ' ', (spelling or '').strip())
    core = t.rstrip('* ').strip()
    n = t.count('*')
    return core + (' ' + '*' * n if n else '')


def strength(name):
    """Rank a record/typedef name: shared readable types first, generated census views last."""
    return 0 if name and not GENERATED.match(name) else 1


# ------------------------------------------------------------------------------------ AST helpers

def parents_of(fn):
    parents, nodes = {}, []
    for n, p in A.walk(fn):
        parents[id(n)] = p
        nodes.append(n)
    return parents, nodes


def up(parents, node):
    p = parents.get(id(node))
    while p is not None and p.get('kind') == 'ParenExpr':
        node, p = p, parents.get(id(p))
    return node, p


def callee_name(call):
    c = A.strip_implicit(A.kids(call)[0]) if A.kids(call) else None
    if not c or c.get('kind') != 'DeclRefExpr':
        return None
    return (c.get('referencedDecl') or {}).get('name')


def prototyped(call):
    t = C.qtype(A.kids(call)[0]) if A.kids(call) else ''
    return not re.search(r'\(\*\)\(\)$|\(\)$', t.strip())


def typedef_files(unit):
    out = getattr(unit, '_typedef_files', None)
    if out is None:
        out = {}
        for d in unit.tree.get('inner', []):
            if d.get('kind') == 'TypedefDecl' and d.get('_f'):
                out.setdefault(d['name'], d['_f'])
            elif d.get('kind') == 'RecordDecl' and d.get('name') and d.get('completeDefinition') and d.get('_f'):
                out.setdefault(d['tagUsed'] + ' ' + d['name'], d['_f'])
        unit._typedef_files = out
    return out


def type_home(unit, spelling):
    """Header that defines the named type of `spelling` in this unit ('' for builtins, None if unknown)."""
    name = type_name(spelling)
    if not name or name in ('void', 'char', 'int', 'short', 'long', 'unsigned', 'signed'):
        return ''
    files = typedef_files(unit)
    tagged = re.search(r'\b(struct|union)\s+(\w+)', spelling or '')
    f = files.get(tagged.group(1) + ' ' + tagged.group(2)) if tagged else files.get(name)
    return f


def find_function(unit, file, name):
    for f, fn in unit.functions({file}):
        if fn.get('name') == name:
            return fn
    return None


def params_of(fn):
    return [x for x in A.kids(fn) if x.get('kind') == 'ParmVarDecl']


class Target:
    """The type a variable is retyped to: spelling, canonical form, record key and the unit that lays it out."""

    def __init__(self, unit, spelling):
        self.unit = unit
        self.spelling = spelled(spelling)
        self.canon = decay(unit.canon(self.spelling))
        self.key = unit.record_of_pointer(self.spelling)
        self.home = type_home(unit, self.spelling)

    def describe(self):
        return self.spelling


# ------------------------------------------------------------------------------ variable retype planner

def access_leaf(unit, member, parents, key):
    """(leaf node, byte offset, leaf type, store_only) of `base->m(.n)*` starting at an arrow MemberExpr."""
    off = A.member_offset(unit, key, member.get('name'))
    if off is None:
        return None
    leaf, p = member, parents.get(id(member))
    while p is not None and p.get('kind') == 'MemberExpr' and not p.get('isArrow') and A.kids(p)[0] is leaf:
        inner = unit.T.record(C.qtype(leaf))
        sub = A.member_offset(unit, inner, p.get('name')) if inner else None
        if sub is None:
            return None
        off += sub
        leaf, p = p, parents.get(id(p))
    outer, holder = up(parents, leaf)
    store = (holder is not None and holder.get('kind') == 'BinaryOperator' and holder.get('opcode') == '='
             and A.kids(holder)[0] is outer and (parents.get(id(holder)) or {}).get('kind') in STATEMENT_PARENTS)
    return leaf, off, C.qtype(leaf), store


def map_member(unit, target, off, leaf_type, store, old_path=None):
    """Member path of `target` at byte offset `off` giving the same access as `leaf_type`, or None."""
    tu = target.unit
    want = decay(unit.canon(leaf_type))
    vol = unit.volatile(leaf_type)
    cands = [(p, t) for p, t, _ in tu.leaves_at(target.key, off) if not PAD.search(p)]
    if old_path and any(p == old_path and decay(tu.canon(t)) == want for p, t in cands):
        return old_path
    # canon() folds every function pointer to 'fnptr*': prefer the member spelled exactly like the access
    exact = spelled(str(leaf_type))
    for p, t in cands:
        if spelled(str(t)) == exact and tu.volatile(t) == vol:
            return p
    if want == 'fnptr*':
        # kit_v2: a function pointer maps only to the member with the same signature after typedef expansion
        # (`Callback` = void (*)(void *, ...) -> action_callback.run, never .handler); none -> unmapped (no native rollback)
        sig = fn_signature(unit, leaf_type)
        same = [p for p, t in cands if decay(tu.canon(t)) == want and fn_signature(tu, t) == sig]
        return same[0] if same else None
    for p, t in cands:
        if decay(tu.canon(t)) == want and tu.volatile(t) == vol:
            return p
    if (store or SIGN_REMAP) and want in INT_SIZES:
        # A plain store takes any same-width integer.  With a spec's "sign_remap", a load may also take the
        # same-width integer of the other signedness: the transaction's complete-TU identity proof rejects
        # every remap that changes an instruction, so only remaps the compiler cannot see survive.
        for p, t in cands:
            c = decay(tu.canon(t))
            if c in INT_SIZES and INT_SIZES[c] == INT_SIZES[want] and tu.volatile(t) == vol:
                return p
    return None


def player_guarded(unit, parents, ref, did):
    """Is `ref` inside the then-branch of `if (<param> == <player global>)` (either operand order)?"""
    node = ref
    p = parents.get(id(node))
    while p is not None:
        if p.get('kind') == 'IfStmt' and len(A.kids(p)) >= 2 and A.kids(p)[1] is node:
            cond = A.kids(p)[0]
            while cond.get('kind') in ('ParenExpr', 'ImplicitCastExpr', 'CStyleCastExpr'):
                cond = A.kids(cond)[0]
            if cond.get('kind') == 'BinaryOperator' and cond.get('opcode') == '==':
                names = set()
                for side in A.kids(cond):
                    s = side
                    while s.get('kind') in ('ParenExpr', 'ImplicitCastExpr', 'CStyleCastExpr'):
                        s = A.kids(s)[0]
                    if s.get('kind') == 'DeclRefExpr':
                        rd = s.get('referencedDecl') or {}
                        names.add('#self' if rd.get('id') == did else rd.get('name'))
                if '#self' in names and names & PLAYER_GLOBALS:
                    return True
        node, p = p, parents.get(id(p))
    return False


def address_only_member(unit, target, off, leaf, parents):
    """kit_v2 (with "byte_arith"): `(u8 *)&p->m + K` uses only the address of m - any named leaf of the target at
    the same offset gives the same address (`&((EntityRec *)p)->unk_10` -> `&p->unk_10`, the u8 there).  Only when
    the address is immediately converted by an explicit cast, so no typed pointer flows on."""
    outer, holder = up(parents, leaf)
    if (holder or {}).get('kind') != 'UnaryOperator' or holder.get('opcode') != '&':
        return None
    o2, h2 = up(parents, holder)
    if (h2 or {}).get('kind') != 'CStyleCastExpr':
        return None
    for path, lt, _ in target.unit.leaves_at(target.key, off):
        c = target.unit.canon(lt)
        if not PAD.search(path) and not c.startswith('rec:') and '[' not in c:
            return path
    return None


def tail_member(unit, target, off, leaf_type, store, parents, ref, did):
    """(tail spelling, member path) for an access past the end of `target`, or None (kit_v2 "tail_type")."""
    if not TAIL_TYPE or not target.key:
        return None
    size = (target.unit.layouts.get(target.key) or {}).get('size') or 0
    if off < size:
        return None
    if not (TAIL_ANY or player_guarded(unit, parents, ref, did)):
        return None
    tail = Target(target.unit, TAIL_TYPE)
    if not tail.key:
        return None
    path = map_member(unit, tail, off, leaf_type, store)
    return (tail.spelling, path) if path else None


def fn_signature(unit, t, depth=0):
    """A function pointer type with typedef names expanded (top level and parameters), spacing normalised."""
    s = re.sub(r'\s+', ' ', str(t or '')).strip()
    for _ in range(12):
        changed = False
        for name in re.findall(r'\b[A-Za-z_]\w*\b', s):
            if name in unit.T.typedefs and name not in ('void',):
                rep = unit.T.typedefs[name]
                if '(*' in rep and re.fullmatch(name, s):
                    s, changed = rep, True
                elif '(*' not in rep:
                    s, changed = re.sub(r'\b%s\b' % re.escape(name), rep, s), True
        if not changed:
            break
    s = re.sub(r'\b(struct|union)\s+', '', s)
    return re.sub(r'\s*([*(),])\s*', r'\1', s)


def member_path_text(unit, leaf, ref_node, text):
    """Spelled member path of a leaf (`a.b`) below the arrow on ref_node, for unchanged-path detection."""
    rng, rr = A.node_range(leaf, text), A.node_range(ref_node, text)
    if rng is None or rr is None:
        return None
    s = text[rng[0]:rng[1]]
    i = s.find('->')
    return re.sub(r'\s+', '', s[i + 2:]) if i >= 0 else None


def cast_removal_edit(parents, cast, ref, text):
    """Replace `(X *)v` (with grouping parens when they only grouped the cast) by `v`."""
    rng, vr = A.node_range(cast, text), A.node_range(ref, text)
    if rng is None or vr is None:
        return None
    outer, holder = cast, parents.get(id(cast))
    while holder is not None and holder.get('kind') == 'ParenExpr':
        outer, holder = holder, parents.get(id(holder))
    orng = A.node_range(outer, text) or rng
    if outer is not cast and not (orng[0] and (text[orng[0] - 1].isalnum() or text[orng[0] - 1] == '_')) \
            and (holder or {}).get('kind') != 'UnaryExprOrTypeTraitExpr':
        rng = orng
    return (rng[0], rng[1], text[vr[0]:vr[1]])


def macro_pointer_cast(unit, parents, ref):
    """A macro consumes the argument as a pointer of its own explicit type.

    Follow the argument through parentheses and the lvalue read only. A cast
    after arithmetic or an address-of would still depend on the formal type.
    Each occurrence in a repeated argument is checked separately.
    """
    begin = ref.get('range', {}).get('begin', {})
    if not begin.get('expansionLoc', {}).get('isMacroArgExpansion'):
        return False
    _, read = up(parents, ref)
    if (read or {}).get('castKind') != 'LValueToRValue':
        return False
    _, cast = up(parents, read)
    return ((cast or {}).get('kind') == 'CStyleCastExpr' and A.in_macro(cast)
            and cast.get('castKind') == 'BitCast' and unit.record_of_pointer(C.qtype(cast)) is not None)


def plan_retype(unit, file, fn, decl, target, edit_decl=True):
    """Edits that retype one variable (parameter or local) of `fn` to `target`, or a refusal reason.

    Returns dict(edits=[(start, end, text)], removed=casts removed, renamed=member renames,
    uses=Counter of use kinds) or dict(refused=reason, uses=...)."""
    text = unit.text(file)
    parents, nodes = parents_of(fn)
    old = C.qtype(decl)
    old_c = decay(unit.canon(old))
    old_key = unit.record_of_pointer(old)
    new_c = target.canon
    uses = collections.Counter()
    edits, removed, renamed = [], 0, 0
    did = decl.get('id')
    refs = [n for n in nodes if n.get('kind') == 'DeclRefExpr' and (n.get('referencedDecl') or {}).get('id') == did]
    local_ids = {n.get('id') for n in nodes if n.get('kind') == 'VarDecl' and n.get('storageClass') not in ('static', 'extern')}

    def refuse(why):
        return {'refused': why, 'uses': uses}

    inserted = []
    shared_from = []

    def minority(ref, spelling, why, wrap=False):
        """TRIAL: keep one use on its old type with an explicit cast; False when the use cannot be spelled."""
        vr = A.node_range(ref, text)
        if vr is None or '(' in spelling or not is_ptr(new_c) or not is_ptr(decay(unit.canon(spelling))):
            # only pointer -> pointer: an integer use means the variable holds two kinds of value, and a pointer
            # -> 32-bit integer cast is a new -Wpointer-to-int-cast site on the 64-bit native build
            return False
        name = text[vr[0]:vr[1]]
        cast = '(%s)' % spelled(spelling)
        edits.append((vr[0], vr[1], '(%s%s)' % (cast, name) if wrap else cast + name))
        inserted.append(why)
        uses['minority_' + why] += 1
        return True

    def cast_value(rhs, why):
        """TRIAL: a value stored into the retyped variable takes a cast to the new type."""
        r = A.strip_parens(rhs)
        rr = A.node_range(r, text)
        if rr is None or not is_ptr(new_c):
            return False
        src = A.strip_implicit(r)
        src_t = C.qtype(A.strip_implicit(A.kids(src)[0]) if src.get('kind') == 'CStyleCastExpr' and A.kids(src) else src)
        src_key = unit.record_of_pointer(src_t)
        if not is_ptr(decay(unit.canon(src_t))) and C.int_value(src) != 0:
            return False  # an integer stored into a pointer would be an int -> pointer pun: the variable is two things
        if src_key and src_key != target.key and (type_home(unit, spelled(src_t)) or '').startswith('include/'):
            # the value already has a shared record type: that record, not a cast to this view, is the evidence
            shared_from.append(spelled(src_t))
            return False
        inner = text[rr[0]:rr[1]]
        if r.get('kind') == 'CStyleCastExpr':
            m = re.match(r'\(\s*[^()]*?\)', inner)
            if not m:
                return False
            edits.append((rr[0], rr[0] + m.end(), '(%s)' % target.spelling))
        else:
            simple = r.get('kind') in ('DeclRefExpr', 'CallExpr', 'MemberExpr', 'ArraySubscriptExpr', 'ParenExpr',
                                       'IntegerLiteral') or (r.get('kind') == 'ImplicitCastExpr')
            edits.append((rr[0], rr[1], '(%s)%s' % (target.spelling, inner if simple else '(' + inner + ')')))
        inserted.append(why)
        uses['minority_' + why] += 1
        return True

    if decl.get('kind') == 'VarDecl' and decl.get('init') and A.kids(decl):
        rhs = A.kids(decl)[0]
        ok = value_into(unit, rhs, target, text, edits)
        if ok is None and not (TRIAL and cast_value(rhs, 'initializer')):
            return refuse('assigned_from_record:' + shared_from[0] if shared_from else 'initializer_needs_cast')
        removed += ok or 0
    for ref in refs:
        if A.in_macro(ref):
            if old_c == 'void*' and target.key and macro_pointer_cast(unit, parents, ref):
                uses['macro_pointer_cast'] += 1
                continue
            if BYTE_MACROS and byte_macro_arg(ref, text):
                uses['byte_macro'] += 1
                continue
            if TRIAL:
                e = macro_arg_cast_removal(unit, file, ref, text, new_c)
                if e:
                    edits.append(e)
                    removed += 1
                    uses['macro_arg_cast_to_new'] += 1
                else:
                    uses['macro_left'] += 1   # left as written: the native check and the compile trial decide
                continue
            return refuse('use_in_macro')
        node, p = up(parents, ref)
        k = (p or {}).get('kind')
        if k == 'MemberExpr' and p.get('isArrow'):
            # p->m (array decays never reach here: an arrow base is a pointer rvalue)
            pass
        if k == 'BinaryOperator' and p.get('opcode') == '=' and A.kids(p)[0] is node:
            uses['assigned'] += 1
            ok = value_into(unit, A.kids(p)[1], target, text, edits)
            if ok is None and not (TRIAL and cast_value(A.kids(p)[1], 'assigned')):
                return refuse('assigned_from_record:' + shared_from[0] if shared_from else 'assigned_value_needs_cast')
            removed += ok or 0
            continue
        if k == 'UnaryOperator' and p.get('opcode') == '&':
            return refuse('address_taken')
        if k == 'CompoundAssignOperator' or (k == 'UnaryOperator' and p.get('opcode') in ('++', '--')):
            if old_c == new_c:
                continue
            return refuse('modified_arithmetic')
        if not (k == 'ImplicitCastExpr' and p.get('castKind') == 'LValueToRValue'):
            if k == 'UnaryExprOrTypeTraitExpr':
                uses['sizeof'] += 1
                continue
            return refuse('use_' + str(k))
        node, q = up(parents, p)
        qk = (q or {}).get('kind')
        if qk == 'MemberExpr' and q.get('isArrow'):
            uses['member'] += 1
            if not old_key:
                return refuse('member_on_non_record')
            got = access_leaf(unit, q, parents, old_key)
            if got is None:
                return refuse('member_offset_unknown')
            leaf, off, lt, store = got
            if target.key == old_key:
                continue
            if not target.key:
                return refuse('member_access_needs_record')
            path = map_member(unit, target, off, lt, store, member_path_text(unit, leaf, ref, text))
            if path is None and BYTE_ARITH:
                path = address_only_member(unit, target, off, leaf, parents)
            if path is None:
                tm = tail_member(unit, target, off, lt, store, parents, ref, did)
                lr, vr = A.node_range(leaf, text), A.node_range(ref, text)
                if tm and lr is not None and vr is not None:
                    edits.append((lr[0], lr[1], '((%s)%s)->%s' % (tm[0], text[vr[0]:vr[1]], tm[1])))
                    renamed += 1
                    uses['tail_cast'] += 1
                    continue
                return refuse('member_unmapped@0x%X:%s' % (off, unit.canon(lt)))
            if path == member_path_text(unit, leaf, ref, text):
                continue
            lr, vr = A.node_range(leaf, text), A.node_range(ref, text)
            if lr is None or vr is None:
                return refuse('member_in_macro')
            edits.append((lr[0], lr[1], text[vr[0]:vr[1]] + '->' + path))
            renamed += 1
            continue
        if qk == 'CStyleCastExpr':
            cast_t = C.qtype(q)
            cc = decay(unit.canon(cast_t))
            if cc == new_c and is_ptr(new_c) or (cc == new_c and new_c in INT_SIZES):
                e = cast_removal_edit(parents, q, ref, text)
                if e is None and TRIAL:
                    uses['macro_left'] += 1
                    continue
                if e is None:
                    return refuse('cast_in_macro')
                edits.append(e)
                removed += 1
                uses['cast_to_new'] += 1
                continue
            vkey = unit.record_of_pointer(cast_t)
            node2, holder = up(parents, q)
            if vkey and target.key and holder is not None and holder.get('kind') == 'MemberExpr' and holder.get('isArrow'):
                # ((V *)p)->m: rename onto the new record when an exact member exists (one cast fewer)
                got = access_leaf(unit, holder, parents, vkey)
                if got is not None:
                    leaf, off, lt, store = got
                    path = map_member(unit, target, off, lt, store)
                    lr, vr = A.node_range(leaf, text), A.node_range(ref, text)
                    if path is not None and lr is not None and vr is not None:
                        edits.append((lr[0], lr[1], text[vr[0]:vr[1]] + '->' + path))
                        removed += 1
                        uses['view_cast_merged'] += 1
                        continue
                    tm = tail_member(unit, target, off, lt, store, parents, ref, did) if path is None else None
                    if tm and lr is not None and vr is not None:
                        # ((V *)p)->m past the record: ((TAIL *)p)->member (one cast for one cast)
                        edits.append((lr[0], lr[1], '((%s)%s)->%s' % (tm[0], text[vr[0]:vr[1]], tm[1])))
                        uses['tail_cast'] += 1
                        continue
            uses['explicit_cast'] += 1
            continue
        if qk == 'ImplicitCastExpr':
            ck = q.get('castKind')
            if ck in ('PointerToBoolean', 'IntegralToBoolean'):
                uses['truth'] += 1
                continue
            dst = decay(unit.canon(C.qtype(q)))
            node3, r = up(parents, q)
            # a void * flowing into a comparison or condition stays fine
            if (r or {}).get('kind') == 'BinaryOperator' and r.get('opcode') in ('==', '!=', '<', '>', '<=', '>='):
                e = compare_uncast_edit(unit, r, node3, new_c, text)
                if e:
                    edits.append(e)
                    removed += 1
                    uses['compare_uncast'] += 1
                    continue
                if comparison_ok(unit, r, node3, new_c):
                    uses['compare'] += 1
                    continue
                e = compare_uncast_edit(unit, r, node3, new_c, text)
                if e:
                    edits.append(e)
                    removed += 1
                    uses['compare_uncast'] += 1
                    continue
                if TRIAL and minority(ref, old, 'compare'):
                    continue
                return refuse('compare_needs_cast')
            if (r or {}).get('kind') == 'BinaryOperator' and r.get('opcode') in ('+', '-', '*', '/', '&', '|', '^', '<<', '>>', '%'):
                if is_ptr(new_c) != is_ptr(old_c):
                    return refuse('arithmetic')
                uses['arithmetic'] += 1
                if old_c == new_c:
                    continue
                return refuse('arithmetic')
            if not assignable(dst, new_c):
                # spec "alias_cast": a local alias of the parameter keeps its own view (`V *a = p;`): spell the
                # conversion as an explicit cast; the per-function debt guard keeps it only when the retype
                # removes more casts than it adds.
                if ALIAS_CAST and dst.endswith('*') and (r or {}).get('kind') == 'VarDecl':
                    vr = A.node_range(ref, text)
                    if vr is None:
                        return refuse('converted_in_macro')
                    edits.append((vr[0], vr[0], '(%s)' % spelled(C.qtype(q))))
                    uses['alias_cast'] += 1
                    continue
                if TRIAL and minority(ref, spelled(C.qtype(q)), 'converted'):
                    continue
                return refuse('converted_to_' + dst)
            uses['converted'] += 1
            continue
        # no conversion node: the context expected the old type itself
        if qk in ('IfStmt', 'WhileStmt', 'DoStmt', 'ForStmt', 'ConditionalOperator') or \
                (qk == 'UnaryOperator' and q.get('opcode') == '!') or \
                (qk == 'BinaryOperator' and q.get('opcode') in ('&&', '||')):
            uses['truth'] += 1
            continue
        if qk == 'BinaryOperator' and q.get('opcode') in ('==', '!=', '<', '>', '<=', '>='):
            e = compare_uncast_edit(unit, q, node, new_c, text)
            if e:
                edits.append(e)
                removed += 1
                uses['compare_uncast'] += 1
                continue
            if comparison_ok(unit, q, node, new_c):
                uses['compare'] += 1
                continue
            e = compare_uncast_edit(unit, q, node, new_c, text)
            if e:
                edits.append(e)
                removed += 1
                uses['compare_uncast'] += 1
                continue
            if TRIAL and minority(ref, old, 'compare'):
                continue
            return refuse('compare_needs_cast')
        if qk == 'CallExpr' and A.kids(q)[0] is not node:
            if not prototyped(q):
                uses['passed_unprototyped'] += 1
                continue
            if assignable(old_c, new_c):
                uses['passed'] += 1
                continue
            if TRIAL and minority(ref, old, 'passed'):
                continue
            return refuse('passed_as_' + old_c)
        if qk in ('ReturnStmt', 'VarDecl', 'InitListExpr') or (qk == 'BinaryOperator' and q.get('opcode') == '='):
            if assignable(old_c, new_c):
                uses['stored'] += 1
                continue
            # kit_v2: a local alias keeps the old view (`u8 *a = p;` -> `u8 *a = (u8 *)p;`), as alias_cast does
            # for converted aliases; the per-function debt guard decides
            if ALIAS_CAST and is_ptr(old_c) and (qk == 'VarDecl' or (
                    qk == 'BinaryOperator' and A.kids(q)[1] is node and local_lhs(A.kids(q)[0], local_ids))):
                vr = A.node_range(ref, text)
                if vr is None:
                    return refuse('stored_in_macro')
                edits.append((vr[0], vr[0], '(%s)' % spelled(old)))
                uses['alias_cast'] += 1
                continue
            if TRIAL and minority(ref, old, 'stored'):
                continue
            return refuse('stored_as_' + old_c)
        if qk == 'ArraySubscriptExpr' or (qk == 'UnaryOperator' and q.get('opcode') == '*'):
            if old_c == new_c:
                continue
            e = byte_view_edit(unit, q, node, ref, old_c, new_c, text, parents, target)
            if e:
                edits.append(e)
                uses['byte_arith'] += 1
                continue
            if TRIAL and is_ptr(old_c) and minority(ref, old, 'dereference' if qk == 'UnaryOperator' else 'subscript',
                                                    wrap=qk == 'ArraySubscriptExpr'):
                continue
            return refuse('dereference' if qk == 'UnaryOperator' else 'subscript')
        if qk == 'BinaryOperator' and q.get('opcode') in ('+', '-'):
            if old_c == new_c:
                continue
            e = byte_view_edit(unit, q, node, ref, old_c, new_c, text, parents, target)
            if e:
                edits.append(e)
                uses['byte_arith'] += 1
                continue
            if TRIAL and target.key and q.get('opcode') == '+' and A.kids(q)[0] is node:
                # `p + K` handed on as a void *: the address of the member at +K (`&p->m`), no cast
                e = member_address_edit(unit, target, q, ref, parents, text)
                if e:
                    edits.append(e)
                    uses['member_address'] += 1
                    continue
            if TRIAL and q.get('opcode') == '-' and A.kids(q)[0] is node:
                e = node_header_edit(unit, q, ref, parents, text)
                if e:
                    edits.append(e)
                    uses['node_header'] += 1
                    continue
            if TRIAL and is_ptr(old_c) and minority(ref, void_arith_spelling(unit, q, parents, old_c, old),
                                                    'pointer_arithmetic'):
                continue
            return refuse('pointer_arithmetic')
        if qk == 'BinaryOperator' and q.get('opcode') == ',':
            uses['comma'] += 1
            continue
        return refuse('use_' + str(qk))
    if edit_decl and old_c != new_c:
        e = decl_spelling_edit(unit, file, decl, parents, target.spelling)
        if isinstance(e, str):
            return refuse(e)
        edits.append(e)
    return {'edits': edits, 'removed': removed, 'renamed': renamed, 'uses': uses, 'inserted': len(inserted)}


def node_header_edit(unit, q, ref, parents, text):
    """TRIAL (R4): `p - 0x20` handed on as a void * or an ObjectNodeHeader * is the node header: NODE_HEADER(p)."""
    if C.int_value(A.strip_implicit(A.kids(q)[1])) != 0x20 or not unit.record_of_pointer('ObjectNodeHeader *'):
        return None
    qr, vr = A.node_range(q, text), A.node_range(ref, text)
    outer, holder = up(parents, q)
    if qr is None or vr is None or (holder or {}).get('kind') != 'ImplicitCastExpr':
        return None
    dst = C.qtype(holder)
    if decay(unit.canon(dst)) != 'void*' and unit.record_of_pointer(dst) != unit.record_of_pointer('ObjectNodeHeader *'):
        return None
    return (qr[0], qr[1], 'NODE_HEADER(%s)' % text[vr[0]:vr[1]])


def void_arith_spelling(unit, q, parents, old_c, old):
    """The cast that keeps `p + K` on its old type: byte arithmetic on a void * reads as (u8 *) unless the result
    converts to another object pointer (then `(void *)p + K` keeps that implicit conversion)."""
    if old_c != 'void*':
        return old
    outer, holder = up(parents, q)
    if (holder or {}).get('kind') == 'ImplicitCastExpr' and decay(unit.canon(C.qtype(holder))) not in ('void*',):
        return old
    return 'u8 *'


def member_address_edit(unit, target, q, ref, parents, text):
    """TRIAL: `p + K` whose value converts to void * becomes `&p->m` when a named member of the target starts at K."""
    k = C.int_value(A.strip_implicit(A.kids(q)[1]))
    qr, vr = A.node_range(q, text), A.node_range(ref, text)
    if k is None or k < 0 or qr is None or vr is None:
        return None
    outer, holder = up(parents, q)
    if (holder or {}).get('kind') != 'ImplicitCastExpr' or decay(unit.canon(C.qtype(holder))) != 'void*':
        return None
    for path, lt, _ in target.unit.leaves_at(target.key, k):
        if not PAD.search(path) and '.' not in path and '[' not in path:
            return (qr[0], qr[1], '&%s->%s' % (text[vr[0]:vr[1]], path))
    return None


def macro_arg_cast_removal(unit, file, ref, text, new_c):
    """TRIAL: `((T *)p)` spelled as a macro argument at the call site (NODE_HEADER(((T *)p)->link)) is an identity
    cast once p is T *: the edit that drops it, located by spelling offsets and checked against the text."""
    b = ((ref.get('range') or {}).get('begin') or {})
    spell = b.get('spellingLoc') or {}
    exp = b.get('expansionLoc') or {}
    name = (ref.get('referencedDecl') or {}).get('name') or ''
    off = spell.get('offset')
    if off is None or not name or not exp.get('isMacroArgExpansion') or not text.isascii() or \
            spell.get('includedFrom') or (spell.get('file') and not spell['file'].endswith(file)):
        return None
    if text[off:off + len(name)] != name or re.match(r'\w', text[off + len(name):off + len(name) + 1] or ' '):
        return None
    m = re.search(r'\(\(\s*((?:struct\s+)?\w+\s*\*)\s*\)\s*$', text[max(0, off - 120):off])
    after = re.match(r'\s*\)', text[off + len(name):])
    if not m or not after:
        return None
    if decay(unit.canon(spelled(m.group(1)))) != new_c:
        return None
    start = off - (len(text[max(0, off - 120):off]) - m.start())
    return (start, off + len(name) + after.end(), name)


BYTE_MACRO = re.compile(r'^(?:[US](?:8|16|32)|PTR|PTR32|FIELD_[US](?:8|16|32))(?:_AT)?\s*\(')


def byte_macro_arg(ref, text):
    """kit_v2 "byte_macros": `U8_AT(p, 0x71)`, `S16(p, 2)` and kin cast their pointer argument to `(u8 *)` themselves,
    so the argument may have any object pointer type.  True when `ref` is spelled at the call site as the first
    argument of such a macro (the innermost macro call before it, possibly nested inside another macro's
    arguments); a macro defined in this file must spell `(u8 *)(<first parameter>)` in its body."""
    rng = ref.get('range') or {}
    b = rng.get('begin') or {}
    exp, spell = b.get('expansionLoc') or {}, b.get('spellingLoc') or {}
    name = (ref.get('referencedDecl') or {}).get('name') or ''
    if 'offset' not in exp or 'offset' not in spell or not name or not text.isascii():
        return False
    e, s = exp['offset'], spell['offset']
    if not (0 <= e < s <= len(text)) or text[s:s + len(name)] != name or re.match(r'\w', text[s + len(name):s + len(name) + 1]):
        return False
    m = re.search(r'(\w+)\s*\(\s*\(?\s*$', text[e:s])
    if not m or not BYTE_MACRO.match(m.group(1) + '('):
        return False
    local = re.search(r'(?m)^\s*#\s*define\s+%s\s*\(\s*(\w+)\s*,[^)]*\)(.*)$' % re.escape(m.group(1)), text)
    if local and not re.search(r'\(\s*u8\s*\*\s*\)\s*\(\s*%s\s*\)' % re.escape(local.group(1)), local.group(2)):
        return False  # a file-local macro of that name that does not cast its pointer argument itself
    return True


def local_lhs(lhs, local_ids):
    """Is an assignment target a plain local variable of this function (not a global, member or dereference)?"""
    while lhs.get('kind') in ('ParenExpr', 'ImplicitCastExpr'):
        lhs = A.kids(lhs)[0]
    d = (lhs.get('referencedDecl') or {}) if lhs.get('kind') == 'DeclRefExpr' else {}
    return d.get('id') in local_ids


def compare_uncast_edit(unit, cmp, node, new_c, text):
    """kit_v2 "compare_uncast": `p == (s32)q` / `p == (u8 *)q` -> `p == q` when q already converts to the new type."""
    if not COMPARE_UNCAST or not is_ptr(new_c):
        return None
    other = [x for x in A.kids(cmp) if x is not node]
    if not other:
        return None
    o = other[0]
    while o.get('kind') in ('ParenExpr', 'ImplicitCastExpr'):
        o = A.kids(o)[0]
    if o.get('kind') != 'CStyleCastExpr':
        return None
    inner = A.strip_implicit(A.kids(o)[0])
    ic = decay(unit.canon(C.qtype(inner)))
    if not is_ptr(ic) or not assignable(new_c, ic):
        return None
    rng, ir = A.node_range(other[0], text), A.node_range(A.kids(o)[0], text)
    if rng is None or ir is None:
        return None
    return (rng[0], rng[1], text[ir[0]:ir[1]].strip())


def byte_view_edit(unit, q, node, ref, old_c, new_c, text, parents, target=None):
    """kit_v2 "byte_arith": keep the byte view of a retyped byte/void * parameter where the body walks bytes.

    `p - 0x20` (the node header) -> `((ObjectNodeHeader *)p - 1)` when the value flows into a void * or an
    ObjectNodeHeader * (and that type is visible); every other `p + K`, `p - K`, `p[K]`, `*p` keeps the old
    pointer type through one explicit cast (`(u8 *)p` / `(void *)p`), so the expression's type is unchanged.
    Adds one cast per site; the per-function debt guard keeps the retype only when the folds it enables remove
    more, and the TU identity proof decides the bytes."""
    if not BYTE_ARITH or not is_ptr(new_c) or not (old_c == 'void*' or old_c[:-1] in A.BYTE_POINTEES):
        return None
    vr = A.node_range(ref, text)
    if vr is None or A.in_macro(q):
        return None
    name = text[vr[0]:vr[1]]
    k = q.get('kind')
    if k == 'BinaryOperator' and A.kids(q)[0] is not node:
        return None  # K + p / K - p: leave to a person
    if k == 'BinaryOperator' and q.get('opcode') == '-' \
            and C.int_value(A.strip_implicit(A.kids(q)[1])) == 0x20 and unit.record_of_pointer('ObjectNodeHeader *'):
        outer, holder = up(parents, q)
        dst = decay(unit.canon(C.qtype(holder))) if (holder or {}).get('kind') == 'ImplicitCastExpr' else ''
        qr = A.node_range(q, text)
        if qr is not None and (dst == 'void*' or unit.record_of_pointer(C.qtype(holder) if holder else '') ==
                               unit.record_of_pointer('ObjectNodeHeader *')):
            return (qr[0], qr[1], '((ObjectNodeHeader *)%s - 1)' % name)
    if k == 'ArraySubscriptExpr' and A.kids(q)[0] is node and target is not None and target.key:
        # p[K] with a constant K: the member at +K of the same type (p->species), else the byte view below
        kidx = C.int_value(A.strip_implicit(A.kids(q)[1]))
        qr = A.node_range(q, text)
        if kidx is not None and kidx >= 0 and qr is not None:
            outer, holder = up(parents, q)
            store = ((holder or {}).get('kind') == 'BinaryOperator' and holder.get('opcode') == '='
                     and A.kids(holder)[0] is outer and (parents.get(id(holder)) or {}).get('kind') in STATEMENT_PARENTS)
            path = map_member(unit, target, kidx, C.qtype(q), store)
            if path:
                return (qr[0], qr[1], '%s->%s' % (name, path))
    if k == 'BinaryOperator' and q.get('opcode') == '-' and old_c == 'void*' and \
            C.int_value(A.strip_implicit(A.kids(q)[1])) == 0x20 and unit.record_of_pointer('ObjectNodeHeader *'):
        # a void * header address used where no conversion happens (a void * argument or variable)
        outer, holder = up(parents, q)
        qr = A.node_range(q, text)
        hk = (holder or {}).get('kind')
        if qr is not None and (hk in ('CallExpr', 'VarDecl', 'ReturnStmt') or hk == 'BinaryOperator' and
                               holder.get('opcode') in ('=', '==', '!=') and A.kids(holder)[0] is not outer):
            return (qr[0], qr[1], '((ObjectNodeHeader *)%s - 1)' % name)
    if old_c == 'void*' and k != 'BinaryOperator':
        return None
    spelling = 'void *' if old_c == 'void*' else spelled(C.qtype(A.strip_implicit(node) if node is not ref else ref))
    if old_c != 'void*':
        spelling = {'unsigned char*': 'u8 *', 'signed char*': 's8 *', 'char*': 'char *'}.get(old_c, 'u8 *')
    return (vr[0], vr[1], '((%s)%s)' % (spelling, name))


def comparison_ok(unit, cmp, node, new_c):
    other = [x for x in A.kids(cmp) if x is not node]
    if not other:
        return False
    o = A.strip_implicit(other[0])
    if C.int_value(o) == 0:
        return True
    oc = decay(unit.canon(C.qtype(o)))
    if is_ptr(new_c):
        return is_ptr(oc)
    return not is_ptr(oc)


def value_into(unit, rhs, target, text, edits):
    """Casts removed (>= 0) when `rhs` can be stored into the retyped variable without a new cast, else None.

    An explicit cast to the old pointer type is respelled as the new type (`(u8 *)x` -> `(X *)x`), or dropped
    when its operand already has a compatible type."""
    r = A.strip_implicit(rhs)
    if C.int_value(r) == 0 and is_ptr(target.canon):
        return 0
    rc = decay(unit.canon(C.qtype(r)))
    if r.get('kind') != 'CStyleCastExpr' and assignable(target.canon, rc):
        return 0
    if r.get('kind') == 'CStyleCastExpr':
        inner = A.strip_implicit(A.kids(r)[0])
        ic = decay(unit.canon(C.qtype(inner)))
        rng = A.node_range(r, text)
        if rng is None:
            return None
        if assignable(target.canon, ic, C.int_value(inner) == 0) and (is_ptr(ic) == is_ptr(target.canon)):
            ir = A.node_range(A.kids(r)[0], text)
            if ir is None:
                return None
            inner_text = text[ir[0]:ir[1]]
            edits.append((rng[0], rng[1], inner_text))
            return 1
        m = re.match(r'\(\s*[^()]*?\)', text[rng[0]:rng[1]])
        if m and is_ptr(target.canon) and is_ptr(rc):
            edits.append((rng[0], rng[0] + m.end(), '(%s)' % target.spelling))
            return 0
    return None


def decl_spelling_edit(unit, file, decl, parents, spelling):
    """Respell a parameter's or one-declarator local's type (keeps `register`)."""
    text = unit.text(file)
    rng = A.node_range(decl, text)
    loc = (decl.get('loc') or {}).get('offset')
    if rng is None or loc is None or 'spellingLoc' in (decl.get('loc') or {}):
        return 'decl_in_macro'
    if decl.get('kind') == 'VarDecl':
        stmt = parents.get(id(decl))
        if stmt is None or stmt.get('kind') != 'DeclStmt' or len(A.kids(stmt)) != 1:
            return 'multi_declarator'
    if not text.isascii():
        loc = len(text.encode()[:loc].decode(errors='replace'))
    old = text[rng[0]:loc]
    m = re.fullmatch(r'(\s*(?:register\s+)?)((?:(?:const|volatile|struct|union|unsigned|signed)\s+)*\w+(?:\s+\w+)?\s*\**\s*)', old)
    if not m:
        return 'decl_spelling'
    new = spelling if spelling.endswith('*') else spelling + ' '
    return (rng[0] + m.end(1), loc, new)


# ---------------------------------------------------------------------------- body census (read-only)

def body_census(unit, file, fn, decl):
    """How the body uses one parameter: counts by kind, member offsets, record casts."""
    text = unit.text(file)
    parents, nodes = parents_of(fn)
    did = decl.get('id')
    old_key = unit.record_of_pointer(C.qtype(decl))
    out = {'uses': collections.Counter(), 'offsets': collections.Counter(), 'views': collections.Counter(),
           'conversions': collections.Counter()}
    for ref in nodes:
        if ref.get('kind') != 'DeclRefExpr' or (ref.get('referencedDecl') or {}).get('id') != did:
            continue
        node, p = up(parents, ref)
        k = (p or {}).get('kind')
        if k == 'ImplicitCastExpr' and p.get('castKind') == 'LValueToRValue':
            node, q = up(parents, p)
            qk = (q or {}).get('kind')
            if qk == 'MemberExpr' and q.get('isArrow') and old_key:
                got = access_leaf(unit, q, parents, old_key)
                if got:
                    out['offsets']['0x%X:%s' % (got[1], unit.canon(got[2]))] += 1
                out['uses']['member'] += 1
            elif qk == 'CStyleCastExpr':
                v = unit.record_of_pointer(C.qtype(q))
                if v:
                    out['views'][v] += 1
                    out['uses']['record_cast'] += 1
                else:
                    t = decay(unit.canon(C.qtype(q)))
                    out['uses']['byte_cast' if t[:-1] in A.BYTE_POINTEES else 'scalar_cast' if is_ptr(t) else 'int_cast'] += 1
            elif qk == 'ImplicitCastExpr':
                out['conversions'][decay(unit.canon(C.qtype(q)))] += 1
                out['uses']['converted'] += 1
            elif qk in ('ArraySubscriptExpr',) or (qk == 'UnaryOperator' and q.get('opcode') == '*'):
                out['uses']['deref'] += 1
            elif qk == 'BinaryOperator' and q.get('opcode') in ('+', '-', '&', '|', '^', '<<', '>>', '*', '/', '%'):
                out['uses']['arithmetic'] += 1
            elif qk == 'BinaryOperator' and q.get('opcode') in ('==', '!=', '<', '>', '<=', '>='):
                out['uses']['compare'] += 1
            elif qk == 'CallExpr':
                out['uses']['passed'] += 1
            else:
                out['uses'][str(qk)] += 1
        elif k == 'BinaryOperator' and p.get('opcode') == '=':
            out['uses']['assigned'] += 1
        else:
            out['uses'][str(k)] += 1
    return out


def body_summary(b):
    parts = ['%s=%d' % kv for kv in sorted(b['uses'].items())]
    if b['offsets']:
        parts.append('offsets=' + ','.join(sorted(b['offsets'])[:12]))
    if b['views']:
        parts.append('views=' + ','.join('%s:%d' % kv for kv in b['views'].most_common(4)))
    if b['conversions']:
        parts.append('to=' + ','.join('%s:%d' % kv for kv in b['conversions'].most_common(4)))
    return ' '.join(parts)


# ----------------------------------------------------------------------------- native probe (census)

def native_keys(root, path, stdin_text=None, cwd_rel=None):
    """Strict native errors of one source: list of (line, col, message)."""
    cmd = ['nice', '-n', '10'] + NATIVE
    if stdin_text is not None:
        cmd += ['-iquote', str(Path(cwd_rel).parent), '-x', 'c', '-']
    else:
        cmd += [path]
    r = subprocess.run(cmd, cwd=root, text=True, capture_output=True, input=stdin_text)
    out = []
    for m in DIAG.finditer(r.stderr):
        out.append((m.group(1), int(m.group(2)), int(m.group(3)), m.group(4)))
    return r.returncode, out


def native_kind(message):
    """kit_v2: an error keyed without its spelled types.  A pre-existing incompatible-pointer error whose operand
    type is the retyped function or parameter keeps its key (`assigning to 's32 *' from 'void (*)(s32, ...)'` and
    `... from 'void (*)(ActorRecord *, ...)'` are one error); any new error still raises the per-file count."""
    return re.sub(r"'[^']*'( \(aka '[^']*'\))?", "'T'", message)


def line_map(old, new):
    """{new line number: old line number} for unchanged lines (1-based)."""
    sm = difflib.SequenceMatcher(a=old.splitlines(), b=new.splitlines(), autojunk=False)
    out = {}
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            for k in range(i2 - i1):
                out[j1 + k + 1] = i1 + k + 1
    return out


def probe_source(job):
    root, path, edits = job
    import tools.proto.prototypes as P
    text = (Path(root) / path).read_text()
    rc0, base = native_keys(root, path, text, path)
    base_keys = collections.Counter((f, m) for f, _, _, m in base)
    out = []
    for e in edits:
        try:
            new = P.rewrite(text, [e])
        except Exception as exc:  # noqa: BLE001
            out.append(dict(file=path, symbol=e.symbol, status='rewrite_error', errors=[str(exc)[:200]]))
            continue
        rc, after = native_keys(root, path, new, path)
        lm = line_map(text, new)
        extra = collections.Counter((f, m) for f, _, _, m in after) - base_keys
        errs = [(path if f == '<stdin>' else f, lm.get(l, 0) if f == '<stdin>' else l, c, m)
                for f, l, c, m in after if (f, m) in extra]
        if errs:
            out.append(dict(file=path, symbol=e.symbol, status='native_type_error', errors=errs, edit=asdict(e)))
        elif rc and not rc0:
            out.append(dict(file=path, symbol=e.symbol, status='compile_error', errors=[], edit=asdict(e)))
        else:
            out.append(dict(file=path, symbol=e.symbol, status='ok', errors=[], edit=asdict(e)))
    return out


def probe_header(root, e, consumers, cap=8):
    """Probe a header declaration edit by rewriting it in place (private root) and compiling consumers."""
    import tools.proto.prototypes as P
    hp = Path(root) / e.file
    text = hp.read_text()
    try:
        new = P.rewrite(text, [e])
    except Exception as exc:  # noqa: BLE001
        return dict(file=e.file, symbol=e.symbol, status='rewrite_error', errors=[str(exc)[:200]])
    calling = [c for c in consumers if re.search(r'\b' + re.escape(e.symbol) + r'\s*\(', (Path(root) / c).read_text())][:cap]
    if not calling:
        return dict(file=e.file, symbol=e.symbol, status='header_no_calling_consumer', errors=[], edit=asdict(e))
    before = {c: native_keys(root, c) for c in calling}
    try:
        hp.write_text(new)
        after = {c: native_keys(root, c) for c in calling}
    finally:
        hp.write_text(text)
    errs = []
    for c in calling:
        extra = collections.Counter((f, m) for f, _, _, m in after[c][1]) - \
            collections.Counter((f, m) for f, _, _, m in before[c][1])
        errs += [(f, l, col, m) for f, l, col, m in after[c][1] if (f, m) in extra and f.endswith('.c')]
    return dict(file=e.file, symbol=e.symbol, status='native_type_error' if errs else 'ok', errors=errs, edit=asdict(e))


# ----------------------------------------------------------------------------------------- census

class Units:
    """Lazily parsed clang units of single source files (current text)."""

    def __init__(self, root):
        self.root, self.cache = Path(root), {}

    def get(self, rel):
        if rel not in self.cache:
            try:
                unit, err = A.clang_unit(self.root, rel)
            except Exception as exc:  # noqa: BLE001
                unit, err = None, str(exc)[-200:]
            self.cache[rel] = unit
        return self.cache[rel]

    def drop(self, rels):
        for r in rels:
            self.cache.pop(r, None)


def in_scope(path, scope, exclude=()):
    ok = not scope or any(path == p or path.startswith(p.rstrip('/') + '/') for p in scope)
    return ok and not any(path == p or path.startswith(p.rstrip('/') + '/') for p in exclude)


def calls_in(unit, file, symbol):
    """[(function decl, CallExpr)] calling `symbol` in `file`."""
    out = []
    for f, fn in unit.functions({file}):
        for n, _ in A.walk(fn):
            if n.get('kind') == 'CallExpr' and callee_name(n) == symbol:
                out.append((fn, n))
    return out


def holder_of(unit, fn, arg):
    """Classify the expression a caller passes: (kind, decl or cast node)."""
    a = A.strip_parens(arg)
    while a.get('kind') == 'ImplicitCastExpr' and a.get('castKind') in ('LValueToRValue', 'BitCast', 'NoOp',
                                                                          'ArrayToPointerDecay', 'IntegralCast'):
        a = A.strip_parens(A.kids(a)[0])
    if a.get('kind') == 'DeclRefExpr':
        ref = a.get('referencedDecl') or {}
        if ref.get('kind') in ('VarDecl', 'ParmVarDecl'):
            for n, _ in A.walk(fn):
                if n.get('id') == ref.get('id') and n.get('kind') == ref.get('kind'):
                    if n.get('kind') == 'VarDecl' and n.get('storageClass') in ('static', 'extern'):
                        return 'static_or_global', n
                    return ('local' if n.get('kind') == 'VarDecl' else 'own_parameter'), n
            return 'global', None
        return 'other_ref', None
    if a.get('kind') == 'CStyleCastExpr':
        return 'cast', a
    if a.get('kind') == 'MemberExpr':
        return 'field', None
    if a.get('kind') == 'CallExpr':
        return 'call_result', None
    if a.get('kind') == 'UnaryOperator' and a.get('opcode') == '&':
        return 'address_of', None
    if C.int_value(a) is not None:
        return 'constant', None
    return 'expression', None


def census(root, scope, symbols=(), exclude=(), workers=4, log=print, def_scope=None):
    """Probe declarations and analyse every refused parameter. Returns (rows, sites, probes)."""
    import tools.proto.prototypes as P
    import layout_compile_identity as L  # noqa: F401  (import check: tools path)
    root = Path(root).resolve()
    t0 = time.time()
    corpus, types, remaining, edits, holds = P.candidates(root, scope, symbols=symbols)
    edits = [e for e in edits if in_scope(e.file, scope, exclude)]
    log('candidates: %d proposed declarations, %d holds (%.0fs)' % (len(edits), len(holds), time.time() - t0))
    src = collections.defaultdict(list)
    hdr = []
    for e in edits:
        (hdr.append(e) if e.file.endswith('.h') else src[e.file].append(e))
    probes = []
    with ThreadPoolExecutor(workers) as pool:
        for res in pool.map(probe_source, [(str(root), p, es) for p, es in sorted(src.items())]):
            probes.extend(res)
    rev = collections.defaultdict(list)
    for c in corpus.c_files:
        if c.startswith('src/'):
            for h in corpus.closure(c):
                rev[h].append(c)
    for e in hdr:
        probes.append(probe_header(str(root), e, sorted(rev.get(e.file, []))))
    log('probe: %s (%.0fs)' % (dict(collections.Counter(p['status'] for p in probes)), time.time() - t0))
    refused = [p for p in probes if p['status'] == 'native_type_error']
    rows, sites = analyse(root, refused, edits, log, def_scope)
    log('analysis: %d parameters, %d failing arguments (%.0fs)' % (len(rows), len(sites), time.time() - t0))
    held = [h for h in holds if in_scope(h['file'], scope, exclude)]
    return rows, sites, probes, dict(remaining=len(remaining), proposed=len(edits), held=held,
                                     holds=dict(collections.Counter(h['reason'].split(':')[0] for h in held)))


def gather_calls(units, files, symbol, nparams=None):
    """Every call of `symbol` in `files`: per parameter index, [(file, unit, fn, call, arg, type, null)]."""
    per_param, arity = collections.defaultdict(list), []
    for cf in sorted(files):
        cu = units.get(cf)
        if cu is None:
            continue
        for cfn, call in calls_in(cu, cf, symbol):
            args = A.kids(call)[1:]
            if nparams is not None and len(args) != nparams:
                arity.append('arity:%s:%d/%d' % (cf, len(args), nparams))
            for i, arg in enumerate(args if nparams is None else args[:nparams]):
                inner = A.strip_implicit(arg)
                per_param[i].append((cf, cu, cfn, call, arg, C.qtype(inner), C.int_value(inner) == 0))
    return per_param, arity


def evaluate_param(dunit, dpath, fn, pdecl, calls, editable=None):
    """Candidate types for one parameter and the proposal. `editable(file)` limits holder fixes."""
    cur = C.qtype(pdecl)
    cur_c = decay(dunit.canon(cur))
    b = body_census(dunit, dpath, fn, pdecl)
    cands = [(spelled(cur), dunit)]
    for t in [x[5] for x in calls]:
        ts = spelled(t)
        if ts not in [c[0] for c in cands]:
            cands.append((ts, next(x[1] for x in calls if spelled(x[5]) == ts)))
    # what callers cast away at the call (`f((u8 *)position)`): the operand is the real object
    for x in calls:
        a = A.strip_parens(x[4])
        while a.get('kind') == 'ImplicitCastExpr' and A.kids(a):
            a = A.strip_parens(A.kids(a)[0])
        if a.get('kind') == 'CStyleCastExpr':
            ts = spelled(C.qtype(A.strip_implicit(A.kids(a)[0])))
            if is_ptr(ts) and ts not in [c[0] for c in cands]:
                cands.append((ts, x[1]))
    # record types the body itself casts the parameter to (D1/D3: s32 / void * holders of a record)
    for key, _ in b['views'].most_common():
        name = key if re.match(r'^[A-Za-z_]\w*$', key) else ''
        if name:
            ts = spelled(name + ' *')
            if ts not in [c[0] for c in cands]:
                cands.append((ts, dunit))
    evaluated = []
    for ts, tu in cands:
        if '[' in ts or '(' in ts:
            continue
        tgt = Target(tu, ts)
        if not tgt.canon or tgt.home is None:
            continue        # a name this unit cannot see
        if tgt.canon != cur_c and not is_ptr(tgt.canon):
            continue        # never trade a parameter for an integer: pointers are the readable contract
        bad = [x for x in calls if not assignable(tgt.canon, decay(x[1].canon(x[5])), x[6])]
        if tgt.canon == cur_c:
            plan = {'edits': [], 'removed': 0, 'uses': collections.Counter()}
        elif tgt.home and tgt.home.startswith('src/') and tgt.home != dpath:
            plan = {'refused': 'private_type_in_' + tgt.home}
        else:
            plan = plan_retype(dunit, dpath, fn, pdecl, target_in(dunit, tgt))
            cur_key = dunit.record_of_pointer(cur)
            if plan.get('renamed') and cur_key and not GENERATED.match(cur_key):
                # a named record keeps its member names: its callers' holders change instead
                plan = {'refused': 'named_record_members_would_be_renamed'}
        fixes = []
        for x in bad:
            f = holder_fix(x, tgt)
            if f['fix'] != 'none' and editable is not None and not editable(x[0]):
                f = dict(f, fix='none', why='caller_not_editable:' + x[0])
            fixes.append(f)
        evaluated.append(dict(type=ts, target=tgt, bad=bad, plan=plan, fixes=fixes,
                              fixable=all(f['fix'] != 'none' for f in fixes)))
    choice, klass, why = choose(evaluated, cur, cur_c, b)
    return dict(cur=spelled(cur), cur_c=cur_c, body=b, evaluated=evaluated, choice=choice, klass=klass, why=why)


def candidates_text(evaluated):
    return ';'.join('%s[%s%s]' % (e['type'], 'ok' if 'edits' in e['plan'] else e['plan']['refused'],
                                  '' if not e['bad'] else ',%d bad,%s' % (len(e['bad']), 'fixable' if e['fixable'] else
                                                                         'unfixable:' + next(f.get('why', '') for f in e['fixes'] if f['fix'] == 'none')))
                    for e in evaluated)


def arg_at(unit, file, symbol, line, col):
    """(fn, call, index, arg) of the argument of a `symbol` call starting at line:col."""
    for cfn, call in calls_in(unit, file, symbol):
        for i, arg in enumerate(A.kids(call)[1:]):
            b = (arg.get('range') or {}).get('begin') or {}
            if b.get('_l') == line and b.get('col') == col:
                return cfn, call, i, arg
    return None


def sdk_failures(units, probes):
    """Failing arguments of SDK stand-in calls: [(param, expected spelling, x tuple)] from native diagnostics."""
    out = []
    for p in probes:
        for f, l, c, m in p['errors']:
            mm = PASSING.search(m)
            cu = units.get(f)
            hit = arg_at(cu, f, p['symbol'], l, c) if cu is not None and mm else None
            if not hit:
                out.append((None, mm.group(2) if mm else '', (f, cu, None, None, None, mm.group(1) if mm else m[:80], False)))
                continue
            cfn, call, i, arg = hit
            inner = A.strip_implicit(arg)
            out.append((i, mm.group(2), (f, cu, cfn, call, arg, C.qtype(inner), C.int_value(inner) == 0)))
    return out


def analyse(root, refused, edits, log=print, def_scope=None):
    units = Units(root)
    by_symbol = collections.defaultdict(list)
    for p in refused:
        by_symbol[(p['symbol'], p['edit']['definition'])].append(p)
    rows, sites = [], []
    for (symbol, definition), probes in sorted(by_symbol.items()):
        base = dict(symbol=symbol, definition=definition)
        if ':' not in definition:
            # SDK stand-in: the contract is fixed; only the callers' holders can change
            per = collections.defaultdict(list)
            for i, expected, x in sdk_failures(units, probes):
                per[(i, expected)].append(x)
            for (i, expected), xs in sorted(per.items(), key=lambda kv: (str(kv[0][0]), kv[0][1])):
                fixes = []
                for x in xs:
                    if x[2] is None:
                        fixes.append(dict(holder='unlocated', fix='none', why='argument_not_located'))
                        continue
                    tgt = Target(x[1], expected)
                    fixes.append(holder_fix(x, tgt) if tgt.canon else dict(holder='?', fix='none', why='type_not_visible'))
                ok = all(f['fix'] != 'none' for f in fixes)
                counts = collections.Counter(spelled(x[5]) for x in xs)
                rows.append(dict(base, param='' if i is None else i, name='', current=spelled(expected),
                                 callers=';'.join('%s:%d' % kv for kv in counts.most_common()), failing=len(xs),
                                 caller_files=len({x[0] for x in xs}), body='', candidates='',
                                 proposed=spelled(expected) if ok else '', klass='sdk_contract',
                                 fix_side='callers' if ok else 'none',
                                 reason='' if ok else ';'.join(sorted({f.get('why', '') for f in fixes if f['fix'] == 'none'}))[:300]))
                for x, f in zip(xs, fixes):
                    sites.append(dict(base, caller=x[0], line=(x[4] or {}).get('range', {}).get('begin', {}).get('_l', '') if x[4] else '',
                                      param='' if i is None else i, passed=spelled(x[5]), expected=spelled(expected),
                                      holder=f['holder'], fix=f['fix'], message=f.get('why', '')))
            continue
        dpath, dname = definition.rsplit(':', 1)
        dunit = units.get(dpath)
        fn = find_function(dunit, dpath, dname) if dunit else None
        if fn is None:
            rows.append(dict(base, param='*', klass='definition_unparsed', fix_side='none',
                             reason='definition not found in its own file AST', failing=len(probes)))
            continue
        params = params_of(fn)
        callers = {f for p in probes for f, *_ in p['errors'] if f.endswith('.c')} | \
            {p['file'] for p in probes if p['file'].endswith('.c')}
        per_param, arity = gather_calls(units, callers, symbol, len(params))
        found = False
        for i, pdecl in enumerate(params):
            calls = per_param.get(i, [])
            cur_c = decay(dunit.canon(C.qtype(pdecl)))
            failing = [x for x in calls if not assignable(cur_c, decay(x[1].canon(x[5])), x[6])]
            if not failing:
                continue
            found = True
            ev = evaluate_param(dunit, dpath, fn, pdecl, calls)
            choice = ev['choice']
            counts = collections.Counter(spelled(x[5]) for x in calls)
            klass = ev['klass']
            why = ev['why']
            if def_scope is not None and not def_scope(dpath):
                why = ('definition_out_of_scope; ' + why).strip('; ')
            rows.append(dict(base, param=i, name=pdecl.get('name', ''), current=ev['cur'],
                             callers=';'.join('%s:%d' % kv for kv in counts.most_common()), failing=len(failing),
                             body=body_summary(ev['body']), candidates=candidates_text(ev['evaluated']),
                             proposed=choice['type'] if choice else '', klass=klass,
                             fix_side=('callee' if choice and not choice['bad'] else
                                       'callers' if choice and choice['type'] == ev['cur'] else
                                       'callee+callers' if choice else 'none'),
                             reason=why, caller_files=len({x[0] for x in calls}), other=';'.join(arity[:3])))
            for x in failing:
                fix = holder_fix(x, choice['target'] if choice else Target(dunit, ev['cur']))
                sites.append(dict(base, caller=x[0], line=(x[3].get('range') or {}).get('begin', {}).get('_l', ''),
                                  param=i, passed=spelled(x[5]), expected=spelled(ev['cur']), holder=fix['holder'],
                                  fix=fix['fix'], message=fix.get('why', '')))
        if not found:
            msgs = sorted({m[:120] for p in probes for *_, m in p['errors']})
            rows.append(dict(base, param='*', klass='return_or_other' if not arity else 'arity', fix_side='none',
                             failing=sum(len(p['errors']) for p in probes),
                             reason=(';'.join(arity[:2]) + ' ' + ' | '.join(msgs[:2])).strip()[:300]))
    return rows, sites


def holder_fix(x, target):
    """Can the failing argument be made compatible with `target` by retyping its holder (no new cast)?"""
    cf, cu, cfn, call, arg, atype, null = x
    kind, node = holder_of(cu, cfn, arg)
    if assignable(target.canon, decay(cu.canon(atype)), null):
        return dict(holder=kind, fix='compatible')
    if kind in ('local', 'own_parameter'):
        if is_ptr(decay(cu.canon(C.qtype(node)))) and not is_ptr(target.canon):
            return dict(holder=kind, fix='none', why='holder_pointer_to_integer')
        if target.home and target.home.startswith('src/') and target.home != cf:
            return dict(holder=kind, fix='none', why='private_target_type')
        tg = target_in(cu, target)
        plan = plan_retype(cu, cf, cfn, node, tg)
        if 'refused' in plan:
            return dict(holder=kind, fix='none', why=plan['refused'])
        return dict(holder=kind, fix='retype_' + kind, plan=plan, decl=node, target=tg)
    if kind == 'cast':
        inner = A.strip_implicit(A.kids(node)[0])
        ic = decay(cu.canon(C.qtype(inner)))
        if assignable(target.canon, ic, C.int_value(inner) == 0) and is_ptr(ic) == is_ptr(target.canon):
            return dict(holder=kind, fix='drop_cast', cast=node)
        return dict(holder=kind, fix='none', why='cast_operand_' + ic)
    return dict(holder=kind, fix='none', why=kind)


def target_in(unit, target):
    """The same target type expressed in another unit (layouts from the unit that sees the type)."""
    if unit is target.unit:
        return target
    t = Target(unit, target.spelling)
    if t.canon == target.canon and (t.key or not target.key):
        return t
    # not visible in this unit: keep the defining unit's layout and canonical form
    t.canon, t.key, t.unit, t.home = target.canon, target.key, target.unit, target.home
    t.needs_header = True
    return t


def choose(evaluated, cur, cur_c, body):
    """Pick the proposal: (evaluated entry or None, class, reason)."""
    cur_s = spelled(cur)
    klass = classify(cur_c, [e for e in evaluated])
    ok = [e for e in evaluated if 'edits' in e['plan'] and e['fixable']]
    if not ok:
        reasons = sorted({e['plan'].get('refused', '') for e in evaluated if 'refused' in e['plan']} |
                         {f.get('why', '') for e in evaluated for f in e['fixes'] if f['fix'] == 'none'})
        return None, klass, ';'.join(r for r in reasons if r)[:300] or 'no_candidate'

    def rank(e):
        # a shared record beats a census view, which beats a byte/void/scalar pointer; then fewest holder
        # changes, then most casts removed
        name = type_name(e['type'])
        fixes = sum(f['fix'] != 'compatible' for f in e['fixes'])
        kind = strength(name) if e['target'].key else 2
        return (kind, fixes, -e['plan'].get('removed', 0), e['type'] != cur_s, e['type'])
    best = sorted(ok, key=rank)[0]
    return best, klass, ''


def classify(cur_c, evaluated):
    passed = {decay(e['target'].canon) for e in evaluated[1:]}
    if not is_ptr(cur_c):
        return 'int_param_pointer_args' if any(is_ptr(p) for p in passed) else 'scalar_mismatch'
    if any(not is_ptr(p) for p in passed):
        return 'pointer_param_int_args'
    cur_key = evaluated[0]['target'].key if evaluated else None
    if cur_key and GENERATED.match(cur_key):
        return 'view_param'
    if cur_key:
        return 'record_param_mismatch'
    if cur_c[:-1] in A.BYTE_POINTEES or cur_c == 'void*':
        return 'byte_param'
    return 'scalar_pointer_param'


# ------------------------------------------------------------------------------------------ outputs

CENSUS_FIELDS = ['symbol', 'definition', 'param', 'name', 'current', 'callers', 'failing', 'caller_files', 'body',
                 'candidates', 'proposed', 'klass', 'fix_side', 'reason', 'other']
SITE_FIELDS = ['symbol', 'definition', 'caller', 'line', 'param', 'passed', 'expected', 'holder', 'fix', 'message']


def write_tsv(path, rows, fields):
    with open(path, 'w') as fh:
        fh.write('\t'.join(fields) + '\n')
        for r in rows:
            fh.write('\t'.join(str(r.get(k, '')).replace('\t', ' ').replace('\n', ' ') for k in fields) + '\n')


def read_tsv(path):
    lines = Path(path).read_text().splitlines()
    head = lines[0].split('\t')
    return [dict(zip(head, l.split('\t'))) for l in lines[1:] if l]


# ------------------------------------------------------------------------------------------ prover

class Prover:
    """Complete-TU identity against the ORIGINAL objects plus the strict native check, per transaction.

    Every accepted change is byte-identical, so a TU's original object (captured once, lazily, before the
    first change that reaches it) stays the expected object for the whole run."""

    def __init__(self, root, out, workers=4, max_closure=400, log=print):
        import layout_compile_identity as L
        self.root, self.out, self.workers, self.max_closure, self.log = Path(root), Path(out), workers, max_closure, log
        self.physical, _ = L.recipes(self.root)
        self.deps = self.load_deps()
        self.rdeps = collections.defaultdict(set)
        for tu, ds in self.deps.items():
            self.rdeps[tu].add(tu)
            for d in ds:
                self.rdeps[d].add(tu)
        self.baseline = {}
        self.receipts = []

    def load_deps(self):
        cache = self.out / 'deps.json'
        if cache.exists():
            return json.loads(cache.read_text())
        from tu_identity import _mm
        out = {}
        self.log('dependency map: %d physical TUs (clang -MM, once)' % len(self.physical))
        with ProcessPoolExecutor(max_workers=self.workers) as ex:
            for rel, deps in ex.map(_mm, [(str(self.root), p, self.physical[p]) for p in sorted(self.physical)],
                                    chunksize=32):
                out[rel] = sorted({os.path.normpath(d) for d in deps})
        cache.write_text(json.dumps(out))
        return out

    def note_include(self, file, headers):
        """A file gains #include of `headers`: every TU that sees the file now also sees them (and theirs)."""
        seen = self.rdeps.get(file, set()) | ({file} if file in self.physical else set())
        for h in headers:
            for d in {h} | header_closure(self.root, h):
                self.rdeps[d] |= seen

    def closure(self, files):
        tus = set()
        for f in files:
            tus |= self.rdeps.get(f, set())
        return sorted(tus)

    def capture(self, tus):
        from tu_identity import capture
        return {r['source']: r for r in capture(self.root, tus, self.physical, self.workers)}

    def native(self, tus):
        def one(tu):
            rc, errs = native_keys(self.root, tu)
            return tu, collections.Counter((f, native_kind(m)) for f, l, c, m in errs)
        with ThreadPoolExecutor(self.workers) as pool:
            return dict(pool.map(one, tus))

    def begin(self, files):
        """Before a transaction: closure, missing baselines and native errors on the current text."""
        orphans = [f for f in files if not self.rdeps.get(f)]
        if orphans:
            return None, None, 'no_physical_tu:' + orphans[0]
        tus = self.closure(files)
        if len(tus) > self.max_closure:
            return None, None, 'closure_too_large:%d' % len(tus)
        missing = [t for t in tus if t not in self.baseline]
        if missing:
            self.baseline.update(self.capture(missing))
        bad = [t for t in tus if 'error' in self.baseline[t]]
        if bad:
            return None, None, 'baseline_compile_error:' + bad[0]
        return tus, self.native(tus), ''

    def check(self, tus, native_before, label):
        after = self.capture(tus)
        changed = []
        for t in tus:
            a, b = after[t], self.baseline[t]
            same = 'error' not in a and all(a[k] == b[k] for k in
                                            ('raw_sha256', 'canonical_assembly_sha256', 'canonical_object_sha256'))
            if not same:
                changed.append(t)
        if changed:
            return 'identity:' + ','.join(changed[:3]) + ('' if len(changed) <= 3 else ',+%d' % (len(changed) - 3))
        nat = self.native(tus)
        gained = []
        for t in tus:
            extra = nat[t] - native_before[t]
            gained += ['%s: %s' % (f, m) for (f, m) in extra]
        if gained:
            return 'native:' + ' | '.join(sorted(set(gained))[:3])
        for t in tus:
            self.receipts.append(dict(source=t, label=label, raw_equal=True, canonical_assembly_equal=True,
                                      canonical_object_equal=True, raw_sha256=self.baseline[t]['raw_sha256']))
        return ''


# ------------------------------------------------------------------------------------------- apply

def debt(rel, text):
    import debt_check as D
    return {k: dict(v['counts']) for k, v in D.analyze(rel, text)['scopes'].items()}


def casts_of(rel, text):
    return sum(v.get('pointer_casts', 0) for v in debt(rel, text).values())


def debt_rises(rel, before, after):
    b, a = debt(rel, before), debt(rel, after)
    return [k for k, counts in a.items() if any(n > b.get(k, {}).get(c, 0) for c, n in counts.items())]


def apply_text_edits(text, edits):
    edits = sorted(set(edits), key=lambda e: (e[0], e[1]))
    for (a, b, _), (c, d, _) in zip(edits, edits[1:]):
        if b > c:
            raise ValueError('overlapping edits')
    for a, b, rep in reversed(edits):
        text = text[:a] + rep + text[b:]
    return text


GUARD = re.compile(r'\A(?:\s*(?:/\*.*?\*/|//[^\n]*))*\s*#\s*ifndef\s+(\w+)[ \t]*\n\s*#\s*define\s+\1\b[^\n]*\n', re.S)


def ensure_include(text, header_rel):
    """Add `#include "<header>"` after the last leading include (no-op when present).

    In a guarded header the include goes inside the guard: after its last include, or right after the guard's
    #define when it has none (never above #ifndef, where it would sit outside the guard)."""
    inc = header_rel.removeprefix('include/')
    if re.search(r'#\s*include\s*"' + re.escape(inc) + '"', text):
        return text
    import tools.proto.prototypes as P
    scan = P.cscan.scan(text)
    guard = GUARD.match(text)
    first_use = min((it.start for it in scan.items), default=len(text))
    includes = [d for d in scan.directives if d.kind == 'include' and d.end <= first_use and d.depth <= int(bool(guard))]
    at = includes[-1].end if includes else (guard.end() if guard else 0)
    line = '#include "%s"\n' % inc
    if at and text[at - 1] != '\n':
        line = '\n' + line
    return text[:at] + line + text[at:]


def respell_in_text(text, symbol, index, spelling):
    """Respell parameter `index` of every typed (non-definition) declaration of `symbol` in `text`.

    Returns the new text, or None when nothing changed.  Empty `()` declarations are left alone
    (prototypes.py replaces them); the parameter name is kept."""
    import tools.proto.prototypes as P
    M = P.M
    scan = P.cscan.scan(text)
    reps = []
    for it in scan.items:
        if it.kind != 'decl' or not any(d.name == symbol and d.is_function for d in it.decls):
            continue
        m = re.search(r'\b' + re.escape(symbol) + r'\s*\(', scan.masked[it.start:it.end])
        if not m:
            continue
        start = it.start + m.end() - 1
        close = P.balanced(scan.masked, start)
        inner = scan.masked[start + 1:close]
        if not inner.strip() or inner.strip() == 'void':
            continue
        depth, cuts = 0, [start + 1]
        for j in range(start + 1, close):
            ch = scan.masked[j]
            depth += ch == '('
            depth -= ch == ')'
            if ch == ',' and depth == 0:
                cuts.append(j + 1)
        cuts.append(close + 1)
        if index >= len(cuts) - 1:
            continue
        a, b = cuts[index], cuts[index + 1] - 1
        ptext = text[a:b]
        lead = ptext[:len(ptext) - len(ptext.lstrip())]
        trail = ptext[len(ptext.rstrip()):]
        toks = P.cscan.tokens(ptext.strip())
        if toks and toks[0] == 'register':
            toks = toks[1:]
        name = M.param_parts(toks)[2] if toks else ''
        if not name:
            new = spelling.rstrip()
        else:
            new = (spelling if spelling.endswith('*') else spelling + ' ') + name
        if re.sub(r'\s+', '', new) != re.sub(r'\s+', '', ptext):
            reps.append((a, b, lead + new + trail))
    return apply_text_edits(text, reps) if reps else None


class Index:
    """Built once per apply run: typed declaration files and calling files of every function name."""

    CALL = re.compile(r'\b([A-Za-z_]\w*)\s*\(')

    def __init__(self, root):
        import tools.proto.prototypes as P
        self.root = Path(root)
        corpus, types, definitions, sites = P.census(self.root)
        self.corpus, self.types, self.definitions = corpus, types, definitions
        self.typed = collections.defaultdict(set)
        self.empty = collections.defaultdict(set)
        for s in sites:
            if s.params is not None and not P.identifier_list(s.params, types.visible(s.path)):
                self.typed[s.name].add(s.path)
            else:
                self.empty[s.name].add(s.path)
        self.callers = collections.defaultdict(set)
        for c in corpus.c_files:
            for m in self.CALL.finditer(corpus.scan(c).masked):
                self.callers[m.group(1)].add(c)

    def owner_header(self, dpath):
        folders = dpath.split('/')[1:-1]
        for n in range(len(folders), 0, -1):
            h = 'include/' + '/'.join(folders[:n]) + '.h'
            if (self.root / h).is_file():
                return h
        return None


def drop_cast_edit(text, arg, cast):
    """Replace a call argument `((T *)x)` by `x` (grouping parentheses of the argument go too)."""
    rng, ir = A.node_range(arg, text), A.node_range(A.kids(cast)[0], text)
    if rng is None or ir is None:
        return None
    inner = text[ir[0]:ir[1]].strip()
    while inner.startswith('(') and inner.endswith(')') and A.balanced(inner[1:-1]):
        inner = inner[1:-1].strip()
    return (rng[0], rng[1], inner)


def respell_all(root, index, texts, headers, respells, editable):
    """Respell typed declarations for every (function, param, spelling, home, definition file); '' or reason."""
    for name, i, spelling, home, deffile in respells:
        for f in sorted(index.typed.get(name, ())):
            if f == deffile and f not in texts:
                continue
            new = respell_in_text(texts.get(f, (Path(root) / f).read_text()), name, i, spelling)
            if new is None:
                continue
            if not editable(f):
                return 'declaration_not_editable:%s:%s' % (name, f)
            texts[f] = new
            if home and type_name(spelling) and home != f:
                headers[f].add(home)
    return ''


def plan_family(root, units, index, symbol, definition, editable, def_ok):
    """Plan every text change of one family on the current text.

    Returns (dict(texts={file: new text}, touched={file: {functions}}, headers={file: {type headers}},
    summary=...), '') or (None, reason)."""
    texts, touched, headers = {}, collections.defaultdict(set), collections.defaultdict(set)
    edits = collections.defaultdict(list)
    summary = dict(params=[], holders=0, casts_dropped=0, renamed=0)
    respells = []
    if ':' not in definition:
        return None, 'sdk_family_needs_probe'
    dpath, dname = definition.rsplit(':', 1)
    if not def_ok(dpath):
        return None, 'definition_out_of_scope:' + dpath
    dunit = units.get(dpath)
    fn = find_function(dunit, dpath, dname) if dunit else None
    if fn is None:
        return None, 'definition_unparsed'
    params = params_of(fn)
    callers = index.callers.get(symbol, set()) - {dpath} | ({dpath} if len(calls_in(dunit, dpath, symbol)) else set())
    per_param, arity = gather_calls(units, callers, symbol, len(params))
    if arity:
        return None, arity[0]
    for i, pdecl in enumerate(params):
        calls = per_param.get(i, [])
        cur_c = decay(dunit.canon(C.qtype(pdecl)))
        if all(assignable(cur_c, decay(x[1].canon(x[5])), x[6]) for x in calls):
            continue
        ev = evaluate_param(dunit, dpath, fn, pdecl, calls, editable)
        choice = ev['choice']
        if choice is None:
            return None, 'param%d:%s' % (i, ev['why'])
        tgt = choice['target']
        if choice['type'] != ev['cur']:
            plan = choice['plan']
            edits[dpath] += plan['edits']
            touched[dpath].add(dname)
            summary['renamed'] += plan.get('renamed', 0)
            summary['casts_dropped'] += plan.get('removed', 0)
            dt = target_in(dunit, tgt)
            if getattr(dt, 'needs_header', False):
                if not tgt.home or tgt.home.startswith('src/'):
                    return None, 'type_home_unusable:%s:%s' % (choice['type'], tgt.home)
                headers[dpath].add(tgt.home)
            respells.append((symbol, i, tgt.spelling, tgt.home, dpath))
            summary['params'].append('%d:%s->%s' % (i, ev['cur'], tgt.spelling))
        for x, fix in zip(choice['bad'], choice['fixes']):
            cf, cu = x[0], x[1]
            if fix['fix'] == 'drop_cast':
                e = drop_cast_edit(cu.text(cf), x[4], fix['cast'])
                if e is None:
                    return None, 'caller_cast_in_macro:' + cf
                edits[cf].append(e)
                summary['casts_dropped'] += 1
            else:
                if fix['holder'] == 'own_parameter':
                    # the caller's own contract changes too: respell its typed declarations (chain retype)
                    j = [q.get('id') for q in params_of(x[2])].index(fix['decl'].get('id'))
                    respells.append((x[2].get('name'), j, fix['target'].spelling, tgt.home, cf))
                edits[cf] += fix['plan']['edits']
                summary['casts_dropped'] += fix['plan'].get('removed', 0)
                if getattr(fix['target'], 'needs_header', False):
                    if not tgt.home or tgt.home.startswith('src/'):
                        return None, 'type_home_unusable:%s:%s' % (choice['type'], tgt.home)
                    headers[cf].add(tgt.home)
            touched[cf].add(x[2].get('name'))
            summary['holders'] += 1
    if not edits:
        return None, 'nothing_to_change'
    for f, es in edits.items():
        try:
            texts[f] = apply_text_edits(units.get(f).text(f), es)
        except ValueError:
            return None, 'overlapping_edits:' + f
    why = respell_all(root, index, texts, headers, respells, editable)
    if why:
        return None, why
    for f, hs in headers.items():
        base = texts.get(f, (Path(root) / f).read_text())
        for h in sorted(hs):
            if f.endswith('.h') and h in header_closure(root, f):
                continue
            base = ensure_include(base, h)
        texts[f] = base
    return dict(texts=texts, touched=touched, headers=headers, summary=summary), ''


def plan_sdk_family(root, units, index, probes, editable):
    """SDK stand-in callee: re-probe its declarations on the current text, fix the failing holders."""
    import tools.proto.prototypes as P
    edits, touched = collections.defaultdict(list), collections.defaultdict(set)
    summary = dict(params=[], holders=0, casts_dropped=0, renamed=0)
    respells, headers = [], collections.defaultdict(set)
    fresh = []
    for p in probes:
        e = P.Edit(**{k: (int(v) if k == 'occurrences' else v) for k, v in p['edit'].items()})
        if e.file.endswith('.h'):
            fresh.append(dict(p, errors=[tuple(x) for x in p['errors']]))
            continue
        text = (Path(root) / e.file).read_text()
        try:
            new = P.rewrite(text, [e])
        except Exception as exc:  # noqa: BLE001
            return None, 'rewrite_error:' + str(exc)[:80]
        _, base = native_keys(root, e.file, text, e.file)
        _, after = native_keys(root, e.file, new, e.file)
        lm = line_map(text, new)
        extra = collections.Counter((f, m) for f, _, _, m in after) - collections.Counter((f, m) for f, _, _, m in base)
        errs = [(e.file if f == '<stdin>' else f, lm.get(l, 0) if f == '<stdin>' else l, c, m)
                for f, l, c, m in after if (f, m) in extra]
        fresh.append(dict(p, errors=errs))
    if not any(p['errors'] for p in fresh):
        return None, 'no_failing_argument'
    for i, expected, x in sdk_failures(units, fresh):
        if x[2] is None:
            return None, 'argument_not_located:%s:%s' % (x[0], x[5])
        if not editable(x[0]):
            return None, 'caller_not_editable:' + x[0]
        tgt = Target(x[1], expected)
        if not tgt.canon:
            return None, 'type_not_visible:' + expected
        fix = holder_fix(x, tgt)
        if fix['fix'] == 'none':
            return None, 'caller:%s:%s:%s' % (x[0], fix['holder'], fix.get('why', ''))
        if fix['fix'] == 'compatible':
            continue
        cf, cu = x[0], x[1]
        if fix['fix'] == 'drop_cast':
            e = drop_cast_edit(cu.text(cf), x[4], fix['cast'])
            if e is None:
                return None, 'caller_cast_in_macro:' + cf
            edits[cf].append(e)
            summary['casts_dropped'] += 1
        else:
            if fix['holder'] == 'own_parameter':
                j = [q.get('id') for q in params_of(x[2])].index(fix['decl'].get('id'))
                respells.append((x[2].get('name'), j, tgt.spelling, tgt.home, cf))
            edits[cf] += fix['plan']['edits']
            summary['casts_dropped'] += fix['plan'].get('removed', 0)
        touched[cf].add(x[2].get('name'))
        summary['holders'] += 1
    if not edits:
        return None, 'nothing_to_change'
    texts = {}
    for f, es in edits.items():
        try:
            texts[f] = apply_text_edits(units.get(f).text(f), es)
        except ValueError:
            return None, 'overlapping_edits:' + f
    why = respell_all(root, index, texts, headers, respells, editable)
    if why:
        return None, why
    for f, hs in headers.items():
        base = texts.get(f, (Path(root) / f).read_text())
        for h in sorted(hs):
            if not (f.endswith('.h') and h in header_closure(root, f)):
                base = ensure_include(base, h)
        texts[f] = base
    return dict(texts=texts, touched=touched, headers=headers, summary=summary), ''


_HCLOSURE = {}


def header_closure(root, rel):
    """Files a header (or source) includes, transitively (clang -MM)."""
    if rel not in _HCLOSURE:
        res = subprocess.run(['clang', '--target=mipsel-unknown-none', '-w', '-MM', '-Iinclude', '-x', 'c', rel],
                             cwd=root, capture_output=True, text=True)
        _HCLOSURE[rel] = {os.path.normpath(t) for t in res.stdout.replace('\\\n', ' ').split(':', 1)[-1].split()}
    return _HCLOSURE[rel]


def fold_touched(root, files, touched):
    """cast_fold sites inside the touched functions of the changed files: {file: new text}."""
    import cast_fold as F
    if not files:
        return {}
    edits, _, _ = F.plan(root, files, 1)
    out = {}
    for f, ss in edits.items():
        keep = [s for s in ss if s['func'] in touched.get(f, ())]
        if keep:
            text = (Path(root) / f).read_text()
            for s in sorted(keep, key=lambda s: -s['start']):
                if text[s['start']:s['end']] == s['old']:
                    text = text[:s['start']] + s['new'] + text[s['end']:]
            out[f] = text
    return out


def transact(root, prover, units, label, texts, touched=None, added_headers=None, fold=True):
    """Write `texts`, fold, check debt + identity + native; roll back on failure. Returns (verdict, info)."""
    root = Path(root)
    before = {f: (root / f).read_text() for f in texts}
    for f, hs in (added_headers or {}).items():
        prover.note_include(f, hs)
    tus, nat, why = prover.begin(list(texts))
    if tus is None:
        return why, {}
    folded = {}
    try:
        for f, t in texts.items():
            (root / f).write_text(t)
        units.drop(texts)
        if fold and touched:
            folded = fold_touched(root, sorted(f for f in texts if f.endswith('.c')), touched)
            for f, t in folded.items():
                before.setdefault(f, (root / f).read_text())
                (root / f).write_text(t)
            units.drop(folded)
        final = {f: (root / f).read_text() for f in before}
        rises = [(f, r) for f in final if f.endswith('.c') for r in debt_rises(f, before[f], final[f])]
        hdr = [f for f in final if f.endswith('.h') and casts_of(f, final[f]) > casts_of(f, before[f])]
        if rises or hdr:
            raise RuntimeError('debt_rise:%s' % ((rises or hdr)[0],))
        verdict = prover.check(tus, nat, label)
        if verdict:
            raise RuntimeError(verdict)
    except Exception as exc:  # noqa: BLE001  roll the whole transaction back
        for f, t in before.items():
            (root / f).write_text(t)
        units.drop(before)
        return str(exc)[:400] or type(exc).__name__, dict(tus=len(tus))
    casts = sum(casts_of(f, before[f]) - casts_of(f, final[f]) for f in final)
    return '', dict(tus=len(tus), files=sorted(final), casts_removed=casts, folds=len(folded), before=before)


def apply_families(root, out, census_rows, probes, scope, exclude, def_scope, workers, max_closure, log,
                   passes=3):
    root = Path(root).resolve()
    units = Units(root)
    prover = Prover(root, out, workers, max_closure, log)
    t0 = time.time()
    index = Index(root)
    log('index: %d names with typed declarations (%.0fs)' % (len(index.typed), time.time() - t0))
    editable = lambda f: in_scope(f, scope, exclude)
    def_ok = lambda f: in_scope(f, def_scope, exclude)
    # every refused callee is re-evaluated on the current text (proposals first): an earlier family can
    # retype the holders a later one needs, so refused families get further passes until nothing changes
    fams = collections.OrderedDict()
    for r in sorted(census_rows, key=lambda r: not r.get('proposed')):
        if r.get('param') != '*' or ':' not in r['definition']:
            fams.setdefault((r['symbol'], r['definition']), []).append(r)
    sdk_probes = collections.defaultdict(list)
    for p in probes:
        if p['status'] == 'native_type_error' and ':' not in p['edit']['definition']:
            sdk_probes[p['symbol']].append(p)
    results, originals = {}, {}
    pending = list(fams)
    for npass in range(1, passes + 1):
        progress = run_pass(root, prover, units, index, pending, sdk_probes, editable, def_ok, results, originals,
                            log, npass)
        pending = [k for k in pending if results[k]['verdict'] == 'refused']
        log('pass %d: %d accepted, %d still refused' % (npass, progress, len(pending)))
        if not progress or not pending:
            break
    return list(results.values()), prover, originals, units


def run_pass(root, prover, units, index, fams, sdk_probes, editable, def_ok, results, originals, log, npass):
    accepted = 0
    for n, (symbol, definition) in enumerate(fams):
        key = (symbol, definition)
        label = '%s@%s' % (symbol, definition.split(':')[0])
        t1 = time.time()
        if ':' in definition:
            plan, why = plan_family(root, units, index, symbol, definition, editable, def_ok)
        else:
            plan, why = plan_sdk_family(root, units, index, sdk_probes.get(symbol, []), editable)
        if plan is None:
            # every caller is already compatible (an earlier family fixed the holders): publish only
            results[key] = dict(symbol=symbol, definition=definition, npass=npass,
                                verdict='compatible' if why == 'nothing_to_change' else 'refused', reason=why)
            log('[%d/%d] %s refused: %s' % (n + 1, len(fams), label, why))
            continue
        for f in plan['texts']:
            originals.setdefault(f, (root / f).read_text())
        verdict, info = transact(root, prover, units, label, plan['texts'], plan['touched'], plan['headers'])
        for f in info.get('files', []):
            originals.setdefault(f, info['before'][f])
        rec = dict(symbol=symbol, definition=definition, plan=plan['summary'], tus=info.get('tus', 0), npass=npass)
        if verdict:
            rec.update(verdict='rolled_back', reason=verdict)
            log('[%d/%d] %s ROLLED BACK (%d TUs, %.0fs): %s' % (n + 1, len(fams), label, info.get('tus', 0),
                                                              time.time() - t1, verdict[:200]))
        else:
            rec.update(verdict='accepted', files=info['files'], casts_removed=info['casts_removed'], folds=info['folds'])
            accepted += 1
            log('[%d/%d] %s accepted: %s holders=%d, %d files, %d TUs, casts -%d (%.0fs)' % (
                n + 1, len(fams), label, ','.join(plan['summary']['params']) or '-', plan['summary']['holders'],
                len(info['files']), info['tus'], info['casts_removed'], time.time() - t1))
        results[key] = rec
    return accepted


def add_owner_prototypes(root, prover, units, symbols, editable, log):
    """Publish each accepted callee's prototype in its owning folder header when that header lacks one."""
    import tools.proto.prototypes as P
    root = Path(root)
    index = Index(root)
    rows = []
    for sym in sorted(symbols):
        ds = [d for d in index.definitions.get(sym, []) if d.path.startswith('src/')]
        if len(ds) != 1:
            rows.append(dict(symbol=sym, header='', verdict='skipped', reason='definitions:%d' % len(ds)))
            continue
        d = ds[0]
        if d.static or d.knr or d.varargs or d.complex:
            rows.append(dict(symbol=sym, header='', verdict='skipped', reason='static_or_old_style'))
            continue
        h = index.owner_header(d.path)
        if not h:
            rows.append(dict(symbol=sym, header='', verdict='skipped', reason='no_owner_header'))
            continue
        if h in index.typed.get(sym, ()) or h in index.empty.get(sym, ()):
            rows.append(dict(symbol=sym, header=h, verdict='skipped', reason='owner_declares_it'))
            continue
        if not editable(h):
            rows.append(dict(symbol=sym, header=h, verdict='skipped', reason='owner_not_editable'))
            continue
        th, tags, subst, why = P.P.type_needs(d, index.types)
        if why:
            rows.append(dict(symbol=sym, header=h, verdict='skipped', reason='type:' + why))
            continue
        proto = re.sub(r'\b(?:static|extern|inline|__inline__)\b\s*', '', P.P.substituted_proto(d, subst)).strip()
        proto = re.sub(r'\bregister\s+', '', proto)
        text = (root / h).read_text()
        closure = header_closure(root, h)
        new = text
        for t in sorted(th):
            if t != h and t not in closure:
                new = ensure_include(new, t)
        decl = ''.join(t + ';\n' for t in sorted(tags) if not re.search(r'\b' + re.escape(t) + r'\s*[;{]', text)) + proto + ';\n'
        m = list(re.finditer(r'(?m)^\s*#\s*endif\b[^\n]*\s*$', new))
        if not m:
            rows.append(dict(symbol=sym, header=h, verdict='skipped', reason='no_include_guard'))
            continue
        at = m[-1].start()
        new = new[:at].rstrip('\n') + '\n' + decl + '\n' + new[at:]
        verdict, info = transact(root, prover, units, 'owner:%s:%s' % (h, sym), {h: new}, fold=False)
        rows.append(dict(symbol=sym, header=h, verdict='rolled_back' if verdict else 'accepted', reason=verdict[:300],
                         tus=info.get('tus', 0)))
        log('owner %s %s: %s %s' % (h, sym, rows[-1]['verdict'], verdict[:160]))
    return rows


def apply_decls(root, prover, units, scope, exclude, symbols, log):
    """Publish the accepted callees' prototypes at their declaration sites, one site at a time, each proven."""
    import tools.proto.prototypes as P
    root = Path(root).resolve()
    corpus, types, remaining, edits, holds = P.candidates(root, scope, symbols=symbols)
    edits = [e for e in edits if in_scope(e.file, scope, exclude)]
    rows = []
    for e in edits:
        text = (root / e.file).read_text()
        try:
            new = P.rewrite(text, [e])
        except Exception as exc:  # noqa: BLE001
            rows.append(dict(file=e.file, symbol=e.symbol, verdict='rewrite_error', reason=str(exc)[:200], action=e.action))
            continue
        hs = {e.file: {e.header} | set(filter(None, e.type_headers.split(';')))} if e.header or e.type_headers else None
        verdict, info = transact(root, prover, units, 'decl:%s:%s' % (e.file, e.symbol), {e.file: new},
                                 added_headers=hs, fold=False)
        rows.append(dict(file=e.file, symbol=e.symbol, verdict='rolled_back' if verdict else 'accepted',
                         reason=verdict[:300], action=e.action))
        log('decl %s %s (%s): %s %s' % (e.file, e.symbol, e.action, rows[-1]['verdict'], verdict[:160]))
    for h in holds:
        rows.append(dict(file=h['file'], symbol=h['symbol'], verdict='held', reason=h['reason'], action=''))
    return rows


def caller_target(calls, spelling, header):
    """Source an otherwise invisible record from actual argument types.

    Do not infer a record from an explicit cast or from void pointers. Require
    the same complete record and defining header at every non-null call.
    """
    target = None
    for _, unit, _, _, arg, _, null in calls:
        if null:
            continue
        value = A.strip_implicit(arg)
        while value.get('kind') == 'CStyleCastExpr':
            value = A.strip_implicit(A.kids(value)[0])
        candidate = Target(unit, spelling)
        if (not candidate.key or candidate.home != header or not header.startswith('include/')
                or unit.record_files.get(candidate.key) != header
                or decay(unit.canon(C.qtype(value))) != candidate.canon
                or (target and candidate.canon != target.canon)):
            return None
        target = candidate
    return target


def slot_edit(unit, file, fn, slot, param, spelling):
    """Update an unnamed void pointer parameter in one immutable dispatch slot.

    Require the original slot to match the function's whole type and a direct,
    uncast initializer. Reject multiple declarations and complex declarators.
    """
    items = [d for d in A.kids(unit.tree) if d.get('kind') == 'VarDecl' and d.get('name') == slot]
    if len(items) != 1 or items[0].get('_f') != file:
        return None
    item = items[0]
    text = unit.text(file)
    span = A.node_range(item, text)
    if span is None:
        return None
    match = re.fullmatch(r'(?:static\s+)?[\w\s*]+\(\s*\*\s*const\s+' + re.escape(slot) +
                         r'\s*\)\s*\(([^()]+)\)\s*=\s*' + re.escape(fn['name']), text[slice(*span)])
    if not match:
        return None
    original = re.sub(r'\(\s*\*\s*const\s*\)', '', C.qtype(item), count=1)
    if fn_signature(unit, original) != fn_signature(unit, C.qtype(fn)):
        return None
    parts = list(re.finditer('[^,]+', match[1]))
    if len(parts) != len(params_of(fn)) or not re.fullmatch(r'\s*void\s*\*\s*', parts[param][0]):
        return None
    field = parts[param][0]
    start = span[0] + match.start(1) + parts[param].start() + field.index('void')
    return start, start + len(field.strip()), spelling.rstrip()


def sync_void_decls(root, index, symbol, unit, params, calls, sync, texts, headers, editable):
    """Narrow only stale void pointer declarations of already typed parameters."""
    import decl_agreement as D
    if len(index.definitions[symbol]) != 1 or index.empty.get(symbol):
        return 'ambiguous_declaration'
    for field in sync.split(','):
        if not field.isdigit() or int(field) >= len(params):
            return 'invalid_sync_index:' + field
        i = int(field)
        target = Target(unit, C.qtype(params[i]))
        if not target.key or not (target.home or '').startswith('include/'):
            return 'sync_not_shared_record:' + field
        if any(not assignable(target.canon, u.canon(t), null) for _, u, _, _, _, t, null in calls.get(i, [])):
            return 'sync_caller_incompatible:' + field
        for f in sorted(index.typed.get(symbol, ())):
            text = texts.get(f)
            if text is None:
                text = (root / f).read_text()
            entries = [e for e in D.declarations(text, {symbol}, {}) if e[2] == 'decl']
            if not entries or any(e[4] is None or len(e[4]) != len(params) for e in entries):
                return 'sync_unparsed:' + f
            current = {e[4][i] for e in entries}
            want = D.normalize_type(target.spelling, {})
            if current == {want}:
                continue
            if current != {'void*'} or not editable(f):
                return 'sync_conflict:' + f
            new = respell_in_text(text, symbol, i, target.spelling)
            parsed = [e for e in D.declarations(new or '', {symbol}, {}) if e[2] == 'decl']
            if len(parsed) != len(entries) or any(e[4][i] != want for e in parsed):
                return 'sync_incomplete:' + f
            texts[f] = new
            if target.home != f:
                headers[f].add(target.home)
    return ''


def plan_callback(root, units, index, symbol, param, spelling, editable, replace=(), own_view=False,
                  drop_casts=False, type_header='', slot='', sync=''):
    """Plan one indirect-dispatch parameter retype: `symbol`'s parameter `param` becomes `spelling` (the object
    body type of its object kind, tools/typing/object_kinds.py).  Callbacks have no direct callers to vote, so
    the type comes from the kind; any direct caller must already pass a compatible value.

    Returns (plan, '') like plan_family, or (None, reason)."""
    # object_kinds keys same-named copies as `name@file`: select that definition
    symbol, _, want_path = symbol.partition('@')
    ds = [d for d in index.definitions.get(symbol, []) if d.path.startswith('src/')
          and (not want_path or d.path == want_path)]
    if len(ds) != 1:
        return None, 'definitions:%d' % len(ds)
    dpath = ds[0].path
    if not editable(dpath):
        return None, 'definition_out_of_scope:' + dpath
    dunit = units.get(dpath)
    fn = find_function(dunit, dpath, symbol) if dunit else None
    if fn is None:
        return None, 'definition_unparsed'
    params = params_of(fn)
    if not 0 <= param < len(params):
        return None, 'no_parameter_%d' % param
    pdecl = params[param]
    tgt = Target(dunit, spelling)
    missing = not tgt.canon or tgt.home is None
    if missing and not type_header:
        return None, 'type_not_visible:' + spelling
    if type_header and not missing and tgt.home != type_header:
        return None, 'unexpected_type_header:' + spelling
    if (tgt.home or '').startswith('src/'):
        if not own_view or tgt.home != dpath:
            return None, 'private_type_in_' + tgt.home
        other_decls = index.typed.get(symbol, set()) - {dpath}
        if other_decls:
            return None, 'private_type_declared_elsewhere:' + sorted(other_decls)[0]
    cur_c = decay(dunit.canon(C.qtype(pdecl)))
    if cur_c == tgt.canon:
        return None, 'nothing_to_change'
    if own_view:
        pass  # the type is the one already used by this parameter's own member casts
    elif INT_PLACEHOLDER and cur_c in ('int', 'unsigned int'):
        pass  # kit_v2: an int holding the object pointer; every use is planned (no int arithmetic survives)
    elif cur_c != 'void*' and not (cur_c.endswith('*') and cur_c[:-1] in A.BYTE_POINTEES):
        cur_key = dunit.record_of_pointer(C.qtype(pdecl))
        # spec "replace": named partial views the evidence proves are the same object as the target
        if not (cur_key and (GENERATED.match(cur_key) or type_name(C.qtype(pdecl)) in replace)):
            return None, 'parameter_type_not_placeholder:' + cur_c
    callers = index.callers.get(symbol, set()) - {dpath} | ({dpath} if len(calls_in(dunit, dpath, symbol)) else set())
    per_param, arity = gather_calls(units, callers, symbol, len(params))
    if arity:
        return None, arity[0]
    if missing:
        if len(index.definitions[symbol]) != 1 or any(units.get(f) is None for f in callers):
            return None, 'caller_unresolved:' + symbol
        tgt = caller_target(per_param.get(param, []), spelling, type_header)
        if tgt is None:
            return None, 'caller_type_not_proven:' + spelling
    bad = [x for x in per_param.get(param, []) if not assignable(tgt.canon, decay(x[1].canon(x[5])), x[6])]
    caller_edits, dropped = collections.defaultdict(list), 0
    for x in bad:
        # rows mode: a caller that passes the record through an explicit cast (`f((u8 *)actor)`) loses the cast
        # (the call then passes the record itself; no call-site cast is ever added)
        fix = holder_fix(x, target_in(x[1], tgt)) if drop_casts else {}
        if fix.get('fix') == 'drop_cast' and editable(x[0]):
            e = drop_cast_edit(x[1].text(x[0]), x[4], fix['cast'])
            if e is not None:
                caller_edits[x[0]].append(e)
                dropped += 1
                continue
        return None, 'direct_caller_incompatible:' + x[0]
    plan = plan_retype(dunit, dpath, fn, pdecl, target_in(dunit, tgt))
    if plan.get('refused'):
        return None, 'retype:' + plan['refused']
    if slot:
        edit = slot_edit(dunit, dpath, fn, slot, param, tgt.spelling)
        if edit is None:
            return None, 'unproven_slot:' + slot
        plan['edits'].append(edit)
    texts, touched, headers = {}, collections.defaultdict(set), collections.defaultdict(set)
    try:
        texts[dpath] = apply_text_edits(dunit.text(dpath), plan['edits'] + caller_edits.pop(dpath, []))
        for cf, es in caller_edits.items():
            texts[cf] = apply_text_edits(units.get(cf).text(cf), es)
    except ValueError:
        return None, 'overlapping_edits:' + dpath
    touched[dpath].add(symbol)
    dt = target_in(dunit, tgt)
    if getattr(dt, 'needs_header', False):
        headers[dpath].add(tgt.home)
    why = respell_all(root, index, texts, headers, [(symbol, param, tgt.spelling, tgt.home, dpath)], editable)
    if sync and not why:
        if any(units.get(f) is None for f in callers):
            return None, 'caller_unresolved:' + symbol
        why = sync_void_decls(root, index, symbol, dunit, params, per_param, sync, texts, headers, editable)
    if why:
        return None, why
    for f, hs in headers.items():
        base = texts.get(f, (Path(root) / f).read_text())
        for h in sorted(hs):
            if f.endswith('.h') and h in header_closure(root, f):
                continue
            base = ensure_include(base, h)
        texts[f] = base
    summary = dict(params=['%d:%s->%s' % (param, cur_c, tgt.spelling)], holders=0, caller_casts_dropped=dropped,
                   casts_dropped=plan.get('removed', 0) + dropped, renamed=plan.get('renamed', 0),
                   inserted=plan.get('inserted', 0))
    return dict(texts=texts, touched=touched, headers=headers, summary=summary), ''


def apply_callbacks(root, out, spec, scope, exclude, workers, max_closure, log):
    """callbacks mode: spec = {"type": "T *", "param": 0, "symbols": [...]} (one object kind)."""
    root = Path(root).resolve()
    units = Units(root)
    prover = Prover(root, out, workers, max_closure, log)
    index = Index(root)
    editable = lambda f: in_scope(f, scope, exclude)
    results, originals = [], {}
    global SIGN_REMAP, ALIAS_CAST, TAIL_TYPE, TAIL_ANY, INT_PLACEHOLDER, BYTE_ARITH, COMPARE_UNCAST, BYTE_MACROS
    SIGN_REMAP = bool(spec.get('sign_remap'))
    ALIAS_CAST = bool(spec.get('alias_cast'))
    TAIL_TYPE = spec.get('tail_type', '')
    INT_PLACEHOLDER = bool(spec.get('int_placeholder'))
    BYTE_ARITH = bool(spec.get('byte_arith'))
    COMPARE_UNCAST = bool(spec.get('compare_uncast'))
    BYTE_MACROS = bool(spec.get('byte_macros'))
    tail_any = set(spec.get('tail_symbols', ()))
    order = list(spec['symbols'])
    # kit_v2 "passes": re-plan refused symbols while a pass accepts any (a caller retyped in this spec frees its
    # callee's direct_caller_incompatible refusal, a callee frees its caller's converted_to refusal)
    for npass in range(max(1, int(spec.get('passes', 1)))):
        results, done = run_callback_pass(root, units, index, prover, spec, order, editable, tail_any, results,
                                          originals, log, npass)
        order = [r['symbol'] for r in results if r['verdict'] == 'refused' and r.get('pass') == npass
                 and re.match(r'(direct_caller_incompatible|retype:converted_to|retype:passed_as)', r['reason'])]
        if not done or not order:
            break
    return results, prover, originals


def run_callback_pass(root, units, index, prover, spec, symbols, editable, tail_any, results, originals, log, npass):
    """One pass over `symbols`; a symbol's earlier refused record is replaced by this pass's verdict."""
    global TAIL_ANY
    done = 0
    keep = [r for r in results if r['symbol'] not in set(symbols)]
    results = keep
    for n, symbol in enumerate(symbols):
        TAIL_ANY = symbol in tail_any
        t1 = time.time()
        plan, why = plan_callback(root, units, index, symbol, spec.get('param', 0), spec['type'], editable,
                                  tuple(spec.get('replace', ())))
        if plan is None:
            results.append(dict(symbol=symbol, verdict='refused', reason=why, **{'pass': npass}))
            log('[%d/%d] %s refused: %s' % (n + 1, len(symbols), symbol, why))
            continue
        for f in plan['texts']:
            originals.setdefault(f, (root / f).read_text())
        verdict, info = transact(root, prover, units, 'callback:' + symbol, plan['texts'], plan['touched'],
                                 plan['headers'])
        rec = dict(symbol=symbol, plan=plan['summary'], tus=info.get('tus', 0), **{'pass': npass})
        if verdict:
            rec.update(verdict='rolled_back', reason=verdict)
        else:
            rec.update(verdict='accepted', files=info['files'], casts_removed=info['casts_removed'],
                       folds=info['folds'])
            done += 1
        results.append(rec)
        log('[%d/%d] %s %s (%d TUs, %.0fs) %s' % (n + 1, len(symbols), symbol, rec['verdict'],
                                                info.get('tus', 0), time.time() - t1,
                                                rec.get('reason', '') or 'casts -%d' % rec['casts_removed']))
    return results, done


def count_remaining(root, scope, exclude):
    r = subprocess.run([sys.executable, 'tools/proto/prototypes.py', '--check', '--max-remaining', '100000'],
                       cwd=root, capture_output=True, text=True)
    total = json.loads(r.stdout.strip().splitlines()[-1])['remaining']
    import tools.proto.prototypes as P
    corpus, types, _, sites = P.census(Path(root))
    rem = [s for s in sites if P.unprototyped(s, types)]
    return total, sum(1 for s in rem if in_scope(s.path, scope, exclude))


OWN_VIEW_FIELDS = ['file', 'function', 'param', 'old', 'target', 'casts', 'status', 'reason']


def own_view_scan(root, scope, min_casts=3, log=print):
    """Read-only, scoped candidate and refusal plan.  AST parsing is limited to files with cast arrows."""
    units, rows = Units(root), []
    files = sorted({p for item in scope for p in (Path(root) / item).rglob('*.c')})
    for n, path in enumerate(files, 1):
        rel = path.relative_to(root).as_posix()
        source = path.read_text()
        if source.count(')->') < min_casts:
            continue
        unit = units.get(rel)
        if unit is None:
            rows.append(dict(file=rel, function='', param='', old='', target='', casts=0,
                             status='held', reason='parse_failed'))
            continue
        for f, fn in unit.functions({rel}):
            for i, decl in enumerate(params_of(fn)):
                target, count, why = own_view_candidate(unit, rel, fn, decl, min_casts)
                if why in ('no_member_cast', 'below_min_casts', 'already_typed'):
                    continue
                row = dict(file=rel, function=fn['name'], param=i, old=C.qtype(decl), target=target,
                           casts=count, status='candidate', reason='')
                if why:
                    row.update(status='held', reason=why)
                else:
                    plan = plan_retype(unit, rel, fn, decl, Target(unit, target))
                    if plan.get('refused'):
                        row.update(status='held', reason='body:' + plan['refused'])
                rows.append(row)
        if n % 100 == 0:
            log('own-view scan: %d/%d files, %d rows' % (n, len(files), len(rows)))
    return rows


def own_view_run(root, out, scope, min_casts, apply, limit, workers, max_closure, log, plan_file=None,
                 entry_only=False):
    rows = read_tsv(plan_file) if plan_file else own_view_scan(root, scope, min_casts, log)
    for row in rows:
        row['param'], row['casts'] = int(row['param'] or 0), int(row['casts'] or 0)
    write_tsv(out / 'plan.tsv', rows, OWN_VIEW_FIELDS)
    log('own-view dry plan: %s' % dict(collections.Counter(r['status'] for r in rows)))
    if not apply:
        write_tsv(out / 'holds.tsv', [r for r in rows if r['status'] == 'held'], OWN_VIEW_FIELDS)
        return
    candidates = sorted((r for r in rows if r['status'] == 'candidate'), key=lambda r: (-r['casts'], r['file']))
    selected = candidates[:limit]
    units = Units(root)
    index = None if entry_only else Index(root)
    prover = Prover(root, out, workers, max_closure, log)
    editable = lambda f: in_scope(f, scope) or f.startswith('include/')
    changed_files = set()
    for n, row in enumerate(selected, 1):
        symbol = row['function'] + '@' + row['file']
        unit = units.get(row['file'])
        fn = find_function(unit, row['file'], row['function']) if unit else None
        params = params_of(fn) if fn else []
        current = own_view_candidate(unit, row['file'], fn, params[row['param']], min_casts) \
            if row['param'] < len(params) else ('', 0, 'missing_parameter')
        if current[0] != row['target']:
            plan, why = None, 'stale_plan:' + current[2]
        elif entry_only:
            plan, why = plan_entry_hoist(unit, row['file'], fn, params[row['param']], row['target'])
        else:
            plan, why = plan_callback(root, units, index, symbol, row['param'], row['target'], editable,
                                      own_view=True)
        if why:
            row.update(status='held', reason=why)
        elif len(changed_files | set(plan['texts'])) > 40:
            row.update(status='held', reason='batch_source_file_limit')
        else:
            verdict, info = transact(root, prover, units, ('entry-hoist:' if entry_only else 'own-view:') + symbol,
                                     plan['texts'], plan['touched'], plan['headers'], fold=not entry_only)
            if verdict:
                row.update(status='held', reason=verdict)
            else:
                row.update(status='accepted', reason=('entry_hoist_casts_removed:' if entry_only else
                                                      'casts_removed:') + str(info['casts_removed']))
                changed_files.update(info['files'])
        log('own-view %d/%d %s:%s %s %s' % (n, len(selected), row['file'], row['function'],
                                            row['status'], row['reason']))
    write_tsv(out / 'results.tsv', rows, OWN_VIEW_FIELDS)
    write_tsv(out / 'holds.tsv', [r for r in rows if r['status'] == 'held'], OWN_VIEW_FIELDS)
    (out / 'changed_files.txt').write_text(''.join(f + '\n' for f in sorted(changed_files)))
    with open(out / 'receipt.jsonl', 'w') as fh:
        for receipt in prover.receipts:
            fh.write(json.dumps(receipt, sort_keys=True) + '\n')
    (out / 'summary.json').write_text(json.dumps(dict(collections.Counter(r['status'] for r in rows)),
                                                  indent=2, sort_keys=True) + '\n')


# ------------------------------------------------------------------------------ own-view compile trial

OWN_TRIAL_FIELDS = ['file', 'function', 'var', 'kind', 'param', 'old', 'target', 'target_kind', 'casts', 'hold',
                    'status', 'reason', 'removed', 'inserted', 'casts_before', 'casts_after']
TRIAL_HOLDS = ('two_type', 'union_view', 'parse_failed')  # semantic questions: never decided by a compile


def locals_of(fn):
    """Automatic local variables of `fn` (block scope, not static/extern), in document order."""
    return [n for n, _ in A.walk(fn) if n.get('kind') == 'VarDecl' and n.get('name')
            and n.get('storageClass') not in ('static', 'extern')]


def trial_vars(fn):
    """[(kind, param index or '', decl)] for every parameter and local of `fn`; locals named twice are skipped."""
    out = [('param', i, d) for i, d in enumerate(params_of(fn))]
    names = collections.Counter(d['name'] for d in locals_of(fn))
    out += [('local', '', d) for d in locals_of(fn) if names[d['name']] == 1]
    return out


def target_kind(unit, spelling):
    """own_view: a layout private to this source file (generated or file-local); shared_record: a header type."""
    home = type_home(unit, spelling) or ''
    return 'shared_record' if home.startswith('include/') else 'own_view'


def own_view_trial_scan(root, scope, exclude=(), min_casts=3, log=print, units=None):
    """Read-only: every (function, variable) whose body reaches one record view through `((T *)v)->` casts, with
    the static planner's refusal kept as `hold` (the reason the old own-view mode stopped at)."""
    global TRIAL
    units, rows = units or Units(root), []
    files = sorted({p.relative_to(root).as_posix() for item in scope for p in
                    ((Path(root) / item).rglob('*.c') if (Path(root) / item).is_dir() else [Path(root) / item])})
    files = [f for f in files if in_scope(f, scope, exclude)]
    saved, TRIAL = TRIAL, False
    try:
        for n, rel in enumerate(files, 1):
            if (Path(root) / rel).read_text().count(')->') < min_casts:
                continue
            unit = units.get(rel)
            if unit is None:
                rows.append(dict(file=rel, function='', var='', kind='', param='', old='', target='', target_kind='',
                                 casts=0, hold='parse_failed', status='held', reason='parse_failed'))
                continue
            for f, fn in unit.functions({rel}):
                for kind, i, decl in trial_vars(fn):
                    target, count, why = own_view_candidate(unit, rel, fn, decl, min_casts)
                    if why in ('no_member_cast', 'below_min_casts', 'already_typed'):
                        continue
                    row = dict(file=rel, function=fn['name'], var=decl['name'], kind=kind, param=i, old=C.qtype(decl),
                               target=target, target_kind=target_kind(unit, target) if target else '', casts=count,
                               hold=why, status='candidate', reason='')
                    if not why:
                        plan = plan_retype(unit, rel, fn, decl, Target(unit, target))
                        row['hold'] = 'body:' + plan['refused'] if plan.get('refused') else ''
                    if row['hold'].startswith(TRIAL_HOLDS):
                        row.update(status='held', reason=row['hold'])
                    rows.append(row)
            if n % 100 == 0:
                log('own-view trial scan: %d/%d files, %d rows' % (n, len(files), len(rows)))
    finally:
        TRIAL = saved
    return rows


def find_trial_decl(unit, rel, row):
    fn = find_function(unit, rel, row['function']) if unit else None
    if fn is None:
        return None, None
    for kind, i, decl in trial_vars(fn):
        if kind == row['kind'] and decl.get('name') == row['var'] and (kind == 'local' or str(i) == str(row['param'])):
            return fn, decl
    return fn, None


def trial_one(root, units, prover, get_index, row, editable, local_only, log):
    """Compile trial of one row on the current text: (status, reason, info).  status is kept, reverted or deferred
    (a parameter whose declarations live in other files, when local_only)."""
    rel = row['file']
    unit = units.get(rel)
    fn, decl = find_trial_decl(unit, rel, row)
    if decl is None:
        return 'reverted', 'stale:variable_not_found', {}
    target, count, why = own_view_candidate(unit, rel, fn, decl, 1)
    if why == 'already_typed':
        return 'reverted', 'stale:already_typed', {}
    if target != row['target']:
        return 'reverted', 'stale:' + (why or target), {}
    if row['kind'] == 'param':
        plan, why = plan_callback(root, units, get_index(), row['function'] + '@' + rel, int(row['param']),
                                  target, editable, own_view=True)
        if why:
            return 'reverted', 'plan:' + why, {}
        if local_only and set(plan['texts']) - {rel}:
            return 'deferred', 'declarations:' + ','.join(sorted(set(plan['texts']) - {rel})), {}
        inserted = plan['summary'].get('inserted', 0)
    else:
        plan = plan_retype(unit, rel, fn, decl, Target(unit, target))
        if (plan.get('refused') or '').startswith('assigned_from_record:'):
            # the variable is assigned a shared record: retype to that record (R3 evidence) instead of the view
            record = plan['refused'].split(':', 1)[1]
            plan = plan_retype(unit, rel, fn, decl, Target(unit, record))
            if plan.get('refused'):
                return 'reverted', 'plan:%s (as %s, the record assigned to it)' % (plan['refused'], record), {}
            row['target'], row['target_kind'] = record, 'shared_record:assigned'
        if plan.get('refused'):
            return 'reverted', 'plan:' + plan['refused'], {}
        try:
            texts = {rel: apply_text_edits(unit.text(rel), plan['edits'])}
        except ValueError:
            return 'reverted', 'plan:overlapping_edits', {}
        inserted = plan.get('inserted', 0)
        plan = dict(texts=texts, touched={rel: {row['function']}}, headers={})
    verdict, info = transact(root, prover, units, 'own-view-trial:%s:%s' % (row['function'], row['var']),
                             plan['texts'], plan['touched'], plan['headers'], fold=True)
    if verdict:
        return 'reverted', verdict, dict(inserted=inserted)
    if info['casts_removed'] <= 0:
        for f, t in info['before'].items():
            (Path(root) / f).write_text(t)
        units.drop(info['before'])
        return 'reverted', 'casts_not_falling:%d' % info['casts_removed'], dict(inserted=inserted)
    before = info['before'][rel] if rel in info['before'] else (Path(root) / rel).read_text()
    return 'kept', 'casts_removed:%d' % info['casts_removed'], dict(
        inserted=inserted, removed=info['casts_removed'] + inserted, files=info['files'],
        casts_before=casts_of(rel, before), casts_after=casts_of(rel, (Path(root) / rel).read_text()))


def _trial_worker(job):
    """One process: the rows of a set of files that share no physical TU with another worker's files."""
    global TRIAL
    root, out, rows, scope, exclude, max_closure = job
    TRIAL = True
    root, out = Path(root), Path(out)
    logf = open(out / 'run.log', 'a')

    def log(msg):
        logf.write(time.strftime('%H:%M:%S ') + msg + '\n')
        logf.flush()

    units, prover = Units(root), Prover(root, out, 1, max_closure, log)
    index = []
    get_index = lambda: index[0] if index else (index.append(Index(root)) or index[0])
    editable = lambda f: in_scope(f, scope, exclude) or (f.startswith('include/') and in_scope(f, ['include'], exclude))
    results = []
    for row in rows:
        status, reason, info = trial_one(root, units, prover, get_index, row, editable, True, log)
        row = dict(row, status=status, reason=reason, **{k: info.get(k, '') for k in
                                                         ('removed', 'inserted', 'casts_before', 'casts_after')})
        log('trial %s:%s %s %s %s' % (row['file'], row['function'], row['var'], status, reason))
        results.append((row, prover.receipts[-len(prover.receipts):] if status == 'kept' else []))
        prover.receipts = []
    return results


def own_view_trial_run(root, out, scope, exclude, min_casts, limit, jobs, max_closure, log, plan_file=None,
                       skip_targets=()):
    """own-view --trial: replace the static holds by a compile trial per (function, variable) group.

    Each group's declaration itself is retyped (parameters with every typed declaration of the function), the casts
    that become identity are dropped, a use the new type cannot serve keeps its old type through an inserted value
    cast (counted), cast_fold folds raw offsets on the newly typed base, and the change is kept only when every TU of
    the closure stays byte-identical (raw, canonical assembly and object), the strict native check gains no error,
    no per-function debt class rises and the file's pointer casts fall.  Files that share no TU run in parallel."""
    rows = read_tsv(plan_file) if plan_file else own_view_trial_scan(root, scope, exclude, min_casts, log)
    for r in rows:
        if r['status'] == 'candidate' and type_name(r['target']) in skip_targets:
            r.update(status='held', reason='skipped_target')   # owned by another change set
    write_tsv(out / 'scan.tsv', rows, OWN_TRIAL_FIELDS)
    trial = sorted((r for r in rows if r['status'] == 'candidate'), key=lambda r: (-int(r['casts']), r['file']))
    trial = trial[:limit] if limit else trial
    log('own-view trial: %d rows, %d to trial (static holds among them: %s)' % (
        len(rows), len(trial), dict(collections.Counter(re.split(r'[:@]', r['hold'][5:])[0] if r['hold'] else 'none'
                                                          for r in trial))))
    prover = Prover(root, out, max(1, jobs), max_closure, log)  # dependency map once, cached for the workers
    comp = {}

    def find(x):
        while comp.setdefault(x, x) != x:
            x = comp[x]
        return x
    for f in {r['file'] for r in trial}:
        for t in prover.closure([f]) or [f]:
            comp[find(f)] = find('tu:' + t)
    groups = collections.defaultdict(list)
    for r in trial:
        groups[find(r['file'])].append(r)
    buckets = [[] for _ in range(max(1, jobs))]
    for g in sorted(groups.values(), key=lambda g: -sum(int(r['casts']) for r in g)):
        min(buckets, key=lambda b: sum(int(r['casts']) for r in b)).extend(g)
    results, receipts = [], []
    with ProcessPoolExecutor(max_workers=len(buckets)) as ex:
        for part in ex.map(_trial_worker, [(str(root), str(out), b, scope, exclude, max_closure) for b in buckets if b]):
            for row, rec in part:
                results.append(row)
                receipts += rec
    deferred = [r for r in results if r['status'] == 'deferred']
    if deferred:
        global TRIAL
        TRIAL = True
        units, index = Units(root), []
        get_index = lambda: index[0] if index else (index.append(Index(root)) or index[0])
        editable = lambda f: in_scope(f, scope, exclude) or (f.startswith('include/') and
                                                            in_scope(f, ['include'], exclude))
        for row in deferred:
            status, reason, info = trial_one(root, units, prover, get_index, row, editable, False, log)
            row.update(status=status, reason=reason, **{k: info.get(k, '') for k in
                                                        ('removed', 'inserted', 'casts_before', 'casts_after')})
            log('trial (shared declarations) %s:%s %s %s %s' % (row['file'], row['function'], row['var'], status,
                                                                 reason))
        receipts += prover.receipts
    done = {(r['file'], r['function'], r['var'], r['kind']) for r in results}
    final = results + [r for r in rows if (r['file'], r['function'], r['var'], r['kind']) not in done]
    write_tsv(out / 'trial.tsv', final, OWN_TRIAL_FIELDS)
    with open(out / 'receipt.jsonl', 'w') as fh:
        for receipt in receipts:
            fh.write(json.dumps(receipt, sort_keys=True) + '\n')
    kept = [r for r in results if r['status'] == 'kept']
    (out / 'changed_files.txt').write_text(''.join(f + '\n' for f in sorted({r['file'] for r in kept})))
    by_hold = collections.defaultdict(collections.Counter)
    for r in results:
        by_hold[re.split(r'[:@]', r['hold'][5:])[0] if r['hold'] else 'none'][r['status']] += 1
    summ = dict(status=dict(collections.Counter(r['status'] for r in final)),
                by_static_hold={k: dict(v) for k, v in sorted(by_hold.items())},
                revert_reasons=dict(collections.Counter(re.split(r'[:@]', r['reason'])[0] for r in results
                                                        if r['status'] == 'reverted')),
                casts_removed=sum(int(r['removed'] or 0) for r in kept),
                casts_inserted=sum(int(r['inserted'] or 0) for r in kept))
    (out / 'summary.json').write_text(json.dumps(summ, indent=2, sort_keys=True) + '\n')
    log('own-view trial: ' + json.dumps(summ, sort_keys=True))


# --------------------------------------------------------------------------------------------- main


# ------------------------------------------------------------------------------------------- rows (batch)

ROW_FIELDS = ['id', 'function', 'file', 'param', 'type', 'replace', 'evidence', 'type_header', 'slot', 'sync']
ROW_RESULT_FIELDS = ['id', 'function', 'file', 'param', 'type', 'verdict', 'reason', 'casts_removed', 'files']
ROW_RETRY = re.compile(r'(direct_caller_incompatible|retype:converted_to|retype:passed_as)')


def row_name(row, unique):
    """Batch name of a row's function: the bare name when one definition carries it (so compiler messages and
    error lines attribute it), else name@file."""
    return row['function'] if unique else '%s@%s' % (row['function'], row['file'])


def remove_unused_views(text):
    """Drop address views (S_<addr>_n typedefs) with no remaining use, and the blank line after each; unlike
    tools/typing/fold_family.remove_unused_views the rest of the file's blank lines are left as written."""
    pattern = re.compile(r'typedef\s+struct\s+([A-Za-z_]\w*)\s*\{')
    for match in reversed(list(pattern.finditer(text))):
        name = match.group(1)
        if not re.search(r'(?:^|_)S_(?:[0-9A-Fa-f]{8}|func_)', name):
            continue
        depth, end = 0, None
        for pos in range(match.end() - 1, len(text)):
            depth += text[pos] == '{'
            depth -= text[pos] == '}'
            if depth == 0:
                tail = re.match(r'\s*' + re.escape(name) + r'\s*;[ \t]*(?:(?:/\*.*?\*/|//[^\n]*)[ \t]*)?\n?(?:[ \t]*\n)?',
                                text[pos + 1:], re.S)
                if tail:
                    end = pos + 1 + tail.end()
                break
        if end is None:
            continue
        outside = text[:match.start()] + text[end:]
        if not re.search(r'\b' + re.escape(name) + r'\b', outside):
            text = outside
    return text


class HashUnits(Units):
    """Units keyed by each file's current text, so a re-plan of a subset reuses every parse of a text it has seen
    (sig_batch bisection re-plans from the originals).  `drop` is a no-op: a changed text is a new key."""

    def __init__(self, root, cap=160):
        super().__init__(root)
        self.cap = cap

    def get(self, rel):
        try:
            data = (self.root / rel).read_bytes()
        except OSError:
            return None
        key = (rel, hashlib.sha1(data).hexdigest())
        if key in self.cache:
            self.cache[key] = self.cache.pop(key)      # most recently used last
            return self.cache[key]
        while len(self.cache) >= self.cap:
            self.cache.pop(next(iter(self.cache)))
        try:
            unit, _ = A.clang_unit(self.root, rel)
        except Exception:  # noqa: BLE001
            unit = None
        self.cache[key] = unit
        return unit

    def drop(self, rels):
        pass


class RowPlan:
    """The batch interface tools/typing/sig_batch.Runner settles (plan / text / originals / cands / state), over
    caller-agreed parameter rows instead of owner headers.

    A name is one function (its rows are its parameters).  plan(names) applies the rows of `names` in row order
    on the original texts, each with plan_callback (definition, typed declarations, type include) and cast_fold
    over the touched functions, holding a row whose own files' debt rises; refused rows whose reason another
    row can remove (a caller's holder retyped in the same batch) get a second pass.  The disk is restored after
    planning: the Runner writes the returned texts, proves them once, and bisects failures by halves (folder
    first, then name)."""

    def __init__(self, root, rows, editable, log=print, passes=2, units=None, index=None):
        self.root = Path(root).resolve()
        self.log = log
        self.editable = editable
        self.passes = passes
        self.units = units or HashUnits(self.root)
        self.index = index or Index(self.root)
        counts = collections.Counter(r['function'] for r in rows)
        defs = {n: len([d for d in self.index.definitions.get(n, []) if d.path.startswith('src/')]) for n in counts}
        self.rows = []
        for r in rows:
            r = dict(r, param=int(r['param']))
            r['name'] = row_name(r, defs.get(r['function'], 0) == 1)
            self.rows.append(r)
        self.cands = collections.OrderedDict()
        for r in self.rows:
            self.cands.setdefault(r['name'], r['file'].rsplit('/', 1)[0])    # split() halves by folder first
        self.originals = {}
        self.txns = {}
        self.prechecked = {}
        self.memo = {}
        self.fold_memo = {}
        self.row_results = {}    # frozenset(names) -> {row id: (verdict, reason, casts, files)}

    # ---- the Runner's batch interface
    def text(self, rel):
        if rel not in self.originals:
            p = self.root / rel
            self.originals[rel] = p.read_text() if p.exists() else None
        return self.originals[rel]

    def state(self):
        return ()

    def plan(self, names):
        key = frozenset(names)
        if key not in self.memo:
            self.memo[key] = self._plan(key)
        return self.memo[key]

    # ---- planning
    def _write(self, rel, text):
        self.text(rel)
        (self.root / rel).write_text(text)

    def _fold(self, files, touched):
        key = tuple(sorted((f, hashlib.sha1((self.root / f).read_bytes()).hexdigest(), tuple(sorted(touched[f])))
                           for f in files))
        if key not in self.fold_memo:
            self.fold_memo[key] = fold_touched(self.root, files, touched)
        return self.fold_memo[key]

    def _one(self, row):
        """Plan and write one row on the current disk text: ('', info) or (reason, {})."""
        plan, why = plan_callback(self.root, self.units, self.index, '%s@%s' % (row['function'], row['file']),
                                  row['param'], row['type'], self.editable,
                                  tuple(x for x in (row.get('replace') or '').split(',') if x), drop_casts=True,
                                  type_header=row.get('type_header', ''), slot=row.get('slot', ''),
                                  sync=row.get('sync', ''))
        if plan is None:
            return why, {}
        before = {f: (self.root / f).read_text() for f in plan['texts']}
        for f, t in plan['texts'].items():
            self._write(f, t)
        cfiles = sorted(f for f in plan['texts'] if f.endswith('.c'))
        folded = self._fold(cfiles, plan['touched']) if cfiles else {}
        for f, t in folded.items():
            before.setdefault(f, (self.root / f).read_text())
            self._write(f, t)
        dead = 0
        for f in sorted(before):
            # an address view (S_<addr>_n) the retype left without a use goes (tools/typing/fold_family.py)
            if f.endswith('.c'):
                now = (self.root / f).read_text()
                trimmed = remove_unused_views(now)
                if trimmed != now:
                    dead += 1
                    self._write(f, trimmed)
        final = {f: (self.root / f).read_text() for f in before}
        rises = [(f, k) for f in final if f.endswith('.c') for k in debt_rises(f, before[f], final[f])]
        rises += [(f, 'header_casts') for f in final
                  if f.endswith('.h') and casts_of(f, final[f]) > casts_of(f, before[f])]
        if rises:
            for f, t in before.items():
                self._write(f, t)
            return 'debt_rise:%s:%s' % rises[0], {}
        casts = sum(casts_of(f, before[f]) - casts_of(f, final[f]) for f in final if f.endswith(('.c', '.h')))
        return '', dict(files=sorted(final), casts=casts, folds=len(folded), dead_views=dead, summary=plan['summary'])

    def _restore(self):
        for rel, orig in self.originals.items():
            p = self.root / rel
            if orig is None:
                p.unlink(missing_ok=True)
            elif not p.exists() or p.read_text() != orig:
                p.write_text(orig)

    def _plan(self, names):
        chosen = [r for r in self.rows if r['name'] in names]
        results, file_names = {}, collections.defaultdict(list)
        self._restore()     # the Runner may have left another set's texts on disk
        try:
            pending = chosen
            for npass in range(max(1, self.passes)):
                retry = []
                for r in pending:
                    why, info = self._one(r)
                    if why:
                        results[r['id']] = ('refused', why, 0, [])
                        if ROW_RETRY.match(why):
                            retry.append(r)
                        continue
                    results[r['id']] = ('accepted', '', info['casts'], info['files'])
                    for f in info['files']:
                        if r['name'] not in file_names[f]:
                            file_names[f].append(r['name'])
                if not retry or len(retry) == len(pending):
                    break
                pending = retry
            texts = {}
            for rel, orig in self.originals.items():
                p = self.root / rel
                now = p.read_text() if p.exists() else None
                if now != orig:
                    texts[rel] = now
        finally:
            self._restore()
        accepted = {r['name'] for r in chosen if results[r['id']][0] == 'accepted'}
        held = {}
        for r in chosen:
            if r['name'] not in accepted:
                held.setdefault(r['name'], results[r['id']][1])
        self.row_results[names] = results
        # the Runner proves the set without its held names on these very texts: key the rows by that set too
        self.row_results.setdefault(frozenset(accepted), results)
        self.log('plan: %d names -> %d accepted, %d held, %d files' % (len(names), len(accepted), len(held),
                                                                      len(texts)))
        return texts, {}, dict(file_names), held


def read_rows(path):
    rows = read_tsv(path)
    missing = [f for f in ('id', 'function', 'file', 'param', 'type') if rows and f not in rows[0]]
    if missing:
        raise SystemExit('%s: missing columns %s' % (path, ', '.join(missing)))
    return rows


def run_rows(root, out, rows_path, exclude, workers, max_proofs, no_proof, affected, log, passes=2,
             prover=None, dry_run=False):
    """Plan rows together. Restore the preview or prove and retain the accepted texts."""
    import types
    import sig_batch as SB
    root = Path(root).resolve()
    rows = read_rows(rows_path)
    editable = lambda f: in_scope(f, (), exclude)  # noqa: E731
    t0 = time.time()
    batch = RowPlan(root, rows, editable, log, passes)
    log('rows: %d rows over %d functions (index %.0fs)' % (len(batch.rows), len(batch.cands), time.time() - t0))
    screen = False
    if dry_run:
        no_proof = True
    if prover is None and not no_proof:
        prover = SB.Prover(root, affected, types.SimpleNamespace(corpus=batch.index.corpus), batch.originals,
                           workers, log)
        # screen proofs (one compile per distinct source and copy kind) attribute failing steps cheaply; the
        # accepting proof is always the full scope
        screen = 'select' in prover.mod.prove.__code__.co_varnames
    runner = SB.Runner(root, batch, out, prover=prover, log=log, no_proof=no_proof, max_proofs=max_proofs,
                       screen=screen)
    try:
        final, entry, _ = runner.run()
        written = dict(runner.written)
    finally:
        if dry_run:
            runner.restore()
    results = batch.row_results.get(frozenset(final), {}) if final else {}
    out_rows = []
    for r in batch.rows:
        if r['name'] in final and r['id'] in results:
            verdict, why, casts, files = results[r['id']]
        elif r['name'] in runner.dropped:
            verdict, why, casts, files = 'backed_off', runner.dropped[r['name']], 0, []
            # a planning refusal of this very row says more than the name's back-off
            for res in batch.row_results.values():
                if r['id'] in res and res[r['id']][0] == 'refused':
                    verdict, why = 'refused', res[r['id']][1]
                    break
        else:
            verdict, why, casts, files = 'refused', 'not_planned', 0, []
        if dry_run and verdict == 'accepted':
            verdict = 'planned'
        out_rows.append(dict(id=r['id'], function=r['function'], file=r['file'], param=r['param'], type=r['type'],
                             verdict=verdict, reason=why, casts_removed=casts, files=','.join(files)))
    write_tsv(out / 'rows.tsv', out_rows, ROW_RESULT_FIELDS)
    changed = sorted(written)
    (out / 'changed_files.txt').write_text(''.join(f + '\n' for f in changed))
    summ = dict(rows=len(out_rows), verdicts=dict(collections.Counter(r['verdict'] for r in out_rows)),
                reasons=dict(collections.Counter(re.split(r'[:@]', r['reason'])[0] for r in out_rows
                                                 if r['verdict'] != 'accepted')),
                functions=len(final), proofs=runner.proofs, backoffs=runner.backoffs, changed_files=len(changed),
                casts_removed=sum(casts_of(f, batch.originals[f] or '') - casts_of(f, written[f] or '')
                                  for f in changed if f.endswith(('.c', '.h'))))
    (out / 'summary.json').write_text(json.dumps(summ, indent=1, sort_keys=True, default=str) + '\n')
    log('rows: %s; %d functions, %d files, casts -%d, %d proofs' % (
        json.dumps(summ['verdicts'], sort_keys=True), len(final), len(changed), summ['casts_removed'],
        len(runner.proofs)))
    return summ


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('mode', choices=('census', 'apply', 'callbacks', 'own-view', 'rows'))
    ap.add_argument('--rows', type=Path, help='rows: TSV of id, function, file, param, type[, replace, evidence]')
    ap.add_argument('--affected', type=Path, help="rows: tools/build/affected.py (default: the root's own)")
    ap.add_argument('--max-proofs', type=int, default=40, help='rows: proof budget of the bisection')
    ap.add_argument('--no-proof', action='store_true', help='rows: plan and write only (the caller proves)')
    ap.add_argument('--sign-remap', action='store_true',
                    help='rows: a load may map to the same-width member of the other signedness (the proof decides)')
    ap.add_argument('--spec', type=Path, help='callbacks: {"type": "T *", "param": 0, "symbols": [...]}')
    ap.add_argument('--root', type=Path, default=ROOT)
    ap.add_argument('--scope', nargs='+', default=[], help='caller/declaration files (and editable files)')
    ap.add_argument('--def-scope', nargs='*', help='definitions that may be retyped (default: --scope)')
    ap.add_argument('--exclude', nargs='*', default=[], help='paths owned by other lanes: never edited')
    ap.add_argument('--symbols', nargs='*', default=[])
    ap.add_argument('--out', type=Path, required=True)
    ap.add_argument('--census', type=Path, help='apply: reuse a census directory instead of re-running it')
    ap.add_argument('--workers', type=int, default=4)
    ap.add_argument('--max-closure', type=int, default=400, help='refuse transactions reaching more TUs')
    ap.add_argument('--no-decls', action='store_true', help='retype only; do not publish prototypes')
    ap.add_argument('--no-owner', action='store_true', help='do not add prototypes to owning folder headers')
    ap.add_argument('--passes', type=int, default=3, help='re-run refused families while a pass accepts any')
    write = ap.add_mutually_exclusive_group()
    write.add_argument('--apply', action='store_true', help='own-view or rows: write selected candidates')
    write.add_argument('--dry-run', action='store_true', help='rows: preview edits without retaining them')
    ap.add_argument('--limit', type=int, default=20, help='own-view: at most this many candidate transactions')
    ap.add_argument('--min-casts', type=int, default=3, help='own-view: minimum member casts on a parameter')
    ap.add_argument('--plan', type=Path, help='own-view: reuse a dry plan from this unchanged base')
    ap.add_argument('--entry-only', action='store_true', help='own-view: retain generic signature, hoist one cast')
    ap.add_argument('--trial', action='store_true', help='own-view: compile trial per (function, variable) group '
                    '(parameters and locals) instead of the static holds; --limit 0 trials every row')
    ap.add_argument('--skip-targets', nargs='*', default=[], help='own-view --trial: target type names to hold')
    ap.add_argument('--jobs', type=int, default=2, help='own-view --trial: parallel workers over TU-disjoint files')
    args = ap.parse_args(argv)
    if args.dry_run and args.mode != 'rows':
        ap.error('--dry-run is for rows')
    root = args.root.resolve()
    if root != ROOT:
        raise SystemExit('run the copy of this tool inside --root (tools/proto resolves ROOT from its own path)')
    os.chdir(root)
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    if not (out / '.ignore').exists():
        (out / '.ignore').write_text('deps.json\nprobes.jsonl\n')
    logf = open(out / 'run.log', 'a')

    def log(msg):
        line = time.strftime('%H:%M:%S ') + msg
        print(line, flush=True)
        logf.write(line + '\n')
        logf.flush()

    if args.mode == 'rows':
        global SIGN_REMAP
        SIGN_REMAP = args.sign_remap
        if not args.rows:
            ap.error('rows needs --rows')
        dirty = subprocess.run(['git', '-C', str(root), 'status', '--porcelain', '-uno', '--', 'src', 'include'],
                               capture_output=True, text=True).stdout.strip()
        if dirty:
            raise SystemExit('src/ or include/ has uncommitted changes; commit first:\n' + dirty[:600])
        if not 1 <= args.workers <= 8:
            ap.error('between 1 and 8 workers on this host')
        summ = run_rows(root, out, args.rows, args.exclude, args.workers, args.max_proofs, args.no_proof,
                        args.affected or root / 'tools/build/affected.py', log, args.passes, dry_run=args.dry_run)
        return 0 if args.dry_run or summ['functions'] or set(summ['reasons']) <= {'nothing_to_change'} else 1
    if args.mode == 'own-view' and args.trial:
        own_view_trial_run(root, out, args.scope, args.exclude, args.min_casts, args.limit, args.jobs,
                           args.max_closure, log, args.plan, args.skip_targets)
        return 0
    if args.mode == 'own-view':
        own_view_run(root, out, args.scope, args.min_casts, args.apply, args.limit, args.workers,
                     args.max_closure, log, args.plan, args.entry_only)
        return 0
    if args.mode == 'callbacks':
        spec = json.loads(args.spec.read_text())
        results, prover, originals = apply_callbacks(root, out, spec, args.scope, args.exclude, args.workers,
                                                     args.max_closure, log)
        with open(out / 'families.jsonl', 'w') as fh:
            for r in results:
                fh.write(json.dumps(r, sort_keys=True) + '\n')
        changed = {f for f, t in originals.items() if (root / f).read_text() != t}
        (out / 'changed_files.txt').write_text(''.join(f + '\n' for f in sorted(changed)))
        with open(out / 'receipt.jsonl', 'w') as fh:
            for r in prover.receipts:
                fh.write(json.dumps(r, sort_keys=True) + '\n')
        summ = dict(callbacks=dict(collections.Counter(r['verdict'] for r in results)),
                    casts_removed=sum(r.get('casts_removed', 0) for r in results),
                    tus_proven=len({r['source'] for r in prover.receipts}), changed_files=len(changed))
        (out / 'summary.json').write_text(json.dumps(summ, indent=2, sort_keys=True) + '\n')
        log('callbacks: ' + json.dumps(summ, sort_keys=True))
        return 0
    def_scope = args.def_scope if args.def_scope is not None else args.scope
    def_ok = lambda f: in_scope(f, def_scope, args.exclude)
    cdir = out if args.mode == 'census' else (args.census or out / 'census')
    if args.mode == 'census' or not args.census:
        rows, sites, probes, counts = census(root, args.scope, args.symbols, args.exclude, args.workers, log, def_ok)
        cdir.mkdir(parents=True, exist_ok=True)
        write_tsv(cdir / 'holds.tsv', counts.pop('held'), ['file', 'symbol', 'reason', 'definition', 'evidence'])
        write_tsv(cdir / 'census.tsv', rows, CENSUS_FIELDS)
        write_tsv(cdir / 'sites.tsv', sites, SITE_FIELDS)
        with open(cdir / 'probes.jsonl', 'w') as fh:
            for p in probes:
                fh.write(json.dumps(p, sort_keys=True) + '\n')
        write_tsv(cdir / 'refusals.tsv', [dict(p, errors=len(p['errors']), first=(p['errors'][0][3] if p['errors'] and
                                                isinstance(p['errors'][0], (list, tuple)) else ''))
                                          for p in probes if p['status'] != 'ok'], ['file', 'symbol', 'status', 'errors', 'first'])
        summ = dict(counts, probes=dict(collections.Counter(p['status'] for p in probes)),
                    parameters=len(rows), klass=dict(collections.Counter(r.get('klass') for r in rows)),
                    fix_side=dict(collections.Counter(r.get('fix_side') for r in rows)),
                    failing_arguments=len(sites), site_fix=dict(collections.Counter(s['fix'] for s in sites)),
                    site_holder=dict(collections.Counter(s['holder'] for s in sites)))
        (cdir / 'summary.json').write_text(json.dumps(summ, indent=2, sort_keys=True) + '\n')
        log('census: ' + json.dumps(summ, sort_keys=True))
        if args.mode == 'census':
            return 0
    rows = read_tsv(cdir / 'census.tsv')
    probes = [json.loads(l) for l in (cdir / 'probes.jsonl').read_text().splitlines() if l.strip()]
    if args.symbols:
        rows = [r for r in rows if r['symbol'] in args.symbols]
    total0, scoped0 = count_remaining(root, args.scope, args.exclude)
    log('empty declarations before: %d tree-wide, %d in scope' % (total0, scoped0))
    results, prover, originals, units = apply_families(root, out, rows, probes, args.scope, args.exclude, def_scope,
                                                       args.workers, args.max_closure, log, args.passes)
    with open(out / 'families.jsonl', 'w') as fh:
        for r in results:
            fh.write(json.dumps(r, sort_keys=True) + '\n')
    accepted = sorted({r['symbol'] for r in results if r['verdict'] in ('accepted', 'compatible')})
    owners, decls = [], []
    editable = lambda f: in_scope(f, args.scope, args.exclude)
    if accepted and not args.no_decls:
        if not args.no_owner:
            owners = add_owner_prototypes(root, prover, units, [r['symbol'] for r in results if r['verdict'] == 'accepted'
                                                                 and ':' in r['definition']], editable, log)
            write_tsv(out / 'owners.tsv', owners, ['symbol', 'header', 'verdict', 'reason', 'tus'])
            for o in owners:
                if o['verdict'] == 'accepted':
                    originals.setdefault(o['header'], None)
        decls = apply_decls(root, prover, units, args.scope, args.exclude, accepted, log)
        write_tsv(out / 'decls.tsv', decls, ['file', 'symbol', 'verdict', 'action', 'reason'])
    total1, scoped1 = count_remaining(root, args.scope, args.exclude)
    changed = {f for f, t in originals.items() if t is None or (root / f).read_text() != t}
    changed |= {d['file'] for d in decls if d['verdict'] == 'accepted'}
    (out / 'changed_files.txt').write_text(''.join(f + '\n' for f in sorted(changed)))
    with open(out / 'receipt.jsonl', 'w') as fh:
        for r in prover.receipts:
            fh.write(json.dumps(r, sort_keys=True) + '\n')
    summ = dict(empty_declarations_before=dict(tree=total0, scope=scoped0),
                empty_declarations_after=dict(tree=total1, scope=scoped1),
                families=dict(collections.Counter(r['verdict'] for r in results)),
                refusal_reasons=dict(collections.Counter(re.split(r'[:@]', r['reason'])[0]
                                                         for r in results if r['verdict'] == 'refused')),
                rollback_reasons=dict(collections.Counter(re.split(r'[:@]', r['reason'])[0]
                                                          for r in results if r['verdict'] == 'rolled_back')),
                casts_removed_by_families=sum(r.get('casts_removed', 0) for r in results),
                owner_prototypes=dict(collections.Counter(o['verdict'] for o in owners)),
                declarations=dict(collections.Counter(d['verdict'] for d in decls)),
                tus_proven=len({r['source'] for r in prover.receipts}), changed_files=len(changed))
    (out / 'summary.json').write_text(json.dumps(summ, indent=2, sort_keys=True) + '\n')
    log('apply: ' + json.dumps(summ, sort_keys=True))
    return 0


if __name__ == '__main__':
    sys.exit(main())
