#!/usr/bin/env python3
"""Weak data declarations: give a data object the type its cast uses agree on, and strip those casts.

    data_decl_retype.py census --root ROOT [--out FILE] [--name NAME ...] [--min-casts N]
    data_decl_retype.py apply  --root ROOT --plan FILE [--names NAME ...] [--dry-run]

census lists every file-scope data object (an extern declaration or a definition in src/ or include/, from
tools/lint/decl_agreement.py's data parse) that is read through a pointer cast: each lexical use of the object
whose nearest enclosing operator is a cast to a pointer type, `(T *)object`, `(T *)&object` or `(T *)(&object)`.
A use inside a function or file that declares a local of the same name is not the object and is skipped.

Per object: the declarations with their types and files, the definitions, the cast-to types at every use with
their counts, and a verdict:
  one_type          every cast use asks for one object type (T for `(T *)&object`, `T *` for `(T *)object` of a
                    pointer object, the element T for `(T *)object` of an array)
  several_views_of_one_record  the cast uses ask for one named record plus generated views (S_, Rec_, Row_ ...):
                    the views fold into the record (record work), the declaration waits for them
  several_objects   the uses ask for two or more named records: two objects behind one label (a hold, never a cast
                    kept behind a new accessor)
  no_evidence       the cast targets are byte or word pointers only (a byte walk or a raw word access is not a type)
and an apply column: ready (one_type, exactly one declaration, no definition in C, not an array whose element size
would change, a target that is a named record or a scalar), or the reason it is not.

apply reads a census TSV (the plan) and, for each `ready` row (or the rows named with --names), rewrites the ONE
declaration to the census type and strips the cast at each recorded use:
    (T *)&object      -> &object
    *(T *)&object     -> object          (the dereference of the cast address)
    ((T *)&object)->m -> object.m
    (T *)object       -> object
It changes nothing else.  Proof is the caller's (compile every including unit; keep when objects are identical).
"""
from __future__ import annotations

import argparse
import collections
import csv
import os
from pathlib import Path
import re
import sys

HERE = Path(__file__).resolve().parent
for p in (HERE.parent / 'lint', HERE.parent):
    if str(p) not in sys.path:
        sys.path.insert(0, str(p))

import decl_agreement as DA  # noqa: E402

COMMENT_OR_STRING = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
IDENT = re.compile(r'[A-Za-z_]\w*')
TYPE_WORDS = r'(?:(?:const|volatile|struct|union|enum|unsigned|signed)\s+)*[A-Za-z_]\w*(?:\s+(?:int|char|short|long))*'
# a cast to a pointer type whose operand starts here: (T *) [ ( ]* [ & ] [ ( ]*  NAME
CAST_BEFORE = re.compile(r'\(\s*(' + TYPE_WORDS + r'(?:\s*\*)+)\s*\)\s*((?:\(\s*)*)(&\s*)?((?:\(\s*)*)$')
BYTE_WORD = frozenset(('void*', 'unsigned char*', 'signed char*', 'char*', 'short*', 'unsigned short*',
                       'int*', 'unsigned int*', 'unsigned*', 'signed*', 'long*', 'unsigned long*', 'void**'))
SCALARS = frozenset(('unsigned char', 'signed char', 'char', 'short', 'unsigned short', 'int', 'unsigned int',
                     'long', 'unsigned long', 'void'))
FIELDS = ['object', 'casts', 'verdict', 'apply', 'object_type', 'declarations', 'definitions', 'cast_uses',
          'files', 'sites']


def blank(text):
    """Comments and literals blanked to spaces, newlines kept: offsets and lines survive."""
    return COMMENT_OR_STRING.sub(lambda m: re.sub(r'[^\n]', ' ', m.group(0)), text)


def blank_preprocessor(text):
    out = []
    for line in text.split('\n'):
        out.append(' ' * len(line) if line.lstrip().startswith('#') else line)
    return '\n'.join(out)


def depths(text):
    """Brace depth before each offset."""
    out, d = [], 0
    for ch in text:
        out.append(d)
        if ch == '{':
            d += 1
        elif ch == '}':
            d = max(0, d - 1)
    out.append(d)
    return out


def blocks(text, depth):
    """Top-level block number at each offset (-1 at file scope); a parameter list belongs to the block after it."""
    out, current, count = [], -1, -1
    for i, ch in enumerate(text):
        if ch == '{' and depth[i] == 0:
            count += 1
            current = count
        out.append(current if depth[i] > 0 or (ch == '{' and depth[i] == 0) else -1)
        if ch == '}' and depth[i + 1] == 0:
            current = -1
    out.append(-1)
    return out


def local_names(text, depth, names):
    """{(name, block)} for names (of `names`) declared inside a function as a local or parameter: their uses in
    that function are not the object."""
    block = blocks(text, depth)
    out = set()
    for m in re.finditer(r'(?<![\w.>])(' + TYPE_WORDS + r')((?:\s*\*)*)\s*([A-Za-z_]\w*)\s*(?=[;=\[,)])', text):
        name = m.group(3)
        if name not in names:
            continue
        head = m.group(1).split()
        if head[-1] in ('return', 'else', 'case', 'goto', 'sizeof', 'extern', 'typedef'):
            continue
        before = text[max(0, m.start() - 80):m.start()]
        if re.search(r'\bextern\s+[^;{}]*$', before):
            continue
        if depth[m.start()] > 0:
            out.add((name, block[m.start()]))
        elif re.search(r'[(,]\s*$', before):
            nxt = text.find('{', m.end())
            semi = text.find(';', m.end())
            if nxt >= 0 and (semi < 0 or nxt < semi):
                out.add((name, block[nxt]))
    return out, block


GENERATED = re.compile(r'(?:^|_)S_(?:func_)?[0-9A-Fa-f]{6,8}|^Rec_|^Row_|^R\d+_|^CL_|^CB_|^E_|^T_[0-9A-Fa-f]|^D_[0-9A-Fa-f]|'
                       r'View$|_pre$|^Func[0-9A-Fa-f]{8}|[0-9A-Fa-f]{8}|^Copy\d+$|^PackedCopy|^Bytes\d+$|^Words\d+$|^Elem$|'
                       r'^floor_(?:generate|spawns)_isolated|^ovl_')


def tight(t):
    return re.sub(r'\s*\*', '*', re.sub(r'\s+', ' ', t.replace('const ', ''))).strip()


def generated(t):
    base = t.rstrip('*[] ').split()[-1] if t.strip('*[] ') else ''
    return bool(GENERATED.search(base))


def norm(t):
    return re.sub(r'\s+', ' ', re.sub(r'\s*\*', ' *', t.replace('struct ', '').replace('const ', ''))).strip()


def pointee(t):
    return t[:-1].strip() if t.endswith('*') else None


class Object:
    def __init__(self, name):
        self.name = name
        self.decls = []   # (file, line, element, dims)
        self.defs = []
        self.uses = []    # (file, line, addr, target, chain)
        self.plain = 0
        self.regions = 1


def scan(root, files=None):
    root = Path(root)
    parse = DA.parse_data_files(root, files)
    aliases = parse['aliases']
    objects = {}
    for rel, (_, decls, defs, statics) in parse['files'].items():
        for role, rows in (('decls', decls), ('defs', defs)):
            for name, line, element, dims in rows:
                if name in statics or not element:
                    continue    # a static is file-private; an empty element is a type name, not an object
                o = objects.setdefault(name, Object(name))
                getattr(o, role).append((rel, line, element, dims))
    # an address-named symbol reused by several load images is several objects (decl_agreement's region model)
    try:
        grouped = DA.group_data(parse, DA.RegionModel.load(root))
        regions = collections.Counter(key.split('@')[0] for key in grouped)
        for name, o in objects.items():
            o.regions = regions.get(name, 1)
    except Exception:  # noqa: BLE001 - no instance ledger: treat each name as one object
        pass
    names = set(objects)
    for rel in sorted(parse['files']):
        text = (root / rel).read_text(errors='replace')
        clean = blank_preprocessor(blank(text))
        present = names & set(IDENT.findall(clean))
        if not present:
            continue
        depth = depths(clean)
        shadow, block = local_names(clean, depth, present)
        for m in IDENT.finditer(clean):
            name = m.group(0)
            if name not in present or (name, block[m.start()]) in shadow:
                continue
            pre = clean[max(0, m.start() - 200):m.start()]
            if re.search(r'(?:\.|->)\s*$', pre):
                continue
            post = clean[m.end():m.end() + 2].lstrip()
            if post.startswith('('):
                continue
            if depth[m.start()] == 0:
                continue
            o = objects[name]
            c = CAST_BEFORE.search(pre)
            line = clean.count('\n', 0, m.start()) + 1
            if not c:
                o.plain += 1
                continue
            if (c.group(2) or c.group(4)) and not clean[m.end():m.end() + 40].lstrip().startswith((')', '[')):
                o.plain += 1    # (T *)(object + k): the cast is on a sum, not on the object
                continue
            target = tight(DA.normalize_type(c.group(1).replace('struct ', ''), aliases))
            chain = 1
            rest = pre[:c.start()]
            while True:
                c2 = re.search(r'\(\s*(' + TYPE_WORDS + r'(?:\s*\*)+)\s*\)\s*(?:\(\s*)*$', rest)
                if not c2:
                    break
                chain += 1
                rest = rest[:c2.start()]
            raw = re.sub(r'\s+', ' ', c.group(1)).strip()
            o.uses.append((rel, line, bool(c.group(3)), target, chain, raw))
    return objects, aliases


def wanted_type(o, use, aliases):
    """The object type a cast use asks for, or None for a byte or word view."""
    rel, line, addr, target, chain, _raw = use
    if target in BYTE_WORD or chain > 1:
        return None
    p = pointee(target)
    if p is None:
        return None
    decl = (o.decls or o.defs)[0]
    element, dims = decl[2], decl[3]
    if addr:
        return p if not dims and p not in BYTE_WORD and p + '*' not in BYTE_WORD and p != 'void' else None
    if dims:
        return p + '[]'
    if element.endswith('*') or element in SCALARS:
        return target
    return None


def verdict(o, aliases):
    want = collections.Counter()
    for u in o.uses:
        want[wanted_type(o, u, aliases)] += 1
    real = [t for t in want if t]
    if not real:
        return 'no_evidence', '', want
    if len(real) == 1:
        return 'one_type', real[0], want
    named = {t for t in real if not generated(t)}
    if len(named) <= 1:
        return 'several_views_of_one_record', next(iter(named), ''), want
    return 'several_objects', '', want


def apply_state(o, v, t):
    if v != 'one_type':
        return v
    if o.regions > 1:
        return 'several_load_regions'
    if o.defs:
        return 'defined_in_c'
    headers = [d for d in o.decls if d[0].endswith('.h')]
    if len(o.decls) != 1 or not headers:
        return 'declarations_%d' % len(o.decls)
    if any(u[2] is False and u[3] in BYTE_WORD for u in o.uses):
        return 'byte_views_remain'
    if t.endswith('[]') and o.decls[0][3] and o.decls[0][3][0] is not None:
        return 'sized_array'
    element, dims = o.decls[0][2], o.decls[0][3]
    if o.plain and not t.endswith('*') and not element.endswith('*'):
        return 'plain_uses_of_scalar'
    if any(u[3] in BYTE_WORD for u in o.uses):
        return 'byte_views_remain'
    if generated(t):
        return 'generated_view'
    return 'ready'


def census(root, names=None, min_casts=1):
    objects, aliases = scan(root)
    rows = []
    for name, o in objects.items():
        if names and name not in names:
            continue
        if len(o.uses) < min_casts:
            continue
        v, t, want = verdict(o, aliases)
        rows.append(dict(
            object=name, casts=sum(u[4] for u in o.uses), verdict=v, apply=apply_state(o, v, t), object_type=t,
            declarations='; '.join(f'{f}:{l} {DA.show_type(e, d)}' for f, l, e, d in o.decls),
            definitions='; '.join(f'{f}:{l} {DA.show_type(e, d)}' for f, l, e, d in o.defs),
            cast_uses='; '.join(f'{k or "view"}:{n}' for k, n in want.most_common()),
            files=len({u[0] for u in o.uses}),
            sites='; '.join(f'{f}:{l}:{"&" if a else ""}{raw}' for f, l, a, _t, _c, raw in o.uses)))
    rows.sort(key=lambda r: (-r['casts'], r['object']))
    return rows


def write_rows(rows, out):
    w = csv.DictWriter(out, FIELDS, delimiter='\t', lineterminator='\n')
    w.writeheader()
    for r in rows:
        w.writerow(r)


def read_plan(path):
    with open(path, newline='') as f:
        return list(csv.DictReader(f, delimiter='\t'))


def spelled(t):
    """Declaration spelling of a census type: (base text, stars, array suffix)."""
    arr = t.endswith('[]')
    t = t[:-2] if arr else t
    stars = len(t) - len(t.rstrip('*').rstrip())
    base = t.rstrip(' *')
    return base, t.count('*'), '[]' if arr else ''


SPELL = {'unsigned char': 'u8', 'signed char': 's8', 'short': 's16', 'unsigned short': 'u16', 'int': 's32',
         'unsigned int': 'u32', 'long': 's32', 'unsigned long': 'u32'}


def retype_declaration(text, name, new_type):
    """Rewrite `extern <old> name[...];` (one declarator) to the new type; None when not found or shared."""
    base, stars, arr = spelled(new_type)
    base = SPELL.get(base, base)
    pat = re.compile(r'^([ \t]*extern\s+)([^;{}()]*?)\b' + re.escape(name) + r'\s*(\[[^\]]*\])?\s*;', re.M)
    matches = list(pat.finditer(text))
    if len(matches) != 1:
        return None
    m = matches[0]
    if ',' in m.group(2):
        return None
    stars_text = '*' * stars
    decl = f'{m.group(1)}{base} {stars_text}{name}{arr or ""};'
    return text[:m.start()] + decl + text[m.end():]


def strip_casts(text, name, target, array=False):
    """Remove casts `(target)` applied to name or &name in text; returns (text, removed).  For an array object
    `(T *)&array` becomes `array` (the first element's address), not `&array`."""
    toks = [t for t in re.findall(r'[A-Za-z_]\w*|\*', target) if t not in ('const', 'struct')]
    tw = r'\s*'.join(re.escape(tok) for tok in toks)
    cast = r'\(\s*(?:const\s+)?(?:struct\s+)?' + tw + r'\s*\)\s*'
    n = 0
    if array:
        pat0 = re.compile(cast + r'(?:&\s*' + re.escape(name) + r'\b|\(\s*&\s*' + re.escape(name) + r'\s*\))')
        text, k = pat0.subn(name, text)
        n += k
    # ((T *)&name)->m  -> name.m
    pat1 = re.compile(r'\(\s*' + cast + r'&\s*' + re.escape(name) + r'\b\s*\)\s*->')
    text, k = pat1.subn(name + '.', text)
    n += k
    # *(T *)&name -> name   ; *(T *)(&name) -> name
    pat2 = re.compile(r'\*\s*' + cast + r'(?:&\s*' + re.escape(name) + r'\b|\(\s*&\s*' + re.escape(name) + r'\s*\))')
    text, k = pat2.subn(name, text)
    n += k
    # (T *)&name -> &name ; (T *)(&name) -> (&name)
    pat3 = re.compile(cast + r'(?=(?:\(\s*)?&\s*' + re.escape(name) + r'\b)')
    text, k = pat3.subn('', text)
    n += k
    # (T *)name -> name
    pat4 = re.compile(cast + r'(?=(?:\(\s*)*' + re.escape(name) + r'\b(?!\s*\())')
    text, k = pat4.subn('', text)
    n += k
    if n:
        # the parentheses that held the cast expression: (name)[i], (name)->m, (name).m -> name[i] ...
        text = re.sub(r'(?<![\w\])\]])\(\s*(' + re.escape(name) + r')\s*\)(?=\s*(?:\[|->|\.))', r'\1', text)
    return text, n


def apply(root, plan, names=None, dry_run=False, log=sys.stdout):
    root = Path(root)
    done = []
    for r in plan:
        if names and r['object'] not in names:
            continue
        if not names and r['apply'] != 'ready':
            continue
        name, new = r['object'], r['object_type']
        decl_file = r['declarations'].split(':')[0]
        path = root / decl_file
        text = path.read_text()
        changed = retype_declaration(text, name, new)
        if changed is None:
            print(f'REFUSED\t{name}\tdeclaration not found as one extern declarator in {decl_file}', file=log)
            continue
        edits = {decl_file: changed}
        removed = 0
        targets = collections.defaultdict(set)
        for site in r['sites'].split('; '):
            f, _line, t = site.split(':', 2)
            targets[f].add(t.lstrip('&'))
        array = new.endswith('[]')
        for f, ts in sorted(targets.items()):
            body = edits.get(f, (root / f).read_text())
            for t in sorted(ts):
                body, k = strip_casts(body, name, t, array)
                removed += k
            edits[f] = body
        if not dry_run:
            for f, body in edits.items():
                (root / f).write_text(body)
        done.append((name, new, removed, sorted(edits)))
        print(f'APPLIED\t{name}\t{new}\tcasts_removed={removed}\tfiles={len(edits)}', file=log)
    return done


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd', required=True)
    c = sub.add_parser('census')
    c.add_argument('--root', default='.')
    c.add_argument('--out')
    c.add_argument('--name', action='append')
    c.add_argument('--min-casts', type=int, default=1)
    a = sub.add_parser('apply')
    a.add_argument('--root', default='.')
    a.add_argument('--plan', required=True)
    a.add_argument('--names', nargs='*')
    a.add_argument('--dry-run', action='store_true')
    args = ap.parse_args(argv)
    if args.cmd == 'census':
        rows = census(args.root, set(args.name or ()), args.min_casts)
        if args.out:
            with open(args.out, 'w') as f:
                write_rows(rows, f)
        else:
            write_rows(rows, sys.stdout)
        tally = collections.Counter((r['verdict'], r['apply']) for r in rows)
        print(f'{len(rows)} objects read through casts, {sum(int(r["casts"]) for r in rows)} casts: ' +
              ', '.join(f'{v}/{a} {n}' for (v, a), n in sorted(tally.items())), file=sys.stderr)
        return 0
    plan = read_plan(args.plan)
    apply(args.root, plan, set(args.names or ()), args.dry_run)
    return 0


if __name__ == '__main__':
    sys.exit(main())
