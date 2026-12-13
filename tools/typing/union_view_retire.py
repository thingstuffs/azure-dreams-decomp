#!/usr/bin/env python3
"""Retire union definitions by compile trial: unused members, one-view spellings, and the trial record.

    union_view_retire.py --id ID ... | --ids-file F | --status S --kind K   [--mode MODE] [--apply]
                         [--jobs 4] [--report OUT.tsv] [--skip ID ...]

For each union row of ledger/unions.jsonl (an inline `union { ... } field;` inside a record, or a
`typedef union { ... } Name;`):

  1. The members are parsed with their byte layout: a plain member `T m;`, an array, or a wrapper struct
     `struct { u8 pad[k]; T v; } m;` (its leaves at offset k).  Every `base->field.m...` access in the
     files whose include closure reaches the declaration is found; the base is resolved by the sign
     trial's type index and an unresolved base refuses the union (`unresolved_base`).
  2. --mode unused (the retire_candidate rows): members with no access are deleted.
       no member used   -> the field becomes padding `u8 pad_XX[n];` (XX its offset, read from a compile)
                           when nothing uses the field as a whole;
       one member used  -> the field is declared as that member (a wrapper's pad bytes become padding of
                           their own and its leaf takes the field's name, or unk_XX at its offset), and
                           each access `.field.m.v` becomes `.field`;
       several used     -> only the unused members go; the union stays (`reduced`).
     A typedef union left with one member becomes a struct of that member (no access changes).
  3. --mode view: each member in turn is tried as the ONE declared type, the other members'
     accesses respelled the plain way: a same-offset, same-width leaf of the other sign or type is the
     same field (written as it is); a narrower leaf at the top of a whole word read as `field >> k`, an
     unsigned one at its bottom read as `field & mask`, only when the source already shifts or masks that
     field elsewhere; a store into part of a word, or a whole-word
     access against a view of halves, has no plain spelling and refuses that member.  No cast is added.
     The first member whose spelling compiles every including unit identical is kept.  When none is,
     the row records which spellings were tried and which unit differed (hold `bytes_need_both_views`),
     or which access had no plain spelling (hold `no_single_view_spelling`).
  4. Every unit that includes the declaration is compiled against a cached baseline before anything is
     written; a unit that differs or fails refuses the change.  The ledger row is updated by the tool:
     status, evidence (the trial in words), members as the census reads them, hold_reason for holds.

  --mode scalar enumerates both signs and low-part value casts for plain integer fields. It refuses
  partial stores and escapes. --mode fold --zero-stores also accepts opposite-sign leaves used only to
  store zero. These modes leave refused rows intact. A trial always needs independent object comparison.

  --mode prove --reviews TSV binds manual proofs to their definitions and witnesses. Columns: id, sites
  (comma-separated src/file.c::function names), digest (review_digest, use - to request it), proof
  (a single UNION: comment without delimiters). Check the functions and object identity before accepting
  a digest. Select a subset with --id or --ids-file. Without --apply no files change.

  5. A row whose declaration the tool cannot find (any mode) is retired, without a trial, when its definition
     is gone: the census no longer finds the union and neither the row's file nor a file it includes defines
     the record or union type that held it (the row's owner; a same-named type elsewhere is another type).  The row reads `retired`, evidence "The record definition has no
     remaining references." (a hold's own verdict goes, earlier reviewed evidence stays), retired_to_cast
     empty.  When the row's file still reaches a definition of the name the row is held `decl_not_found` with it.

  6. --mode recite --since REV (ledger only, no trial): a RETIRED row whose cited casts were kept while their
     operand was respelled (the record that held the field replaced by a declared record, a member renamed) is
     re-cited.  Its entries at REV must each hold the cast on the row's field there; since REV the row's entries
     may only have been renumbered (or marked `(cast gone)`) by the refresh tools or re-cited by this mode, never
     edited.  Each REV site is
     carried through the file's REV-to-now diff (an unchanged line; in a changed hunk the same position among
     the lines that cast the same object, or the same line when the hunk changes line for line) onto the cast
     with the same text on the SAME object (the operand's pointer or variable as spelled); when the member chain was respelled, the new member must sit at the field's offset (its
     unk_XX name) with the field's width in the object's record (clang record layouts of the cited file).  The
     entry becomes `path:N CAST value cast of <members>` (the form ledger_integrity accepts as `named`), the
     retirement stays, and a sentence saying where the casts stand now goes before the earlier evidence.  The
     row is refused, unchanged, when any site's cast is gone, stands on another object or member, or cannot be
     placed without a guess; the integrity check then still reports it.
     Without --apply it prints what it would write.

--root is edited in place and restored after each trial: use a private tree.  Run one instance at a time.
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
sys.path[:0] = [str(TOOLS), str(HERE)]

import sign_trial as ST  # noqa: E402
import sign_pun_retire as SP  # noqa: E402
import union_census as UC  # noqa: E402

SCALAR_SIZE = {
    'char': 1, 'signed char': 1, 'unsigned char': 1, 's8': 1, 'u8': 1,
    'short': 2, 'signed short': 2, 'unsigned short': 2, 's16': 2, 'u16': 2,
    'int': 4, 'signed int': 4, 'unsigned int': 4, 'unsigned': 4, 's32': 4, 'u32': 4, 'long': 4,
    'unsigned long': 4, 'long long': 8, 'unsigned long long': 8, 's64': 8, 'u64': 8,
}
SCALAR_ALIGN = {k: min(v, 4) if v < 8 else 8 for k, v in SCALAR_SIZE.items()}
FIELD_HEX = re.compile(r'^unk_?([0-9A-Fa-f]+)$')


# --------------------------------------------------------------------------------------------- layout

def split_top(body: str, sep: str = ';') -> list[str]:
    """Split `body` at `sep` outside braces, brackets and parentheses."""
    out, depth, cur = [], 0, []
    for ch in body:
        if ch in '{[(':
            depth += 1
        elif ch in '}])':
            depth -= 1
        if ch == sep and depth == 0:
            out.append(''.join(cur))
            cur = []
        else:
            cur.append(ch)
    tail = ''.join(cur).strip()
    if tail:
        out.append(tail)
    return [p.strip() for p in out if p.strip()]


def type_size(ctype: str, dims: list[int]) -> tuple[int | None, int | None]:
    t = ' '.join(ctype.replace('volatile', '').replace('const', '').split())
    if '*' in t or '(' in t:
        size, align = 4, 4
    else:
        size, align = SCALAR_SIZE.get(t), SCALAR_ALIGN.get(t)
    if size is None:
        return None, None
    for d in dims:
        size *= d
    return size, align


def parse_decl(piece: str) -> dict | None:
    """`T name[a][b]` or a function pointer -> {name, type, dims, size, align}."""
    piece = ' '.join(piece.split())
    fp = re.match(r'^(.*?)\(\s*\*\s*([A-Za-z_]\w*)\s*\)\s*(\(.*\))$', piece)
    if fp:
        return dict(name=fp[2], type=piece, dims=[], size=4, align=4, fnptr=True)
    m = re.match(r'^(.*?)([A-Za-z_]\w*)\s*((?:\[[^\]]*\]\s*)*)$', piece)
    if not m or not m[1].strip():
        return None
    dims = []
    for d in re.findall(r'\[([^\]]*)\]', m[3]):
        try:
            dims.append(int(d.strip(), 0))
        except ValueError:
            return None
    ctype = m[1].strip()
    size, align = type_size(ctype, dims)
    return dict(name=m[2], type=ctype, dims=dims, size=size, align=align, fnptr=False)


def split_declarators(piece: str) -> list[str]:
    """`u8 red, green, blue` -> ['u8 red', 'u8 green', 'u8 blue'] (the base type is shared; a pointer star
    belongs to its declarator; a function pointer or a single declarator is returned as it is)."""
    parts = split_top(piece, ',')
    if len(parts) < 2 or '(' in piece:
        return [piece]
    first = re.match(r'^(.*?)([*\s]*)([A-Za-z_]\w*)\s*((?:\[[^\]]*\]\s*)*)$', parts[0])
    if not first or not first[1].strip():
        return [piece]
    base = first[1].strip()
    out = [parts[0]]
    for p in parts[1:]:
        if not re.match(r'^[*\s]*[A-Za-z_]\w*\s*(?:\[[^\]]*\]\s*)*$', p):
            return [piece]
        out.append(f'{base} {p.strip()}')
    return out


def layout_leaves(body: str, named=None) -> tuple[list[dict], int, int] | None:
    """Leaves (offset, type, dims, name, pad) of a struct body, its size and alignment; None when a member
    cannot be laid out.  A member of a named type (a typedef or tag the `named` index lays out) contributes
    its own leaves at its offset, named `member.leaf`."""
    if re.search(r'^\s*#', body, re.M):
        return None
    leaves, off, align_all = [], 0, 1
    for inner in split_top(body):
        for decl in split_declarators(inner):
            d = parse_decl(decl)
            sub = None
            if d is not None and d['size'] is None and named is not None and not d.get('fnptr'):
                sub = named.layout(d['type'])
                if sub is not None:
                    sleaves, ssize, salign = sub
                    n = 1
                    for k in d['dims']:
                        n *= k
                    d['size'], d['align'] = ssize * n, salign
                    if len(sleaves) == 1 and not sleaves[0]['name']:
                        sub = None                  # a scalar or pointer typedef: a leaf of its own
            if d is None or d['size'] is None:
                return None
            if off % d['align']:
                off += d['align'] - off % d['align']
            if sub is not None:
                if d['dims']:
                    return None                     # an array of records: not a leaf layout
                for leaf in sub[0]:
                    nl = dict(leaf)
                    nl['offset'] = off + leaf['offset']
                    nl['name'] = f"{d['name']}.{leaf['name']}"
                    leaves.append(nl)
            else:
                d['offset'] = off
                d['pad'] = bool(re.match(r'^(?:pad|reserved)(?:_|$|\d)', d['name'])) and \
                    d['type'] in ('u8', 'unsigned char', 's8', 'char')
                leaves.append(d)
            off += d['size']
            align_all = max(align_all, d['align'])
    if off % align_all:
        off += align_all - off % align_all
    return leaves, off, align_all


class NamedTypes:
    """Lexical layouts of named types under include/ (and one .c file when given): `typedef <scalar> N;`,
    pointer and function-pointer typedefs (4 bytes), `typedef struct [Tag] { ... } N;` / `struct Tag {...}`
    whose members lay out.  A name defined twice with different text is not resolved."""

    TYPEDEF_SCALAR = re.compile(r'\btypedef\s+((?:(?:unsigned|signed|const|volatile)\s+)*[A-Za-z_]\w*(?:\s+[A-Za-z_]\w*)?\s*\**)\s*([A-Za-z_]\w*)\s*;')
    TYPEDEF_FNPTR = re.compile(r'\btypedef\s+[^;{}()]*\(\s*\*\s*([A-Za-z_]\w*)\s*\)\s*\([^;{}]*\)\s*;')

    def __init__(self, root: Path, extra_texts=()):
        self.defs: dict[str, set] = {}
        texts = [p.read_text(errors='replace') for p in sorted((Path(root) / 'include').rglob('*.h'))]
        for text in list(texts) + list(extra_texts):
            self._scan(SP.strip_comments_keep_len(text))
        self._cache: dict[str, tuple | None] = {}

    def _scan(self, clean: str):
        for m in self.TYPEDEF_FNPTR.finditer(clean):
            self.defs.setdefault(m[1], set()).add(('ptr',))
        for m in self.TYPEDEF_SCALAR.finditer(clean):
            target, name = ' '.join(m[1].split()), m[2]
            if target.split()[0] in ('struct', 'union', 'enum'):
                continue
            self.defs.setdefault(name, set()).add(('alias', target))
        for m in re.finditer(r'\b(typedef\s+)?struct(?:\s+([A-Za-z_]\w*))?\s*\{', clean):
            open_ = m.end() - 1
            depth, j = 0, open_
            while j < len(clean):
                depth += (clean[j] == '{') - (clean[j] == '}')
                if depth == 0:
                    break
                j += 1
            if depth:
                continue
            body = ' '.join(clean[open_ + 1:j].split())
            names = []
            if m[1]:
                tail = re.match(r'\s*(?:__attribute__\s*\(\([^)]*\)\)\s*)?([A-Za-z_]\w*)\s*;', clean[j + 1:])
                if tail:
                    names.append(tail[1])
            if m[2]:
                names.append(m[2])
            for name in names:
                self.defs.setdefault(name, set()).add(('struct', body))

    def layout(self, ctype: str):
        """(leaves, size, align) of a named type, or None."""
        t = ' '.join(ctype.replace('volatile', '').replace('const', '').split())
        t = re.sub(r'^struct\s+', '', t)
        if t in self._cache:
            return self._cache[t]
        self._cache[t] = None                               # recursion guard
        got = None
        if '*' in t:
            got = ([dict(name='', type=t, dims=[], size=4, align=4, offset=0, pad=False, fnptr=False)], 4, 4)
        elif t in SCALAR_SIZE:
            got = ([dict(name='', type=t, dims=[], size=SCALAR_SIZE[t], align=SCALAR_ALIGN[t], offset=0, pad=False,
                         fnptr=False)], SCALAR_SIZE[t], SCALAR_ALIGN[t])
        else:
            defs = self.defs.get(t, set())
            if len(defs) == 1:
                kind = next(iter(defs))
                if kind[0] == 'ptr':
                    got = ([dict(name='', type=t, dims=[], size=4, align=4, offset=0, pad=False, fnptr=True)], 4, 4)
                elif kind[0] == 'alias':
                    got = self.layout(kind[1])
                    if got is not None and len(got[0]) == 1 and not got[0][0]['name']:
                        leaf = dict(got[0][0], type=t)        # keep the alias's own spelling
                        got = ([leaf], got[1], got[2])
                elif kind[0] == 'struct':
                    got = layout_leaves(kind[1], self)
        self._cache[t] = got
        return got


def parse_member(piece: str, named=None) -> dict | None:
    """A union member: plain declaration or `struct { ... } name` (leaves with offsets)."""
    piece = piece.strip()
    sm = re.match(r'^struct\s*(?:[A-Za-z_]\w*\s*)?\{(.*)\}\s*([A-Za-z_]\w*)\s*((?:\[[^\]]*\]\s*)*)$', piece, re.S)
    if sm:
        got = layout_leaves(sm[1], named)
        if got is None or sm[3].strip():
            return dict(name=sm[2], wrapper=True, leaves=None, size=None, text=piece)
        leaves, off, align_all = got
        return dict(name=sm[2], wrapper=True, leaves=leaves, size=off, align=align_all, text=piece)
    d = parse_decl(piece)
    if d is None:
        return None
    if d['size'] is None and named is not None and not d.get('fnptr'):
        sub = named.layout(d['type'])
        if sub is not None and not d['dims']:
            sleaves, ssize, salign = sub
            if len(sleaves) == 1 and not sleaves[0]['name']:
                d.update(size=ssize, align=salign)          # a scalar or pointer typedef
            else:
                # a member of a named record type: a wrapper whose leaves are the record's
                return dict(name=d['name'], wrapper=True, named_type=d['type'], leaves=[dict(l) for l in sleaves],
                            size=ssize, align=salign, text=piece)
    d.update(wrapper=False, offset=0, pad=False, text=piece)
    d['leaves'] = [dict(d)] if d['size'] is not None else None
    return d


def union_members(text: str, start: int, end: int, named=None) -> tuple[list[dict], str]:
    """Members of the union written at text[start:end] (`union [Tag] { ... } names;`) and its tail."""
    open_ = text.index('{', start)
    depth, j = 0, open_
    while j < end:
        if text[j] == '{':
            depth += 1
        elif text[j] == '}':
            depth -= 1
            if depth == 0:
                break
        j += 1
    raw = text[open_ + 1:j]
    members = [parse_member(p, named) for p in split_top(SP.strip_comments_keep_len(raw))]
    pieces = split_raw(raw)
    if len(pieces) == len(members):
        for member, piece in zip(members, pieces):
            if member is not None:
                member['raw'] = piece
    return members, text[j + 1:end]


# --------------------------------------------------------------------------------------------- location

class Loc:
    """Where a union row is declared, and its members."""

    def __init__(self, root, row, unions_by_id, named=None):
        self.rel = row['file']
        self.text = (root / self.rel).read_text(errors='replace')
        self.owner, self.field = row['owner'], row['path']
        self.typedef = (self.owner == self.field or not self.field
                        or row.get('count_basis') == 'member_suffix_upper_bound')
        self.found = False
        self.local = False
        if self.typedef:
            type_name = self.field or self.owner
            span = SP.find_typedef_union_decl(self.text, type_name)
            if span:
                self.owner = type_name
                self.start, self.end = span
                self.names = [type_name]
                self.found = True
            elif self.rel.endswith('.c'):
                # `union [Tag] { ... } name[, other];` declared inside a function (or at file scope of a .c)
                ordinal = int(row['id'].rsplit('#', 1)[1]) if re.search(r'#\d+$', row['id']) else 1
                got = find_local_union_decl(self.text, self.owner, ordinal)
                if got:
                    self.start, self.end, self.names, self.scope = got
                    self.typedef, self.local, self.found = False, True, True
                    self.field = self.owner
        else:
            path = SP.nested_owner_path(self.text, self.owner, self.field,
                                        SP.live_ordinal(row['id'], unions_by_id))
            if path is not None:
                self.owner = path
            loc = SP.find_inline_union_decl(self.text, self.owner, self.field)
            if loc:
                self.start, self.end, self.names = loc
                self.found = True
        if self.found:
            self.members, _ = union_members(self.text, self.start, self.end, named)


def _match_brace(clean: str, open_: int) -> int:
    depth, j = 0, open_
    while j < len(clean):
        depth += (clean[j] == '{') - (clean[j] == '}')
        if depth == 0:
            return j
        j += 1
    return -1


def enclosing_block(clean: str, pos: int) -> tuple[int, int]:
    """(open, close) of the outermost brace pair around pos (a function body), or the whole text."""
    depth, i, outer = 0, pos - 1, None
    while i >= 0:
        if clean[i] == '}':
            depth += 1
        elif clean[i] == '{':
            if depth == 0:
                outer = i
            else:
                depth -= 1
        i -= 1
    if outer is None:
        return 0, len(clean)
    close = _match_brace(clean, outer)
    return outer, (close if close >= 0 else len(clean))


def find_local_union_decl(text: str, name: str, ordinal: int = 1):
    """(start, end, [names], scope) of the `ordinal`-th `union [Tag] { ... } a, b;` declaring `name` that is
    not a member of a record (a function's local, or a .c file's variable); scope is the span its names are
    visible in (the function body, or the whole file)."""
    clean = SP.strip_comments_keep_len(text)
    seen = 0
    for m in re.finditer(r'(?<![\w])union(?:\s+[A-Za-z_]\w*)?\s*\{', clean):
        if re.search(r'\btypedef\s+$', clean[max(0, m.start() - 20):m.start()]):
            continue
        close = _match_brace(clean, m.end() - 1)
        if close < 0:
            continue
        tail = re.match(r'\s*([A-Za-z_]\w*(?:\s*\[[^\]]*\])?(?:\s*,\s*[A-Za-z_]\w*(?:\s*\[[^\]]*\])?)*)\s*(?:=[^;]*)?;',
                        clean[close + 1:])
        if not tail:
            continue
        names = [re.match(r'\s*([A-Za-z_]\w*)', n)[1] for n in tail[1].split(',')]
        if name not in names or SP._enclosing_owner(clean, m.start()) is not None:
            continue
        seen += 1
        if seen != ordinal:
            continue
        start = m.start()
        return start, close + 1 + tail.end(), names, enclosing_block(clean, m.start())
    return None


def variable_sites(text: str, names, member_names, scope=None, after: int = 0) -> list[dict]:
    """`name.m`, `name[i].m`, `name->m` accesses of local or file variables `names` (not `x.name`)."""
    clean = SP.strip_comments_keep_len(text)
    lo, hi = scope or (0, len(clean))
    lo = max(lo, after)
    pat = re.compile(r'(?<![\w.>])(' + '|'.join(map(re.escape, names)) + r')((?:\s*\[[^\]]*\])*)\s*(\.|->)\s*('
                     + '|'.join(re.escape(m) for m in sorted(member_names, key=len, reverse=True)) + r')\b')
    out = []
    for m in pat.finditer(clean, lo, hi):
        if clean[max(0, m.start() - 2):m.start()].rstrip().endswith('->'):
            continue
        after_t = clean[m.end():m.end() + 32]
        before = clean[max(0, m.start() - 32):m.start()]
        out.append(dict(start=m.start(), op_pos=m.start(), dot_pos=m.start(3), end=m.end(), base='', field=m[1],
                        member=m[4], arrow=m[3] == '->', is_lvalue=bool(SP.LVALUE_AFTER.match(after_t) or
                                                                         SP.PREINC_BEFORE.search(before)),
                        addr_taken=bool(SP.ADDR_BEFORE.search(before)), status='match'))
    return out


def cast_sites(text: str, tname: str, member_names) -> list[dict]:
    """`((T *)x)->m` and `((T *)x)[i].m` accesses through a cast to the typedef T."""
    clean = SP.strip_comments_keep_len(text)
    out = []
    for c in re.finditer(r'\(\s*' + re.escape(tname) + r'\s*\*\s*\)', clean):
        open_ = clean.rfind('(', 0, c.start())
        if open_ < 0 or clean[open_ + 1:c.start()].strip():
            continue
        depth, j = 0, open_
        while j < len(clean):
            depth += (clean[j] == '(') - (clean[j] == ')')
            if depth == 0:
                break
            j += 1
        m = re.compile(r'((?:\s*\[[^\]]*\])*)\s*(\.|->)\s*(' + '|'.join(
            re.escape(n) for n in sorted(member_names, key=len, reverse=True)) + r')\b').match(clean, j + 1)
        if not m:
            continue
        after_t = clean[m.end():m.end() + 32]
        before = clean[max(0, open_ - 32):open_]
        out.append(dict(start=open_, op_pos=open_, dot_pos=m.start(2), end=m.end(), base='', field=None,
                        member=m[3], arrow=m[2] == '->', is_lvalue=bool(SP.LVALUE_AFTER.match(after_t) or
                                                                         SP.PREINC_BEFORE.search(before)),
                        addr_taken=bool(SP.ADDR_BEFORE.search(before)), status='match'))
    return out


def typedef_mentions(root: Path, closure, tname: str, tag: str | None, owner_rel: str, owner_span):
    """Every mention of the typedef name (and `union Tag`) in the closure outside its own definition:
    {rel: [(start, end)]}, and its instances: field declarations [(rel, owner, field)], variables
    [(rel, name, scope)] (locals, parameters, file variables, pointers to it)."""
    mentions, fields, variables = {}, [], []
    word = re.compile(r'\b' + re.escape(tname) + r'\b' + (r'|\bunion\s+' + re.escape(tag) + r'\b' if tag else ''))
    for rel in sorted(closure):
        p = root / rel
        if not rel.endswith(('.c', '.h')) or not p.is_file():
            continue
        text = p.read_text(errors='replace')
        clean = SP.strip_comments_keep_len(text)
        for m in word.finditer(clean):
            if rel == owner_rel and owner_span[0] <= m.start() < owner_span[1]:
                continue
            mentions.setdefault(rel, []).append((m.start(), m.end()))
            rest = clean[m.end():m.end() + 200]
            decl = re.match(r'(\s*\**\s*)([A-Za-z_]\w*)\s*((?:\[[^\]]*\]\s*)*)(\s*[;,=)\[])', rest)
            if not decl or clean[max(0, m.start() - 1)] == '(' and decl[1].strip() == '*' and decl[2] == '':
                continue
            prev = clean[:m.start()].rstrip()
            name = decl[2]
            names = [name]
            if decl[4].strip() == ',':                   # `T a, b;` (not a parameter list)
                more = re.match(r'[^;(){}]*;', clean[m.end() + decl.end() - 1:])
                if more:
                    names += [re.match(r'\s*\**\s*([A-Za-z_]\w*)', x)[1] for x in more[0][:-1].split(',')
                              if re.match(r'\s*\**\s*([A-Za-z_]\w*)', x)]
            owner = SP._enclosing_owner(clean, m.start())
            if owner is not None and not decl[1].strip():
                fields += [(rel, owner, n) for n in names]
            elif owner is None:
                scope = enclosing_block(clean, m.start())
                if scope == (0, len(clean)) or prev.endswith(('(', ',')):
                    # a parameter: visible in the function body that follows
                    if prev.endswith(('(', ',')):
                        body = clean.find('{', m.end())
                        semi = clean.find(';', m.end())
                        if body >= 0 and (semi < 0 or body < semi):
                            scope = (body, _match_brace(clean, body))
                        else:
                            continue                        # a prototype's parameter
                    else:
                        scope = (0, len(clean))
                variables += [(rel, n, scope, m.start()) for n in names]
    return mentions, fields, variables


def closure_texts(root, rel, parents, needle):
    closure = SP.closure_of(root, rel, parents)
    texts = {}
    for path in sorted(closure):
        if path.endswith(('.c', '.h')) and (root / path).is_file():
            txt = (root / path).read_text(errors='replace')
            if path == rel or needle.search(txt):
                texts[path] = txt
    return closure, texts


def member_sites(texts, type_index, field, names, resolver):
    """{rel: [site]} of `base->field.m` accesses, the unresolved ones, and whole-field uses."""
    sites, unresolved, whole = {}, [], []
    for rel, txt in texts.items():
        saved = type_index.enter(rel, txt)
        try:
            m, u = SP.find_union_member_accesses(txt, field, tuple(names), resolver)
            sm, _ = SP.scalar_sites(txt, field, resolver)
        finally:
            type_index.leave(saved)
        clean = SP.strip_comments_keep_len(txt)
        for site in m:                  # a wrapper's leaf (`.m.v = x`): the store follows the leaf
            _, leaf_end = leaf_after(clean, site)
            if leaf_end != site['end'] and SP.LVALUE_AFTER.match(clean[leaf_end:leaf_end + 32]):
                site['is_lvalue'] = True
        if m:
            sites[rel] = m
        unresolved += [(rel, ST.line_of(txt, s['op_pos']), s['base']) for s in u]
        whole += [(rel, s['line']) for s in sm if s['member'] is None]
    return sites, unresolved, whole


def leaf_after(text: str, site: dict) -> tuple[str, int]:
    """The `.v` / `.x` leaf name spelled after `base->field.m`, and the end offset including it."""
    m = re.match(r'\s*\.\s*([A-Za-z_]\w*)', text[site['end']:])
    if m:
        return m[1], site['end'] + m.end()
    return '', site['end']


# --------------------------------------------------------------------------------------------- edits

def respell(text: str, sites: list[dict], repl) -> str:
    """Rewrite each site from the field's operator: repl(site, seg, leaf) -> (new text, consume_leaf).

    seg is `->field[i]` (operator, field and subscripts), leaf the name spelled after `.m` (or '')."""
    out, pos = [], 0
    for site in sorted(sites, key=lambda s: s['op_pos']):
        leaf, leaf_end = leaf_after(text, site)
        got = repl(site, text[site['op_pos']:site['dot_pos']], leaf)
        if got is None:
            raise ValueError(f'no spelling at line {ST.line_of(text, site["op_pos"])}')
        new, consume = got
        if site['op_pos'] < pos:
            raise ValueError('overlapping sites')
        out.append(text[pos:site['op_pos']])
        out.append(new)
        pos = leaf_end if consume else site['end']
    out.append(text[pos:])
    return ''.join(out)


def renamed(seg: str, field: str, name: str) -> str:
    """`->field[i]` with the field renamed."""
    m = re.match(r'(\s*(?:->|\.)\s*)' + re.escape(field) + r'\b', seg)
    return m[1] + name + seg[m.end():]


CENSUS_NOTE = re.compile(r'[ \t]*/\*\s*(?:read as [^*]*(?:\*(?!/)[^*]*)* by \d+[^*]*|overlapping accesses|accessed as both)\s*\*/')


def drop_census_comment(text: str, pos: int) -> str:
    m = CENSUS_NOTE.match(text, pos)
    if m:
        return text[:pos] + text[m.end():]
    return SP.drop_both_comment(text, pos)


def decl_line_indent(text: str, start: int) -> str:
    line_start = text.rfind('\n', 0, start) + 1
    return re.match(r'[ \t]*', text[line_start:])[0]


def union_size(members) -> int | None:
    sizes = [m['size'] for m in members]
    if any(s is None for s in sizes):
        return None
    aligns = [m.get('align') or 1 for m in members]
    size, align = max(sizes), max(aligns)
    return size + (-size) % align


def decl_of(ctype: str, name: str, dims=()) -> str:
    """`T name[d]`, a pointer star written against the name."""
    ctype = ' '.join(ctype.split())
    sep = '' if ctype.endswith('*') else ' '
    return f"{ctype}{sep}{name}{''.join(f'[{d}]' for d in dims)}"


def single_decl(loc: Loc, keep: dict, total: int, offset: int | None) -> tuple[str, dict] | None:
    """Declaration text for the field as member `keep` alone, and {leaf name: new field name}."""
    field = loc.field
    if not keep['wrapper']:
        if keep['size'] != total:
            return None
        dims = ''.join(f'[{d}]' for d in keep['dims'])
        if keep.get('fnptr'):
            return re.sub(r'\(\s*\*\s*' + re.escape(keep['name']) + r'\s*\)', f'(*{field})', keep['type']) + ';', {'': field}
        return decl_of(keep['type'], field, keep['dims']) + ';', {'': field}
    leaves = [l for l in keep['leaves'] if not l['pad']]
    if keep.get('named_type'):
        if keep['size'] != total:
            return None
        return f"{keep['named_type']} {field};", {}
    if len(leaves) > 1 and keep['size'] == total:
        raw = keep.get('raw', keep['text']).strip()
        body = re.match(r'^(.*\})\s*' + re.escape(keep['name']) + r'\s*$', raw, re.S)
        if body is None:
            return None
        # the member's own lines, re-indented one level up, keep their comments
        lines = body[1].split('\n')
        if len(lines) > 1:
            lines = [lines[0]] + [l[4:] if l.startswith('    ') else l for l in lines[1:]]
        return '\n'.join(lines) + f' {field};', {}
    if len(leaves) != 1:
        return None
    leaf = leaves[0]
    lo, hi = leaf['offset'], leaf['offset'] + leaf['size']
    if lo == 0 and hi == total:
        dims = ''.join(f'[{d}]' for d in leaf['dims'])
        return decl_of(leaf['type'], field, leaf['dims']) + ';', {leaf['name']: field}
    if offset is None:
        return None
    m = FIELD_HEX.match(field)
    name = f'unk_{offset + lo:02X}' if m else field
    parts = []
    if lo:
        parts.append(f'u8 pad_{offset:02X}[0x{lo:X}];')
    dims = ''.join(f'[{d}]' for d in leaf['dims'])
    parts.append(decl_of(leaf['type'], name, leaf['dims']) + ';')
    if hi < total:
        parts.append(f'u8 pad_{offset + hi:02X}[0x{total - hi:X}];')
    return ' '.join(parts), {leaf['name']: name}


# --------------------------------------------------------------------------------------------- trial

class Trial:
    def __init__(self, root, compiler, type_index, parents):
        self.root, self.compiler, self.type_index, self.parents = root, compiler, type_index, parents

    def units(self, closure):
        return SP.closure_units(self.root, closure)

    def check(self, texts, units):
        before = SP.baseline(self.compiler, units)
        live = [u for u in units if before.get(u) is not None]
        if not live:
            return None, ['no unit compiles alone']
        return live, SP.compile_with(self.root, self.compiler, texts, live, before)

    def offset(self, loc, units):
        # field_offset probes only the first compilable host. check still compares the entire closure.
        for u in units:
            if SP.baseline(self.compiler, [u]).get(u) is not None:
                return SP.field_offset(self.root, self.compiler, loc.rel, loc.owner, loc.names[0], [u])
        return None


def run_unused(trial: Trial, row: dict, loc: Loc) -> dict:
    root = trial.root
    if loc.local:
        return run_view_named(trial, row, loc)
    if loc.typedef:
        return run_unused_typedef(trial, row, loc)
    if len(loc.names) != 1:
        return dict(status='held', reason='multi_declarator')
    if any(m is None for m in loc.members):
        return dict(status='held', reason='member_not_parsed')
    field = loc.field
    names = [m['name'] for m in loc.members]
    needle = re.compile(r'(?:->|\.)\s*' + re.escape(field) + r'\b')
    closure, texts = closure_texts(root, loc.rel, trial.parents, needle)
    resolver = SP._make_resolver(trial.type_index, loc.owner)
    sites, unresolved, whole = member_sites(texts, trial.type_index, field, names, resolver)
    if unresolved:
        return dict(status='held', reason='unresolved_base', detail=f'{len(unresolved)} unresolved, first {unresolved[0][0]}:{unresolved[0][1]}')
    used = {s['member'] for ss in sites.values() for s in ss}
    unused = [m for m in loc.members if m['name'] not in used]
    units = trial.units(closure)
    if not unused:
        return dict(status='nothing', reason='every_member_used', used=sorted(used))
    total = union_size(loc.members)
    indent_text = loc.text
    if not used:
        if whole:
            return dict(status='held', reason='whole_field_use', detail=f'{whole[0][0]}:{whole[0][1]}')
        if total is None:
            return dict(status='held', reason='size_unknown')
        offset = trial.offset(loc, units)
        if offset is None:
            return dict(status='held', reason='offset_unknown')
        decl = f'u8 pad_{offset:02X}[0x{total:X}];'
        new = loc.text[:loc.start] + decl + loc.text[loc.end:]
        new = drop_census_comment(new, loc.start + len(decl))
        live, differ = trial.check({loc.rel: new}, units)
        if live is None or differ:
            return dict(status='held', reason='padding_differs' if live else 'no_unit_compiles', detail=str((differ or [])[:3]))
        return dict(status='retired', how='padding', texts={loc.rel: new}, units=len(live),
                    evidence=(f'No member of {field} is accessed in the {len(live)} units that include the declaration '
                              f'(members {", ".join(names)}): the union is padding; every unit compiles identical; '
                              'union retired.'))
    if len(used) == 1:
        keep = next(m for m in loc.members if m['name'] in used)
        if total is None:
            return dict(status='held', reason='size_unknown')
        offset = trial.offset(loc, units) if keep['wrapper'] else 0
        spelled = single_decl(loc, keep, total, offset)
        if spelled is None:
            return dict(status='held', reason='no_single_declaration', detail=keep['name'])
        decl, leafmap = spelled
        texts = {}

        def repl(site, seg, leaf):
            if not keep['wrapper'] or not leafmap:
                return renamed(seg, field, field), False
            new = leafmap.get(leaf)
            return None if new is None else (renamed(seg, field, new), True)
        try:
            for rel in sites:
                texts[rel] = respell((root / rel).read_text(errors='replace'), sites[rel], repl)
        except ValueError as exc:
            return dict(status='held', reason='no_spelling', detail=str(exc))
        base = texts.get(loc.rel, loc.text)
        start, end, _ = SP.find_inline_union_decl(base, loc.owner, field)
        new = base[:start] + decl + base[end:]
        new = drop_census_comment(new, start + len(decl))
        texts[loc.rel] = new
        live, differ = trial.check(texts, units)
        if live is None or differ:
            return dict(status='held', reason='single_member_differs' if live else 'no_unit_compiles',
                        detail=f'{keep["name"]}: {(differ or [])[:3]}')
        return dict(status='retired', how=f'member {keep["name"]}', texts=texts, units=len(live),
                    evidence=(f'Only member {keep["name"]} of {field} is accessed in the {len(live)} units that include '
                              f'the declaration (no access of {", ".join(m["name"] for m in unused)}): the field is '
                              f'declared as that member ({decl}); every unit compiles identical; union retired.'))
    # several used: drop the unused members, the union stays
    start = loc.text.index('{', loc.start)
    body_end = loc.text.rfind('}', start, loc.end)
    raw = loc.text[start + 1:body_end]
    kept_pieces = []
    for piece_raw, member in zip(split_raw(raw), loc.members):
        if member['name'] in used:
            kept_pieces.append(piece_raw)
    multiline = '\n' in raw
    if multiline:
        ind = re.match(r'\s*\n([ \t]*)', raw)
        ind = ind[1] if ind else '        '
        close_ind = decl_line_indent(loc.text, loc.start)
        body = '\n' + ''.join(f'{ind}{p.strip()};\n' for p in kept_pieces) + close_ind
    else:
        body = ' ' + ' '.join(f'{p.strip()};' for p in kept_pieces) + ' '
    new = loc.text[:start + 1] + body + loc.text[body_end:]
    new_size = union_size([m for m in loc.members if m['name'] in used])
    if total is None or new_size != total:
        return dict(status='held', reason='reduce_changes_size', detail=f'{total} -> {new_size}')
    live, differ = trial.check({loc.rel: new}, units)
    if live is None or differ:
        return dict(status='held', reason='reduce_differs' if live else 'no_unit_compiles', detail=str((differ or [])[:3]))
    return dict(status='reduced', how='drop unused members', texts={loc.rel: new}, units=len(live),
                evidence=(f'Members {", ".join(m["name"] for m in unused)} of {field} have no access in the {len(live)} '
                          f'units that include the declaration and were deleted (every unit compiles identical); '
                          f'{", ".join(sorted(used))} are each accessed, so the union stays: '
                          'same-object and creator/callback proof still required.'))


def split_raw(raw: str) -> list[str]:
    """Raw member declarations (comments kept) of a union body, split at top-level semicolons."""
    clean = SP.strip_comments_keep_len(raw)
    pieces, depth, last = [], 0, 0
    for i, ch in enumerate(clean):
        if ch in '{[(':
            depth += 1
        elif ch in '}])':
            depth -= 1
        elif ch == ';' and depth == 0:
            pieces.append(raw[last:i])
            last = i + 1
    return [p for p in pieces if p.strip()]


def run_unused_typedef(trial: Trial, row: dict, loc: Loc) -> dict:
    """A typedef union with unused members: delete them; one member left -> a struct of it."""
    root = trial.root
    if any(m is None for m in loc.members):
        return dict(status='held', reason='member_not_parsed')
    names = [m['name'] for m in loc.members]
    tname = loc.owner
    closure = SP.closure_of(root, loc.rel, trial.parents)
    units = trial.units(closure)
    used = set()
    for rel in sorted(closure):
        if not rel.endswith(('.c', '.h')) or not (root / rel).is_file():
            continue
        txt = SP.strip_comments_keep_len((root / rel).read_text(errors='replace'))
        for n in names:
            if re.search(r'(?:->|\.)\s*' + re.escape(n) + r'\b', txt):
                used.add(n)
    unused = [n for n in names if n not in used]
    if not unused:
        return dict(status='nothing', reason='every_member_name_used')
    if not used:
        return dict(status='held', reason='typedef_no_member_used')
    start = loc.text.index('{', loc.start)
    body_end = loc.text.rfind('}', start, loc.end)
    raw = loc.text[start + 1:body_end]
    kept = [p for p, m in zip(split_raw(raw), loc.members) if m['name'] in used]
    total = union_size(loc.members)
    new_size = union_size([m for m in loc.members if m['name'] in used])
    if total is None or new_size != total:
        return dict(status='held', reason='reduce_changes_size', detail=f'{total} -> {new_size}')
    if '\n' in raw:
        ind = re.match(r'\s*\n([ \t]*)', raw)
        ind = ind[1] if ind else '    '
        body = '\n' + ''.join(f'{ind}{p.strip()};\n' for p in kept)
    else:
        body = ' ' + ' '.join(f'{p.strip()};' for p in kept) + ' '
    head = loc.text[loc.start:start + 1]
    if len(kept) == 1:
        head = re.sub(r'\btypedef\s+union\b', 'typedef struct', head, count=1)
    new = loc.text[:loc.start] + head + body + loc.text[body_end:]
    if len(kept) == 1:
        # a tag spelled `union Tag` elsewhere in the file follows the definition
        tag = re.match(r'\s*typedef\s+struct\s+([A-Za-z_]\w*)', head)
        if tag:
            new = re.sub(r'\bunion\s+' + re.escape(tag[1]) + r'\b', 'struct ' + tag[1], new)
    live, differ = trial.check({loc.rel: new}, units)
    if live is None or differ:
        return dict(status='held', reason='reduce_differs' if live else 'no_unit_compiles', detail=str((differ or [])[:3]))
    if len(kept) == 1:
        return dict(status='retired', how='typedef struct', texts={loc.rel: new}, units=len(live),
                    evidence=(f'No member name {", ".join(unused)} of {tname} is accessed in the {len(live)} units that '
                              f'include it; the one member left ({used.pop()}) is the type as a struct of that member '
                              '(same size and layout); every unit compiles identical; union retired.'))
    return dict(status='reduced', how='drop unused members', texts={loc.rel: new}, units=len(live),
                evidence=(f'Members {", ".join(unused)} of {tname} have no access in the {len(live)} units that include '
                          f'it and were deleted (every unit compiles identical); {", ".join(sorted(used))} stay: '
                          'same-object and creator/callback proof still required.'))


# --------------------------------------------------------------------------------------------- ledger

def refresh_rows(root: Path, ledger_path: Path, updates: dict[str, dict]) -> int:
    """Write the tool's verdicts into ledger/unions.jsonl: retired rows keep their old census fields; rows
    still in the source take members, kind, uses and line from a fresh census of their file."""
    if not updates:
        return 0
    current = ({r['id']: r for r in UC.census(root)}
               if any(v['status'] != 'retired' for v in updates.values()) else {})
    lines = [json.loads(l) for l in ledger_path.read_text().splitlines() if l.strip()]
    changed = 0
    for row in lines:
        upd = updates.get(row['id'])
        if upd is None:
            continue
        changed += 1
        prior = row.get('evidence', '')
        if upd.get('how') == 'definition_gone':
            prior = without_hold(prior)       # a hold's own verdict ends with the record; reviewed text stays
        if upd['status'] == 'retired':
            row['status'] = 'retired'
            row.pop('hold_reason', None)
            row['retired_to_cast'] = list(upd.get('casts', []))
        else:
            if row['status'] == 'retired':      # reopened: the union is back in the source
                row['retired_to_cast'] = []
                prior = reopened_prior(prior)
            cur = current.get(row['id'])
            if cur is not None:
                for key in ('members', 'kind', 'uses', 'line', 'example_sites', 'count_basis'):
                    row[key] = cur[key]
            row['status'] = 'unproven'
            if upd['status'] == 'held':
                row['hold_reason'] = upd['reason']
            else:
                row.pop('hold_reason', None)
        row['evidence'] = with_prior(upd['evidence'], prior)
    ledger_path.write_text(''.join(json.dumps(r, sort_keys=True) + '\n' for r in lines))
    return changed


GONE_EVIDENCE = 'The record definition has no remaining references.'
SOURCE_SUFFIXES = ('.c', '.h', '.inc')


INCLUDE_LINE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*([<"])([^>"\n]+)[>"]', re.M)


def include_closure(root: Path, rel: str) -> list[str]:
    """The file and every file it includes, transitively (quoted names from its own folder first, then include/);
    names that resolve to no file of the tree are left out."""
    seen, todo = [], [rel]
    while todo:
        cur = todo.pop()
        if cur in seen or not (root / cur).is_file():
            continue
        seen.append(cur)
        for kind, name in INCLUDE_LINE.findall((root / cur).read_text(errors='replace')):
            here = Path(cur).parent.as_posix()
            for cand in ([os.path.normpath(os.path.join(here, name))] if kind == '"' else []) + \
                    [os.path.normpath(os.path.join('include', name))]:
                if (root / cand).is_file():
                    todo.append(cand)
                    break
    return seen


def name_definitions(text: str, name: str):
    """Offsets of the definitions of `name` in a C text (comments ignored): `struct|union name {`, the closing
    `} name;` of a typedef'd or declared aggregate, or a typedef alias `typedef ... name;`."""
    clean = SP.strip_comments_keep_len(text)
    n = re.escape(name)
    for rx in (r'\b(?:struct|union)\s+' + n + r'\s*\{', r'\}\s*' + n + r'\s*[;,\[]',
               r'\btypedef\b[^;{}]*\b' + n + r'\s*;'):
        for m in re.finditer(rx, clean):
            yield m.start()


def definition_gone(root: Path, row: dict, live: set[str]) -> tuple[bool, str]:
    """(True, '') when a union row's definition is gone for its file: the census no longer finds the union (its id
    is not live), and neither the row's file nor any file it includes (transitively) defines the record or union
    type that held it (the row's owner).  A different record of the same name defined where the row's file does not
    reach it (another image's, another file's private type) does not keep the row.  Otherwise (False, why): empty
    when the union is still defined but the trial cannot locate it."""
    if row['id'] in live:
        return False, ''
    name = row['owner']
    for rel in include_closure(root, row['file']):
        text = (root / rel).read_text(errors='replace')
        if name not in text:
            continue
        for offset in name_definitions(text, name):
            line = text.count('\n', 0, offset) + 1
            return False, f'the union is gone but {rel}:{line} defines {name}, which {row["file"]} reaches'
    return True, ''


def without_hold(evidence: str) -> str:
    """Evidence without a hold's own verdict (`Held (...)`); the earlier reviewed evidence it carried stays."""
    evidence = (evidence or '').strip()
    if not evidence.startswith('Held ('):
        return evidence
    _, sep, tail = evidence.partition(' Earlier evidence: ')
    return tail.strip() if sep else ''


def reopened_prior(evidence: str) -> str:
    """The evidence a reopened row keeps: a retirement's own verdict goes (the union is back), the earlier
    reviewed evidence it carried stays."""
    evidence = (evidence or '').strip()
    if not evidence.startswith('Retired'):
        return evidence
    _, sep, tail = evidence.partition(' Earlier evidence: ')
    return tail.strip() if sep else ''


# Evidence the census and union_verify write themselves: replaced, not kept.
STANDARD_EVIDENCE = (
    'Spelled access to every member; same-object and creator/callback proof still required.',
    'Lexical use counts only; creator and same-object proof pending.',
    'No spelled member access found for',
)


def with_prior(new: str, prior: str) -> str:
    """The tool's verdict, followed by earlier reviewed evidence of the row (a review note, a byte trial or a
    UNION: text) so a hold never erases it; the census's own boilerplate is not kept."""
    prior = (prior or '').strip()
    if not prior or prior.startswith(STANDARD_EVIDENCE[2]) or prior in new:
        return new
    for std in STANDARD_EVIDENCE[:2]:
        if prior.startswith(std):
            prior = prior[len(std):].strip()
    if not prior or prior in new or (new.startswith('Held (') and prior.startswith('Held (')):
        return new
    return f'{new} Earlier evidence: {prior}'


HOLD_TEXT = {
    'claimed': 'the file is under another open change, not trialled',
    'bytes_need_both_views': 'every one-view spelling tried compiles differently',
    'no_single_view_spelling': 'no member can spell every access of the others without a cast',
    'unresolved_base': 'an access whose base type the trial cannot resolve',
    'whole_field_use': 'the field is also used as a whole (address, copy or size)',
    'multi_declarator': 'one union declares several fields',
    'member_not_parsed': 'a member the trial cannot lay out',
    'size_unknown': 'a member of a size the trial cannot compute',
    'offset_unknown': 'the field offset cannot be read from a compile',
    'no_unit_compiles': 'no unit that includes the declaration compiles alone',
    'reduce_changes_size': 'deleting the unused members would change the size',
}


def hold_evidence(res: dict) -> str:
    why = HOLD_TEXT.get(res['reason'], res['reason'].replace('_', ' '))
    detail = res.get('detail', '')
    return (f'Held ({res["reason"]}): {why}' + (f' ({detail})' if detail else '') +
            '; same-object and creator/callback proof still required.')


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--root', type=Path, default=TOOLS.parent)
    ap.add_argument('--id', dest='ids', nargs='*', default=[])
    ap.add_argument('--ids-file', type=Path)
    ap.add_argument('--status', nargs='*', default=[], help='select ledger rows by status')
    ap.add_argument('--kind', nargs='*', default=[], help='select ledger rows by kind (with --status)')
    ap.add_argument('--skip', nargs='*', default=[])
    ap.add_argument('--skip-file', nargs='*', default=[], help='leave unions declared in these files alone')
    ap.add_argument('--prior-ledger', type=Path, help='with --mode restore: the ledger to take earlier evidence from')
    ap.add_argument('--into', help="with --mode fold: the shared type, e.g. include/shared/entity.h::Fixed1616")
    ap.add_argument('--mode', choices=('unused', 'view', 'scalar', 'fold', 'ptr_int', 'hold', 'restore', 'cover', 'prove',
                                       'amend', 'restate', 'recite'),
                    default='unused',
                    help='hold: record --hold-reason/--hold-detail on the rows without a trial (e.g. claimed)')
    ap.add_argument('--hold-reason', default='claimed')
    ap.add_argument('--hold-detail', default='')
    ap.add_argument('--reopen', action='store_true',
                    help='with --mode hold: a retired row whose union is back in the source (a reverted '
                         'retirement) is held again; its retired_to_cast is cleared')
    write = ap.add_mutually_exclusive_group()
    write.add_argument('--apply', action='store_true')
    write.add_argument('--dry-run', action='store_true', help='do not retain edits (default)')
    ap.add_argument('--reviews', type=Path, help='with --mode prove: reviewed definitions and source witnesses')
    ap.add_argument('--zero-stores', action='store_true', help='with --mode fold: allow sign-neutral zero stores')
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--report', type=Path)
    ap.add_argument('--value-cast', action='store_true',
                    help='with --mode view: a read of an unsigned low part of an integer word may be spelled as a '
                         '(u8)/(u16) value cast of the word (the casts are listed on the retired row)')
    ap.add_argument('--notes', type=Path,
                    help='with --mode cover: TSV id, shared members the copy uses, 16.16 evidence (sites)')
    ap.add_argument('--proof', help='with --mode prove: the UNION: text written at the definition')
    ap.add_argument('--note', help='with --mode amend: an additional sentence, or with --mode restate: '
                    'replacement evidence for a retired union row')
    ap.add_argument('--casts', nargs='*', default=[],
                    help='with --mode amend: the retired_to_cast sites that remain (none: no cast left)')
    ap.add_argument('--since', help='with --mode recite: the revision where the row\'s cited casts last held '
                    '(the batch start)')
    ap.add_argument('--resolve-objects', action='store_true',
                    help='also resolve record objects declared extern and #define NAME ((T *)address) bases')
    args = ap.parse_args(argv)
    import signal

    def _term(signum, frame):                   # unwind the trial's edits (ST.Edits restores on exit)
        raise SystemExit(128 + signum)
    signal.signal(signal.SIGTERM, _term)
    ST.TypeIndex.RESOLVE_OBJECTS = args.resolve_objects
    global VALUE_CAST
    VALUE_CAST = args.value_cast

    root = args.root.resolve()
    ledger_path = root / 'ledger/unions.jsonl'
    rows = [json.loads(l) for l in ledger_path.read_text().splitlines() if l.strip()]
    by_id = {r['id']: r for r in rows}
    ids = list(args.ids)
    if args.ids_file:
        ids += [l.split('\t')[0].strip() for l in args.ids_file.read_text().splitlines()
                if l.strip() and not l.startswith('#')]
    if args.status:
        ids += [r['id'] for r in rows if r['status'] in args.status and (not args.kind or r['kind'] in args.kind)]
    if args.zero_stores and args.mode != 'fold':
        ap.error('--zero-stores requires --mode fold')
    if args.reviews:
        if args.mode != 'prove' or args.proof or args.skip or args.skip_file:
            ap.error('--reviews needs --mode prove without --proof or skip options')
        return reviewed_proofs(root, ledger_path, rows, ids, args)
    if not ids:
        ap.error('no rows selected')

    if args.mode == 'restore':                  # put back earlier evidence a hold replaced (ledger only)
        prior = {json.loads(l)['id']: json.loads(l) for l in args.prior_ledger.read_text().splitlines() if l.strip()}
        wanted, n = set(ids), 0
        for row in rows:
            if row['id'] in wanted and row['id'] in prior:
                merged = with_prior(row['evidence'], prior[row['id']].get('evidence', ''))
                if merged != row['evidence']:
                    row['evidence'], n = merged, n + 1
                    print(f'restored\t{row["id"]}', flush=True)
        if args.apply:
            ledger_path.write_text(''.join(json.dumps(r, sort_keys=True) + '\n' for r in rows))
        print(f'SUMMARY: restored={n}', flush=True)
        return 0
    if args.mode in ('cover', 'prove', 'amend', 'restate'):   # ledger text of rows already decided (no trial)
        return ledger_text(root, ledger_path, rows, ids, args)
    if args.mode == 'recite':
        if not args.since:
            ap.error('--mode recite needs --since REV')
        return recite(root, ledger_path, rows, ids, args)
    from layout_dependencies import include_parents
    parents = include_parents(root)
    type_index = SP.AliasTypeIndex(root, parents)
    named = NamedTypes(root)
    trial = Trial(root, SP.Compiler(root, jobs=args.jobs), type_index, parents) if args.mode != 'hold' else None
    if args.mode == 'fold':
        shared = SharedType(root, args.into, named)
        visible = SP.closure_of(root, shared.rel, parents)
        retired_inside = {}
        for r in rows:
            if r['status'] == 'retired' and r.get('retired_to_cast') and r['path'] != r['owner']:
                retired_inside.setdefault(r['file'], []).append(r)
    runner = {'unused': run_unused, 'view': run_view, 'scalar': run_scalar, 'ptr_int': run_ptr_int,
              'fold': lambda trial, row, loc: run_fold(trial, row, loc, shared, visible, retired_inside,
                                                         zero_stores=args.zero_stores),
              'hold': lambda trial, row, loc: dict(status='held', reason=args.hold_reason,
                                                   detail=args.hold_detail)}[args.mode]

    live_cache = []

    def live_ids():
        if not live_cache:
            live_cache.append({r['id'] for r in UC.census(root)})
        return live_cache[0]

    results, updates = [], {}
    for uid in ids:
        row = by_id.get(uid)
        if uid in args.skip or row is None or row['file'] in args.skip_file:
            res = dict(status='skipped', reason='skipped' if row else 'not_in_ledger')
        elif row['status'] == 'retired' and not (args.reopen and args.mode == 'hold' and uid in live_ids()):
            res = dict(status='skipped', reason='already_retired')
        else:
            loc = Loc(root, row, by_id, named) if (root / row['file']).is_file() else None
            if loc is None or not loc.found:
                gone, why = definition_gone(root, row, live_ids())
                res = (dict(status='retired', how='definition_gone', evidence=GONE_EVIDENCE, casts=[]) if gone
                       else dict(status='held', reason='decl_not_found', detail=why))
            else:
                try:
                    res = runner(trial, row, loc)
                except (ValueError, KeyError, IndexError) as exc:
                    res = dict(status='held', reason='tool_error', detail=str(exc)[:200])
        res['id'] = uid
        if res['status'] == 'held':
            res['evidence'] = hold_evidence(res)
        results.append(res)
        if args.apply and res.get('texts'):
            for rel, txt in res['texts'].items():
                (root / rel).write_text(txt)
                if rel.endswith('.h'):
                    type_index.add(txt, (root / rel).as_posix())
        if res['status'] in ('retired', 'reduced') or (res['status'] == 'held' and
                                                       args.mode != 'scalar' and not args.zero_stores):
            updates[uid] = res
        print(f"{res['status']}\t{uid}\t{res.get('how', res.get('reason', ''))}\t{res.get('detail', '')}".rstrip(),
              flush=True)
    if args.apply:
        n = refresh_rows(root, ledger_path, updates)
        print(f'ledger rows updated: {n}', flush=True)
    if args.report:
        args.report.parent.mkdir(parents=True, exist_ok=True)
        with args.report.open('w', newline='') as fh:
            w = csv.writer(fh, delimiter='\t', lineterminator='\n')
            w.writerow(['id', 'status', 'how_or_reason', 'units', 'detail', 'evidence'])
            for r in results:
                w.writerow([r['id'], r['status'], r.get('how', r.get('reason', '')), r.get('units', ''),
                            r.get('detail', ''), r.get('evidence', '')])
    counts = {}
    for r in results:
        counts[r['status']] = counts.get(r['status'], 0) + 1
    print('SUMMARY: ' + ' '.join(f'{k}={v}' for k, v in sorted(counts.items())), flush=True)
    return 0


def leaf_table(member: dict) -> dict[str, dict]:
    """{leaf name ('' for a plain member): leaf} of a parsed member (pad leaves left out)."""
    if not member['wrapper']:
        return {'': member}
    return {l['name']: l for l in member['leaves'] if not l['pad']}


def canon_of(ctype: str) -> str:
    t = ' '.join(ctype.replace('volatile', '').split())
    return ST.CANON.get(t, t)


def is_pointer(leaf: dict) -> bool:
    return '*' in leaf['type'] or bool(leaf.get('fnptr'))


def kind_clash(kl: dict, ml: dict) -> str | None:
    """Why one leaf cannot spell the other without a conversion: a pointer and an integer, or two pointers
    to different types (a `void *` view too: its readers rely on the implicit conversion; arrays never match)."""
    if kl['dims'] != ml['dims']:
        return 'an array of another shape'
    kp, mp = is_pointer(kl), is_pointer(ml)
    if kp != mp:
        return 'a pointer where the declaration is an integer' if mp else 'an integer where the declaration is a pointer'
    if kp:
        kt, mt = ' '.join(kl['type'].split()), ' '.join(ml['type'].split())
        if kt != mt or kl.get('fnptr') != ml.get('fnptr'):
            # a void * view read where a typed pointer is expected converts implicitly; spelled as the
            # typed member it becomes an incompatible-pointer conversion (host lint), so it refuses too
            return f'a {mt} where the declaration is a {kt}'
    return None


def view_decl(loc: Loc, keep: dict, total: int, offset: int | None) -> tuple[str, dict] | None:
    """The field declared as member `keep` alone: one scalar (padding around it when narrower), or the
    member's own struct of fields when it has several; returns (text, {leaf: spelled path})."""
    leaves = leaf_table(keep)
    if len(leaves) == 1:
        got = single_decl(loc, keep, total, offset)
        if got is None and not keep['wrapper'] and keep['size'] and keep['size'] < total and offset is not None:
            dims = ''.join(f'[{d}]' for d in keep['dims'])
            got = (f"{keep['type']} {loc.field}{dims}; u8 pad_{offset + keep['size']:02X}[0x{total - keep['size']:X}];",
                   {'': loc.field})
        return got
    if keep['size'] != total:
        return None
    if keep.get('named_type'):
        return f"{keep['named_type']} {loc.field};", {name: f'{loc.field}.{name}' for name in leaves}
    inner = re.match(r'^struct\s*(?:[A-Za-z_]\w*\s*)?\{(.*)\}\s*[A-Za-z_]\w*\s*$', keep['text'], re.S)
    if inner is None:
        return None
    body = ' '.join(inner[1].split())
    return f'struct {{ {body} }} {loc.field};', {name: f'{loc.field}.{name}' for name in leaves}


def run_scalar(trial: Trial, row: dict, loc: Loc) -> dict:
    """Try both full-width signs on a scalar union with low-part reads.

    Each converted read has its own original type. A conversion at a smaller
    width is a low-part access only on this little-endian target. Search by
    increasing cast count per source, then check the combined include closure.
    No sign inference from load counts, no cast on a store or an address.
    """
    from itertools import combinations

    if loc.local or loc.typedef or len(loc.names) != 1 or not loc.members or any(
            not m or m['wrapper'] or m['dims'] or m['type'] not in ST.CANON for m in loc.members):
        return dict(status='held', reason='not_scalar_members')
    total = union_size(loc.members)
    if total not in (1, 2, 4):
        return dict(status='held', reason='size_unknown')
    field = loc.field
    if not re.fullmatch(r'\s*' + re.escape(field) + r'\s*;', loc.text[loc.text.rfind('}', loc.start, loc.end) + 1:loc.end]):
        return dict(status='held', reason='not_scalar_field')
    kinds = {m['name']: ST.CANON[m['type']] for m in loc.members}
    full = {kinds[m['name']] for m in loc.members if m['size'] == total}
    needle = re.compile(r'(?:->|\.)\s*' + re.escape(field) + r'\b')
    closure, texts = closure_texts(trial.root, loc.rel, trial.parents, needle)
    resolver = SP._make_resolver(trial.type_index, loc.owner)
    sites, unresolved, whole = member_sites(texts, trial.type_index, field, kinds, resolver)
    if unresolved or whole or not sites:
        reason = 'unresolved_base' if unresolved else 'whole_field_use' if whole else 'no_member_access'
        return dict(status='held', reason=reason)
    if any(not rel.endswith('.c') or rel == loc.rel for rel in sites):
        return dict(status='held', reason='non_independent_sites')
    reads = {}
    for rel, ss in sites.items():
        clean = SP.strip_comments_keep_len(texts[rel])
        reads[rel] = []
        for i, s in enumerate(ss):
            before, after = clean[:s['start']].rstrip(), clean[s['end']:].lstrip()
            where = f"{rel}:{ST.line_of(clean, s['start'])}"
            # Refuse grouped lvalues such as &(x.f.m) and (x.f.m)++ as well.
            while before.endswith('(') and after.startswith(')'):
                before, after = before[:-1].rstrip(), after[1:].lstrip()
            if s['addr_taken'] or before.endswith('&') or re.search(r'\bsizeof$', before):
                return dict(status='held', reason='address_or_size', detail=where)
            if s['is_lvalue'] or ST.WRITE_AFTER.match(after) or before.endswith(('++', '--')):
                if kinds[s['member']] not in full or not re.match(r'=(?!=)', after):
                    return dict(status='held', reason='partial_or_compound_store', detail=where)
            else:
                reads[rel].append(i)
    if not any(kinds[s['member']] in full for ss in sites.values() for s in ss):
        return dict(status='held', reason='no_full_access')
    units = trial.units(closure)
    if not set(sites).issubset(units):
        return dict(status='held', reason='missing_consumer')
    before = SP.baseline(trial.compiler, sorted(sites))
    if any(v is None for v in before.values()):
        return dict(status='held', reason='baseline_compile_error')

    def candidate(dtype):
        decl = f'{dtype} {field};'
        changed = loc.text[:loc.start] + decl + loc.text[loc.end:]
        out = {loc.rel: drop_census_comment(changed, loc.start + len(decl))}
        casts = []
        for rel, ss in sorted(sites.items()):
            optional = [i for i in reads[rel] if kinds[ss[i]['member']] != dtype]
            # A refusal keeps the search exact even on unusually large inputs.
            if len(optional) > 6:
                return dict(ok=False, reason='search_limit')
            for size in range(len(optional) + 1):
                for selected in combinations(optional, size):
                    keep = {ss[i]['start'] for i in selected}

                    def replace(site, seg, leaf, text):
                        if site['start'] in keep:
                            return f"({kinds[site['member']]}){site['base']}{seg}", False, True
                        return seg, False, False

                    body = respell_view(texts[rel], ss, replace)
                    if not SP.compile_with(trial.root, trial.compiler, {loc.rel: out[loc.rel], rel: body},
                                           [rel], before):
                        out[rel] = body
                        for i in selected:
                            at = ST.line_of(texts[rel], ss[i]['start'])
                            casts.append(f"{rel}:{at} ({kinds[ss[i]['member']]}) value cast of {field}")
                        break
                if rel in out:
                    break
            else:
                return dict(ok=False, reason=rel)
        return dict(ok=True, decl_type=dtype, texts=out, casts=len(casts), citations=casts)

    signed, unsigned = SP.WIDTH_TYPES[next(iter(full))]
    a, b = candidate(signed), candidate(unsigned)
    if any(r.get('reason') == 'search_limit' for r in (a, b)):
        return dict(status='held', reason='search_limit')
    counts = ', '.join(f"{t} {r.get('casts', 'differs')}" for t, r in ((signed, a), (unsigned, b)))
    if not a['ok'] and not b['ok']:
        return dict(status='held', reason='bytes_need_both_views', detail=f"{counts}: {a['reason']}, {b['reason']}")
    # A sole original full-width type breaks an equal-cost tie without a sign change.
    decision = dict(sign=next(iter(full))) if len(full) == 1 else None
    win, _, how = SP.pick(a, b, decision)
    if not win:
        return dict(status='held', reason=how, detail=counts)
    live, differ = trial.check(win['texts'], units)
    if differ or not live or len(live) != len(units):
        return dict(status='held', reason='closure_differs', detail=str(differ[:3]))
    t = win['decl_type']
    tie = ' Retained the original full-width sign on a tie.' if how == 'decision' else ''
    return dict(status='retired', how=f'scalar {t}', texts=win['texts'], units=len(live), casts=win['citations'],
                detail=counts, evidence=f'Opposite-sign trial of {field} with low-part reads. '
                f'Casts needed by declaration ({counts}).{tie} Chose {t} with {win["casts"]} value casts. '
                f'All {len(live)} including units compile identically.')


def run_view(trial: Trial, row: dict, loc: Loc) -> dict:
    """Each member in turn as the one declared type (module docstring, step 3)."""
    root = trial.root
    if loc.typedef or loc.local:
        return run_view_named(trial, row, loc)
    if len(loc.names) != 1:
        return dict(status='held', reason='multi_declarator')
    if any(m is None or m['leaves'] is None for m in loc.members):
        return dict(status='held', reason='member_not_parsed')
    field = loc.field
    names = [m['name'] for m in loc.members]
    needle = re.compile(r'(?:->|\.)\s*' + re.escape(field) + r'\b')
    closure, texts = closure_texts(root, loc.rel, trial.parents, needle)
    resolver = SP._make_resolver(trial.type_index, loc.owner)
    sites, unresolved, whole = member_sites(texts, trial.type_index, field, names, resolver)
    if unresolved:
        return dict(status='held', reason='unresolved_base',
                    detail=f'{len(unresolved)} unresolved, first {unresolved[0][0]}:{unresolved[0][1]}')
    total = union_size(loc.members)
    if total is None:
        return dict(status='held', reason='size_unknown')
    units = trial.units(closure)
    by_name = {m['name']: m for m in loc.members}
    used = {s['member'] for ss in sites.values() for s in ss}
    # whole-word members first, then the others in declaration order
    order = sorted((m for m in loc.members if m['name'] in used),
                   key=lambda m: (not (not m['wrapper'] and m['size'] == total), names.index(m['name'])))
    if len(order) < 2:
        return run_unused(trial, row, loc)          # a member nobody spells: the unused trial decides
    shifted = {}
    for rel, txt in texts.items():
        for m in re.finditer(r'(?:->|\.)\s*' + re.escape(field) + r'\b(?:\s*\.\s*[A-Za-z_]\w*)*\s*(?:>>|&(?!&))\s*(?:0x[0-9A-Fa-f]+|\d+)\b', SP.strip_comments_keep_len(txt)):
            shifted[rel] = shifted.get(rel, 0) + 1
    offset = None
    tried = []
    for keep in order:
        kleaves = leaf_table(keep)
        casts = []
        if any(l['offset'] for l in kleaves.values()) or keep['size'] < total or len(kleaves) > 1 and keep['size'] == total:
            if offset is None:
                offset = trial.offset(loc, units)
        decl = view_decl(loc, keep, total, offset)
        if decl is None:
            tried.append(f'{keep["name"]}: no single declaration')
            continue
        decl_text, kpath = decl
        whole_scalar = not keep['wrapper'] and keep['size'] == total
        refusal, shifts = [], []

        def repl(site, seg, leaf, text, keep=keep, kleaves=kleaves, kpath=kpath, whole_scalar=whole_scalar,
                 refusal=refusal, shifts=shifts, casts=casts):
            mem = by_name[site['member']]
            mleaves = leaf_table(mem)
            lname = leaf if mem['wrapper'] else ''
            ml = mleaves.get(lname)
            if ml is None:
                refusal.append('a whole wrapper access')
                return None
            consume = mem['wrapper']
            for kname, kl in kleaves.items():
                if kl['offset'] == ml['offset'] and kl['size'] == ml['size']:
                    clash = kind_clash(kl, ml)
                    if clash:
                        line = ST.line_of(text, site['op_pos'])
                        refusal.append(f'{mem["name"]}{"." + lname if lname else ""} is {clash}, line {line}')
                        return None
                    path = kpath[kname]
                    return renamed(seg, field, path), consume, False
            reads = not site['is_lvalue'] and not site['addr_taken']
            cast = value_cast_of(keep, ml, total) if whole_scalar and reads else None
            if cast:
                casts.append(f'{site["rel"]}:{ST.line_of(text, site["op_pos"])} ({cast}) value cast of {field}')
                return f'({cast}) {site["base"]}{renamed(seg, field, field)}', consume, True
            if (whole_scalar and ml['offset'] + ml['size'] == total and ml['offset'] and reads
                    and sum(shifted.values())):
                shifts.append(1)
                return f'({site["base"]}{renamed(seg, field, field)} >> {8 * ml["offset"]})', consume, True
            if (whole_scalar and ml['offset'] == 0 and ml['size'] < total and reads and sum(shifted.values())
                    and canon_of(ml['type']).startswith('u')):
                shifts.append(1)
                mask = (1 << (8 * ml['size'])) - 1
                return f'({site["base"]}{renamed(seg, field, field)} & 0x{mask:X})', consume, True
            line = ST.line_of(text, site['op_pos'])
            kind = 'store' if site['is_lvalue'] else 'address' if site['addr_taken'] else 'read'
            refusal.append(f'{mem["name"]}.{lname or mem["name"]} {kind} at +{ml["offset"]} width {ml["size"]}, line {line}')
            return None
        out = {}
        failed = None
        for rel in sites:
            txt = (root / rel).read_text(errors='replace')
            for site in sites[rel]:
                site['rel'] = rel
            try:
                out[rel] = respell_view(txt, sites[rel], repl)
            except ValueError:
                failed = f'{rel}: {refusal[-1] if refusal else "no spelling"}'
                break
        if failed:
            tried.append(f'{keep["name"]}: no plain spelling ({failed})')
            continue
        base = out.get(loc.rel, loc.text)
        start, end, _ = SP.find_inline_union_decl(base, loc.owner, field)
        new = base[:start] + decl_text + base[end:]
        out[loc.rel] = drop_census_comment(new, start + len(decl_text))
        live, differ = trial.check(out, units)
        if live is None:
            return dict(status='held', reason='no_unit_compiles')
        if not differ:
            return dict(status='retired', how=f'one view {keep["name"]}' + (' + value casts' if casts else ''),
                        texts=out, units=len(live), casts=casts,
                        evidence=(f'One-view compile trial: {field} declared as member {keep["name"]} alone '
                                  f'({decl_text}), the other members\' accesses spelled as the same bytes of it'
                                  + (f' ({len(shifts)} read(s) of part of the word as a shift or mask of it, as '
                                     'the source already writes elsewhere)' if shifts else '') +
                                  (f'; {len(casts)} read(s) of its low part as a value cast of the word '
                                   f'(retired_to_cast lists them)' if casts else '; no cast added') +
                                  f'; all {len(live)} units that include the declaration compile '
                                  'identical; union retired.'))
        tried.append(f'{keep["name"]}: compiles, {len(differ)} unit(s) differ, first {differ[0]}')
    compiled = [t for t in tried if 'differ' in t]
    reason = 'bytes_need_both_views' if compiled else 'no_single_view_spelling'
    return dict(status='held', reason=reason, detail='; '.join(tried)[:900])


def respell_view(text: str, sites: list[dict], repl) -> str:
    """Like respell, but repl(site, seg, leaf, text) -> (new, consume_leaf, from_base)."""
    out, pos = [], 0
    for site in sorted(sites, key=lambda s: s['op_pos']):
        leaf, leaf_end = leaf_after(text, site)
        got = repl(site, text[site['op_pos']:site['dot_pos']], leaf, text)
        if got is None:
            raise ValueError('no spelling')
        new, consume, from_base = got
        cut = site['start'] if from_base else site['op_pos']
        if cut < pos:
            raise ValueError('overlapping sites')
        out.append(text[pos:cut])
        out.append(new)
        pos = leaf_end if consume else site['end']
    out.append(text[pos:])
    return ''.join(out)


VALUE_CAST = False


def value_cast_of(keep: dict, ml: dict, total: int) -> str | None:
    """With --value-cast: the cast that reads an unsigned low part `ml` of the integer word `keep`
    (`(u16) p->f` for the low halfword), else None."""
    if not VALUE_CAST or keep['wrapper'] or keep['size'] != total or ml['offset'] or ml['size'] >= total:
        return None
    if '*' in keep['type'] or not canon_of(ml['type']).startswith('u') or canon_of(keep['type']).startswith('u'):
        return None
    return {1: 'u8', 2: 'u16'}.get(ml['size'])


# --------------------------------------------------------------------------------------------- recite

import subprocess  # noqa: E402

sys.path.insert(0, str(TOOLS / 'lint'))
import ledger_integrity as LI  # noqa: E402

RECITE_HELD = ('field', 'alias', 'named', 'typedef')     # the row's field is on the cited line at REV


class RecordChains:
    """clang record layouts of a C file as {record: {member chain: (offset, type)}}: nested members by their
    path from the record (anonymous members are transparent), offsets from the record's start."""

    LINE = re.compile(r'^\s*(\d+)(?::\d+-\d+)? \| (\s*)(.*)$')

    def __init__(self, root: Path):
        self.root, self.cache = root, {}
        self.clang = os.environ.get('LEDGER_INTEGRITY_CLANG', 'clang')

    def get(self, rel: str) -> dict:
        if rel not in self.cache:
            result = subprocess.run([self.clang, *LI.Layouts.ARGS, '-I', 'include', '-Xclang',
                                     '-fdump-record-layouts-complete', rel], cwd=self.root, capture_output=True)
            self.cache[rel] = self.parse(result.stdout.decode(errors='replace'))
        return self.cache[rel]

    @classmethod
    def parse(cls, text: str) -> dict:
        out = {}
        for block in text.split('*** Dumping AST Record Layout')[1:]:
            lines = [cls.LINE.match(l) for l in block.splitlines()]
            lines = [m for m in lines if m]
            if not lines:
                continue
            record = lines[0].group(3).split()[-1]
            if not re.fullmatch(r'[A-Za-z_]\w*', record) or record in out:
                continue
            chains, stack = {}, []
            for m in lines[1:]:
                body = m.group(3).strip()
                level = len(m.group(2)) // 2
                if ' ' not in body or level < 1:
                    continue
                kind, name = body.rsplit(' ', 1)
                stack = stack[:level - 1] + [name if re.fullmatch(r'[A-Za-z_]\w*', name) else None]
                chain = tuple(n for n in stack if n)
                chains.setdefault(chain, (int(m.group(1)), kind))
            out[record] = chains
        return out


def leaf_size(kind: str) -> int | None:
    t = ' '.join(kind.replace('volatile', '').replace('const', '').split())
    return 4 if '*' in t else SCALAR_SIZE.get(t)


def carry_line(old: list, new: list, n: int, token: str, obj: str) -> tuple[int | None, str]:
    """(line now, '') for REV line n through the REV-to-now diff: an unchanged line keeps its place; a changed
    line takes the same position among its hunk's lines that cast `obj`, when the hunk holds as many before and
    now, else (a line-for-line hunk) the same line of the hunk.  (None, why) otherwise."""
    for tag, i1, i2, j1, j2 in LI.git_opcodes(old, new):
        if not i1 <= n - 1 < i2:
            continue
        if tag == 'equal':
            return j1 + (n - 1 - i1) + 1, ''
        before = [k for k in range(i1, i2) if obj in LI.line_objects(old, k + 1, token)]
        after = [k for k in range(j1, j2) if obj in LI.line_objects(new, k + 1, token)]
        if after and len(before) == len(after):
            return after[before.index(n - 1)] + 1, ''
        if i2 - i1 == j2 - j1:
            return j1 + (n - 1 - i1) + 1, ''
        if not any(token in LI.squash(new[k]) for k in range(j1, j2)):
            return None, 'cast_gone'
        return None, (f'ambiguous: its changed lines cast {obj} {len(before)} times before and {len(after)} now, '
                      'and do not change line for line')
    return None, 'cast_gone'


def recite_row(root: Path, row: dict, since_row: dict | None, since: str, types, chains: RecordChains) -> dict:
    """The re-citation of one retired row (see the module text, step 6)."""
    if row.get('status') != 'retired':
        return dict(status='skipped', reason='not_retired')
    current = row.get('retired_to_cast') or []
    if not current:
        return dict(status='skipped', reason='no_cited_casts')
    then, now = LI.Texts(root, since), LI.Texts(root)
    sites = [e for e in current if isinstance(e, str) and LI.parse_entry(e)['kind'] == 'site']
    gone = [e for e in current if isinstance(e, str) and e.endswith(LI.GONE)]
    if not gone and all(LI.check_entry(e, now) == 'ok' and LI.field_class(row, e, now) in LI.ACCEPTED
                        for e in sites):
        return dict(status='skipped', reason='holds')   # nothing cited stands off its field; no cast marked gone
    if since_row is None:
        return dict(status='refused', reason='not_in_since', detail=f'the row is not in {since}\'s ledger')
    anchored = since_row.get('retired_to_cast') or []
    parsed = []
    for entry in anchored:
        site = LI.parse_entry(entry)
        if not isinstance(entry, str) or site['kind'] != 'site' or site['second'] or site['extra']:
            return dict(status='refused', reason='since_entry_form', detail=str(entry))
        if LI.check_entry(entry, then) != 'ok' or LI.field_class(since_row, entry, then) not in RECITE_HELD:
            return dict(status='refused', reason='since_not_held',
                        detail=f'{entry} does not hold the cast on {LI.row_field(since_row)} at {since}')
        parsed.append(site)
    # since REV only the refresh tools may have touched the entries: renumbered, or marked (cast gone)
    if len(current) != len(anchored):
        return dict(status='refused', reason='edited_since', detail='the row cites another number of casts now')
    for site, entry in zip(parsed, current):
        gone = ' '.join(f'{site["path"]} {site["rest"].strip()} {LI.GONE}'.split())
        cur = LI.parse_entry(entry) if isinstance(entry, str) else dict(kind='unparsed')
        renumbered = (cur['kind'] == 'site' and cur['path'] == site['path'] and not cur['second'] and
                      LI.squash(cur['cast']) == LI.squash(site['cast']) and
                      (cur['rest'].strip() == site['rest'].strip() or      # renumbered, or this mode's own form
                       re.fullmatch(re.escape(site['cast']) + r' value cast of [A-Za-z_][\w.]*', cur['rest'].strip())))
        if not renumbered and entry != gone:
            return dict(status='refused', reason='edited_since', detail=f'{entry} is not a renumbering of {site}')
    field = LI.row_field(row)
    unk = LI.UNK.match(field)
    widths = {type_size(m.get('type') or '', [])[0] for m in row.get('members') or []}
    out, notes = [], []
    for entry, site in zip(anchored, parsed):
        path, token = site['path'], LI.squash(site['cast'])
        old, new = then.lines(path), now.lines(path)
        if new is None:
            return dict(status='refused', reason='file_gone', detail=path)
        held = [(o, c) for o, c in LI.line_operands(old, site['line'], token, field) if field in c]
        if len(held) != 1:
            return dict(status='refused', reason='ambiguous' if held else 'since_not_held',
                        detail=f'{entry}: {len(held)} casts on {field} at {since}')
        obj, chain = held[0]
        line, why = carry_line(old, new, site['line'], token, obj)
        if line is None:
            return dict(status='refused', reason='cast_gone' if why == 'cast_gone' else 'ambiguous',
                        detail=f'{entry}: ' + ('no cast with that text is left where the line went' if
                                               why == 'cast_gone' else why))
        found = LI.line_operands(new, line, token)
        if not found:
            return dict(status='refused', reason='cast_gone',
                        detail=f'{entry}: {path}:{line} holds no {site["cast"]}')
        same = [(o, c) for o, c in found if o == obj]
        if not same:
            return dict(status='refused', reason='other_object',
                        detail=f'{path}:{line} casts {", ".join(sorted(o for o, _ in found))}, not {obj}')
        if len(same) != 1:
            return dict(status='refused', reason='ambiguous', detail=f'{path}:{line} casts {obj} {len(same)} times')
        members = same[0][1]
        if members == chain:
            out.append(f'{path}:{line}{site["rest"]}')
            continue
        # the operand was respelled: the member must be the field (same offset, same width) of the object's record
        if not unk:
            return dict(status='refused', reason='offset_unknown',
                        detail=f'{field} is not an unk_XX name: its offset cannot be checked')
        text = '\n'.join(new)
        record = types.type_of(text, len('\n'.join(new[:line - 1])) + 1, obj)
        layout = next((c for name, c in chains.get(path).items() if record and types.same(name, record)), None)
        if record is None or layout is None or tuple(members) not in layout:
            return dict(status='refused', reason='layout_unknown',
                        detail=f'{path}:{line}: no record layout of {obj} ({record}) with {".".join(members)}')
        offset, kind = layout[tuple(members)]
        if offset != int(unk.group(1), 16) or len(widths) != 1 or leaf_size(kind) not in widths:
            return dict(status='refused', reason='other_member',
                        detail=f'{path}:{line}: {".".join(members)} of {record} is {kind} at 0x{offset:X}, the field '
                               f'{field} is {"/".join(str(w) for w in sorted(widths, key=str))} bytes at '
                               f'0x{int(unk.group(1), 16):X}')
        cited = f'{path}:{line} {site["cast"]} value cast of {".".join(members)}'
        if LI.field_class(row, cited, now) not in LI.ACCEPTED:
            return dict(status='refused', reason='form_not_accepted', detail=cited)
        out.append(cited)
        own = ST.CANON.get(' '.join(kind.split()), kind) == ST.CANON.get(site['cast'].strip('() '), site['cast'])
        notes.append((record, '.'.join(members), offset, leaf_size(kind), ' '.join(kind.split()), own))
    if out == current:
        return dict(status='skipped', reason='cites_the_sites')
    sentence = (f'Re-cited: the {len(out)} retained casts stand at the same reads of the same objects' if len(out) > 1
                else 'Re-cited: the retained cast stands at the same read of the same object')
    if notes:
        places = sorted({f'{m} of {r} (offset 0x{o:X}, {w} bytes, declared {k})' for r, m, o, w, k, _ in notes})
        sentence += ', now on ' + '; '.join(places)
        if all(n[-1] for n in notes):
            sentence += ', each a cast to the member\'s declared type'
    return dict(status='recited', casts=out, evidence=sentence + '.')


def recite(root: Path, ledger_path: Path, rows: list, ids: list, args) -> int:
    since_text = subprocess.run(['git', 'show', f'{args.since}:ledger/unions.jsonl'], cwd=root,
                                capture_output=True, text=True)
    if since_text.returncode:
        raise SystemExit(f'--since {args.since}: {since_text.stderr.strip()}')
    since_rows = {r['id']: r for r in LI.read_ledger(since_text.stdout)}
    types, chains = ST.TypeIndex(root), RecordChains(root)
    want, counts, changed = set(ids), {}, 0
    for row in rows:
        if row['id'] not in want:
            continue
        res = recite_row(root, row, since_rows.get(row['id']), args.since, types, chains)
        counts[res['status']] = counts.get(res['status'], 0) + 1
        print(f"{res['status']}\t{row['id']}\t{res.get('reason', '')}\t{res.get('detail', '')}".rstrip(), flush=True)
        if res['status'] != 'recited':
            continue
        for old_entry, new_entry in zip(row['retired_to_cast'], res['casts']):
            print(f'    {old_entry}\n -> {new_entry}', flush=True)
        print(f'    evidence: {res["evidence"]}', flush=True)
        if args.apply:
            row['retired_to_cast'] = res['casts']
            row['evidence'] = with_prior(res['evidence'], row.get('evidence', ''))
            changed += 1
    if args.apply and changed:
        ledger_path.write_text(''.join(json.dumps(r, sort_keys=True) + '\n' for r in rows))
    print('SUMMARY: ' + ' '.join(f'{k}={v}' for k, v in sorted(counts.items())), flush=True)
    return 0


def review_digest(root: Path, loc: Loc, witnesses: str) -> str:
    """Bind a manual review to the declaration and the functions establishing object identity.

    Comments and layout may move when neighbouring proofs are inserted.
    A change to a reviewed expression needs fresh review, even if it compiles.
    """
    import hashlib
    pieces = [loc.text[loc.start:loc.end]]
    for witness in witnesses.split(','):
        rel, _, name = witness.partition('::')
        if not name or not rel.startswith('src/') or '..' in Path(rel).parts or not rel.endswith('.c'):
            raise ValueError('expected src/file.c::function')
        text = (root / rel).read_text()
        clean = SP.strip_comments_keep_len(text)
        span = ST.function_spans(clean).get(name)
        if not span:
            raise ValueError(f'missing witness {witness}')
        pieces.extend((witness, text[span[0]:span[1] + 1]))
    return hashlib.sha256('\0'.join(' '.join(SP.strip_comments_keep_len(p).split())
                                    for p in pieces).encode()).hexdigest()


def reviewed_proofs(root: Path, ledger_path: Path, rows: list, ids: list, args) -> int:
    """Apply reviewed UNION comments and ledger evidence together, without inferring identity from counts."""
    import textwrap
    by_id = {r['id']: r for r in rows}
    with args.reviews.open(newline='') as fh:
        entries = list(csv.DictReader(fh, delimiter='\t'))
    reviews = {entry['id']: entry for entry in entries}
    if len(reviews) != len(entries):
        raise SystemExit('duplicate review')
    changes, updates = {}, {}
    refused = 0
    for uid in dict.fromkeys(ids or reviews):
        try:
            row, review = by_id[uid], reviews[uid]
            if row['status'] == 'retired':
                print(f'skipped\t{uid}\talready_retired')
                continue
            loc = Loc(root, row, by_id)
            if not loc.found or len(loc.names) != 1:
                raise ValueError('missing or shared declaration')
            proof = review['proof'].strip()
            if not re.fullmatch(r'UNION: [^\r\n]+', proof) or '/*' in proof or '*/' in proof or '\\' in proof or '??/' in proof:
                raise ValueError('invalid proof text')
            line = loc.text.rfind('\n', 0, loc.start) + 1
            prefix = SP.strip_comments_keep_len(loc.text[line:loc.start])
            if prefix.strip():
                raise ValueError('declaration does not start a line')
            digest = review_digest(root, loc, review['sites'])
            if digest != review['digest']:
                raise ValueError(f'review required {digest}')
            indent = decl_line_indent(loc.text, loc.start)
            lines = textwrap.wrap(proof, width=max(50, 106 - len(indent)), break_long_words=False,
                                  break_on_hyphens=False)
            comment = '/* ' + ('\n' + indent + ' * ').join(lines) + ' */'
            above = loc.text[:line].rstrip()
            if row.get('evidence') == proof and row['status'] == 'proven' and above.endswith(comment):
                print(f'skipped\t{uid}\talready_proven')
                continue
            if re.search(r'/\*\s*UNION:[^*]*(?:\*(?!/)[^*]*)*\*/$', above):
                raise ValueError('existing proof')
            if row['status'] == 'proven' and row['kind'] != 'zero_init_idiom' and row['evidence'] != proof:
                raise ValueError('existing ledger proof')
            if row['kind'] == 'zero_init_idiom' and (not loc.local or len(loc.members) != 1
                                                     or row['status'] != 'proven'):
                raise ValueError('unverified initializer')
            edits = changes.setdefault(loc.rel, {})
            if line in edits:
                raise ValueError('ambiguous declaration')
            edits[line] = indent + comment + '\n'
            updates[uid] = proof
            print(f'prove\t{uid}')
        except (KeyError, ValueError, OSError) as exc:
            print(f'refused\t{uid}\t{exc}')
            refused += 1
    if args.apply and not refused and updates:
        for rel, edits in changes.items():
            body = (root / rel).read_text()
            for pos, comment in sorted(edits.items(), reverse=True):
                body = body[:pos] + comment + body[pos:]
            (root / rel).write_text(body)
        for uid, proof in updates.items():
            by_id[uid].update(status='proven', evidence=proof)
            by_id[uid].pop('hold_reason', None)
        ledger_path.write_text(''.join(json.dumps(row, sort_keys=True) + '\n' for row in rows))
    print(f'SUMMARY: proofs={len(updates)} refused={refused}')
    return int(bool(refused))


def ledger_text(root: Path, ledger_path: Path, rows: list, ids: list, args) -> int:
    """--mode cover: a folded row's evidence says the copy is COVERED by the shared type (its leaves a subset of
    the shared members), names the shared members the copy uses and the 16.16 evidence of --notes.
    --mode prove: the row is proven with the --proof text, which must be the UNION: comment written at the
    definition in the declaring file.
    --mode amend: a retired row whose casts changed after its retirement takes the --note sentence after its
    evidence ("Amended: ...") and --casts as its retired_to_cast (none given: no cast left).
    --mode restate: replace the evidence text while preserving the retired status and cast citations."""
    want, n = set(ids), 0
    notes = {}
    if args.mode == 'cover':
        if not args.notes:
            raise SystemExit('--mode cover needs --notes')
        for line in args.notes.read_text().splitlines():
            if line.strip() and not line.startswith('#'):
                uid, members, evidence = (line.split('\t') + ['', ''])[:3]
                notes[uid] = (members.strip(), evidence.strip())
    for row in rows:
        if row['id'] not in want:
            continue
        if args.mode == 'cover':
            m = re.match(
                r'folded_into (\w+) \(([^)]*)\): (.*?) '
                r"(?:has the shape of \1 \(every member at the same offset and type\)|"
                r"is covered by \1 \(its leaves are a subset of \1's; members used: ([^)]*)\)); (.*)$",
                row.get('evidence', ''), re.S,
            )
            if row['status'] != 'retired' or not m or row['id'] not in notes:
                print(f'skipped\t{row["id"]}\tnot a folded row with the shape text, or no note', flush=True)
                continue
            members, evidence = notes[row['id']]
            members = members or m[4]
            rest = m[5].partition(' 16.16 value: ')[0]
            rest = re.sub(r' The same-object proof of the shape is owed once, on the \w+ row\.', '', rest)
            row['evidence'] = (f'folded_into {m[1]} ({m[2]}): {m[3]} is covered by {m[1]} (its leaves are a subset '
                               f'of {m[1]}\'s; members used: {members}); {rest}'
                               + (f' 16.16 value: {evidence}' if evidence else ''))
        elif args.mode in ('amend', 'restate'):
            if row['status'] != 'retired' or not getattr(args, 'note', None):
                print(f'skipped\t{row["id"]}\tnot a retired row, or no --note', flush=True)
                continue
            note = ' '.join(args.note.split())
            if args.mode == 'restate':
                row['evidence'] = note
            else:
                if f'Amended: {note}' in row.get('evidence', ''):
                    print(f'skipped\t{row["id"]}\tamended already', flush=True)
                    continue
                row['evidence'] = f'{row.get("evidence", "").rstrip()} Amended: {note}'
                row['retired_to_cast'] = list(getattr(args, 'casts', None) or [])
        else:
            if not args.proof or not args.proof.startswith('UNION:'):
                raise SystemExit('--mode prove needs --proof "UNION: ..."')
            text = (root / row['file']).read_text(errors='replace')
            if ' '.join(args.proof.split()) not in ' '.join(text.replace('/*', ' ').replace('*/', ' ')
                                                           .replace('\n *', ' ').split()):
                print(f'skipped\t{row["id"]}\tthe --proof text is not written in {row["file"]}', flush=True)
                continue
            row['status'] = 'proven'
            row.pop('hold_reason', None)
            row['evidence'] = args.proof
        n += 1
        print(f'{args.mode}\t{row["id"]}', flush=True)
    if args.apply:
        ledger_path.write_text(''.join(json.dumps(r, sort_keys=True) + '\n' for r in rows))
    print(f'SUMMARY: {args.mode}={n}', flush=True)
    return 0


# --------------------------------------------------------------------------------------------- named rows
# A typedef union (its instances: fields, variables, parameters, pointers, casts) or a local union variable.

def canon_leaf_type(ctype: str) -> str:
    t = ' '.join(ctype.replace('volatile', '').replace('const', '').split())
    t = {'long': 's32', 'signed long': 's32', 'unsigned long': 'u32', 'long int': 's32'}.get(t, t)
    t = re.sub(r'\s*\*', ' *', t).replace('* *', '**')
    return ST.CANON.get(t, t)


def typedef_tag(loc: Loc) -> str | None:
    m = re.match(r'\s*typedef\s+union\s+([A-Za-z_]\w*)', SP.strip_comments_keep_len(loc.text[loc.start:loc.end]))
    return m[1] if m else None


def named_sites(trial: Trial, loc: Loc):
    """(sites {rel: [site]}, unresolved [(rel, line, base)], closure, notes) of a typedef or local union."""
    root, names = trial.root, [m['name'] for m in loc.members]
    if loc.local:
        sites = variable_sites(loc.text, loc.names, names, loc.scope, after=loc.end)
        return ({loc.rel: sites} if sites else {}), [], {loc.rel}, {}
    closure = SP.closure_of(root, loc.rel, trial.parents)
    mentions, fields, variables = typedef_mentions(root, closure, loc.owner, typedef_tag(loc), loc.rel,
                                                   (loc.start, loc.end))
    sites, unresolved = {}, []
    for rel, owner, field in fields:
        needle = re.compile(r'(?:->|\.)\s*' + re.escape(field) + r'\b')
        _, texts = closure_texts(root, rel, trial.parents, needle)
        resolver = SP._make_resolver(trial.type_index, owner)
        s, u, _ = member_sites(texts, trial.type_index, field, names, resolver)
        for frel, ss in s.items():
            for site in ss:
                site['field'] = field
                site['arrow'] = False
            sites.setdefault(frel, []).extend(ss)
        unresolved += u
    for rel, name, scope, pos in variables:
        text = (root / rel).read_text(errors='replace')
        ss = variable_sites(text, [name], names, scope, after=pos)
        if ss:
            sites.setdefault(rel, []).extend(ss)
    for rel in mentions:
        ss = cast_sites((root / rel).read_text(errors='replace'), loc.owner, names)
        if ss:
            sites.setdefault(rel, []).extend(ss)
    for rel in list(sites):
        uniq = {}
        for s in sites[rel]:
            uniq.setdefault(s['op_pos'], s)
        sites[rel] = sorted(uniq.values(), key=lambda s: s['op_pos'])
    notes = dict(mentions=sum(len(v) for v in mentions.values()), fields=len(fields), variables=len(variables),
                 mention_files=sorted(mentions))
    return sites, unresolved, closure, notes


def respell_named(text: str, sites: list[dict], spell) -> str:
    """Rewrite each site `seg.m[.leaf]` (seg = `->f[i]`, `name[i]`, `((T *)x)`) with spell(site, seg, leaf)
    -> (new text, consume_leaf); None refuses (ValueError)."""
    out, pos = [], 0
    for site in sorted(sites, key=lambda s: s['op_pos']):
        leaf, leaf_end = leaf_after(text, site)
        got = spell(site, text[site['op_pos']:site['dot_pos']], leaf)
        if got is None:
            raise ValueError(f'no spelling at line {ST.line_of(text, site["op_pos"])}')
        new, consume = got
        if site['op_pos'] < pos:
            raise ValueError('overlapping sites')
        out.append(text[pos:site['op_pos']])
        out.append(new)
        pos = leaf_end if consume else site['end']
    out.append(text[pos:])
    return ''.join(out)


def replace_type_word(text: str, tname: str, tag: str | None, new: str, skip=None) -> str:
    """Every `T` (and `union Tag`) outside the span `skip` spelled `new`; `T *p` keeps one space."""
    clean = SP.strip_comments_keep_len(text)
    pat = re.compile(r'\b' + re.escape(tname) + r'\b' + (r'|\bunion\s+' + re.escape(tag) + r'\b' if tag else ''))
    out, pos = [], 0
    for m in pat.finditer(clean):
        if skip and skip[0] <= m.start() < skip[1]:
            continue
        if clean[max(0, m.start() - 1)] in '.>' or re.search(r'(?:->|\.)\s*$', clean[max(0, m.start() - 4):m.start()]):
            continue                                        # a member that happens to have the name
        out.append(text[pos:m.start()])
        out.append(new)
        pos = m.end()
        if new.endswith('*'):                        # `void * p` -> `void *p`, `void * *p` -> `void **p`
            gap = re.match(r'[ \t]+(?=[*A-Za-z_])', text[pos:])
            if gap:
                pos += gap.end()
        # a scalar no longer takes a braced initializer: `T x = { v };` -> `T x = v;`
        init = re.match(r'(\s*\**\s*[A-Za-z_]\w*\s*=\s*)\{\s*([^{};,]+?)\s*\}(\s*;)', text[pos:])
        if init and not new.startswith(('struct', 'union')) and re.match(r'^[\w\s*]+$', new):
            out.append(init[1] + init[2] + init[3])
            pos += init.end()
    out.append(text[pos:])
    return ''.join(out)


def run_view_named(trial: Trial, row: dict, loc: Loc) -> dict:
    """One-view trial of a typedef union (over all its instances) or a local union variable: each whole-size
    member in turn as the one type; the others' accesses spelled as the same bytes of it (no cast)."""
    root = trial.root
    if any(m is None or m['leaves'] is None for m in loc.members):
        return dict(status='held', reason='member_not_parsed')
    total = union_size(loc.members)
    if total is None:
        return dict(status='held', reason='size_unknown')
    sites, unresolved, closure, notes = named_sites(trial, loc)
    if unresolved:
        return dict(status='held', reason='unresolved_base',
                    detail=f'{len(unresolved)} unresolved, first {unresolved[0][0]}:{unresolved[0][1]}')
    units = trial.units(closure)
    used = {s['member'] for ss in sites.values() for s in ss}
    tname, tag = loc.owner, (typedef_tag(loc) if loc.typedef else None)
    if not used and loc.typedef and not notes['mentions']:
        new = loc.text[:loc.start] + loc.text[loc.end:]
        live, differ = trial.check({loc.rel: new}, units)
        if live is None or differ:
            return dict(status='held', reason='unused_typedef_differs' if live else 'no_unit_compiles')
        return dict(status='retired', how='unused typedef', texts={loc.rel: new}, units=len(live),
                    evidence=(f'Typedef {tname} is named nowhere in the {len(live)} units that include it: the '
                              'definition is deleted; every unit compiles identical; union retired.'))
    if not used:
        return dict(status='held', reason='no_member_access', detail=str(notes))
    by_name = {m['name']: m for m in loc.members}
    names = [m['name'] for m in loc.members]
    order = sorted((m for m in loc.members if m['name'] in used and m['size'] == total),
                   key=lambda m: (m['wrapper'], names.index(m['name'])))
    tried = []
    for keep in order:
        kleaves = leaf_table(keep)
        whole_scalar = not keep['wrapper']
        casts = []
        if keep.get('named_type'):
            tried.append(f'{keep["name"]}: a member of a named record type')
            continue
        refusal = []

        def spell(site, seg, leaf, keep=keep, kleaves=kleaves, whole_scalar=whole_scalar, refusal=refusal):
            mem = by_name[site['member']]
            lname = leaf if mem['wrapper'] else ''
            ml = leaf_table(mem).get(lname)
            if ml is None:
                refusal.append(f'a whole access of {mem["name"]}')
                return None
            for kname, kl in kleaves.items():
                if kl['offset'] == ml['offset'] and kl['size'] == ml['size']:
                    clash = kind_clash(kl, ml)
                    if clash:
                        refusal.append(f'{mem["name"]}{"." + lname if lname else ""} is {clash}')
                        return None
                    if whole_scalar:
                        return (f'(*{seg})' if site.get('arrow') else seg), mem['wrapper']
                    return seg + ('->' if site.get('arrow') else '.') + kname, mem['wrapper']
            reads = not site['is_lvalue'] and not site['addr_taken']
            cast = value_cast_of(keep, ml, total) if whole_scalar and reads else None
            if cast and site.get('base') is not None and 'start' in site:
                casts.append(f'{site["rel"]}:{ST.line_of(site["text"], site["op_pos"])} ({cast}) value cast of '
                             f'{site.get("field", tname)}')
                return f'({cast}) {site["base"]}{seg}', mem['wrapper'], True
            kind = 'store' if site['is_lvalue'] else 'address' if site['addr_taken'] else 'read'
            refusal.append(f'{mem["name"]}.{lname or mem["name"]} {kind} at +{ml["offset"]} width {ml["size"]}')
            return None

        def spell3(site, seg, leaf, text, spell=spell):
            got = spell(site, seg, leaf)
            return got if got is None or len(got) == 3 else (got[0], got[1], False)
        out, failed = {}, None
        for rel, ss in sites.items():
            txt = out.get(rel) or (root / rel).read_text(errors='replace')
            for site in ss:
                site['rel'], site['text'] = rel, txt
            try:
                out[rel] = respell_view(txt, ss, spell3)
            except ValueError as exc:
                failed = f'{rel}: {refusal[-1] if refusal else exc}'
                break
        if failed:
            tried.append(f'{keep["name"]}: no plain spelling ({failed})')
            continue
        if loc.local:
            if re.search(r'=', SP.strip_comments_keep_len(loc.text[loc.start:loc.end]).rsplit('}', 1)[1]):
                tried.append(f'{keep["name"]}: an initialised declaration')
                continue
            base = out.get(loc.rel, loc.text)
            start, end = loc.start, loc.end             # every site follows the declaration
            if whole_scalar:
                decl = ', '.join(decl_of(keep['type'], n) if i == 0 else n for i, n in enumerate(loc.names))
                if '*' in keep['type'] and len(loc.names) > 1:
                    decl = '; '.join(decl_of(keep['type'], n) for n in loc.names)
            else:
                inner = re.match(r'^struct\s*(?:[A-Za-z_]\w*\s*)?\{(.*)\}\s*[A-Za-z_]\w*\s*$', keep['text'], re.S)
                decl = f"struct {{ {' '.join(inner[1].split())} }} {', '.join(loc.names)}"
            out[loc.rel] = base[:start] + decl + ';' + base[end:]
            what = f'local {", ".join(loc.names)} declared as member {keep["name"]} alone'
        else:
            base = out.get(loc.rel, loc.text)
            span = SP.find_typedef_union_decl(base, tname)
            if span is None:
                tried.append(f'{keep["name"]}: typedef lost')
                continue
            if whole_scalar:
                if keep.get('fnptr') or keep['dims']:
                    tried.append(f'{keep["name"]}: an array or function pointer member')
                    continue
                newtype = ' '.join(keep['type'].split())
                out[loc.rel] = base[:span[0]] + base[span[1]:]
                for rel in notes['mention_files'] + [r for r in out if r not in notes['mention_files']]:
                    txt = out.get(rel) or (root / rel).read_text(errors='replace')
                    out[rel] = replace_type_word(txt, tname, tag, newtype)
                what = f'typedef {tname} replaced by member {keep["name"]}\'s type {newtype} at its {notes["mentions"]} mention(s)'
            else:
                inner = re.match(r'^struct\s*(?:[A-Za-z_]\w*\s*)?\{(.*)\}\s*[A-Za-z_]\w*\s*$', keep['text'], re.S)
                head = f'typedef struct {tag + " " if tag else ""}{{ {" ".join(inner[1].split())} }} {tname};'
                trail = '\n' if base[span[1] - 1:span[1]] == '\n' else ''
                lead = base[span[0]:span[1]][:len(base[span[0]:span[1]]) - len(base[span[0]:span[1]].lstrip())]
                out[loc.rel] = base[:span[0]] + lead + head + trail + base[span[1]:]
                if tag:
                    for rel in list(out) + notes['mention_files']:
                        txt = out.get(rel) or (root / rel).read_text(errors='replace')
                        out[rel] = re.sub(r'\bunion\s+' + re.escape(tag) + r'\b', 'struct ' + tag, txt)
                what = f'typedef {tname} declared as member {keep["name"]}\'s struct alone'
        live, differ = trial.check(out, units)
        if live is None:
            return dict(status='held', reason='no_unit_compiles')
        if not differ:
            return dict(status='retired', how=f'one view {keep["name"]}' + (' + value casts' if casts else ''),
                        texts=out, units=len(live), casts=casts,
                        evidence=(f'One-view compile trial: {what}, the other members\' accesses spelled as the same '
                                  f'bytes of it' + (f'; {len(casts)} read(s) of its low part as a value cast of the '
                                                    f'word (retired_to_cast lists them)' if casts else
                                                    '; no cast added') +
                                  f'; all {len(live)} units that include the declaration '
                                  'compile identical; union retired.'))
        tried.append(f'{keep["name"]}: compiles, {len(differ)} unit(s) differ, first {differ[0]}')
    if len(used) >= 2 and not order:
        tried.append('no used member spans the whole union')
    compiled = [t for t in tried if 'differ' in t]
    reason = 'bytes_need_both_views' if compiled else 'no_single_view_spelling'
    return dict(status='held', reason=reason, detail='; '.join(tried)[:900] or f'used {sorted(used)}')


# --------------------------------------------------------------------------------------------- fold
# A copy of a shared union's shape: the copy's definition is replaced by the shared type and its accesses are
# respelled onto the shared type's member names (the shared header is not edited).

class SharedType:
    def __init__(self, root: Path, spec: str, named=None):
        self.rel, self.name = spec.split('::', 1)
        text = (root / self.rel).read_text(errors='replace')
        span = SP.find_typedef_union_decl(text, self.name)
        if span is None:
            raise ValueError(f'{spec}: typedef union not found')
        self.members, _ = union_members(text, span[0], span[1], named)
        if any(m is None or m['leaves'] is None for m in self.members):
            raise ValueError(f'{spec}: a member the trial cannot lay out')
        self.size = union_size(self.members)
        self.paths = []                     # (offset, canon type, dims, path) in declaration order
        for m in self.members:
            for lname, leaf in leaf_table(m).items():
                path = f"{m['name']}.{lname}" if m['wrapper'] else m['name']
                self.paths.append((leaf['offset'], canon_leaf_type(leaf['type']), tuple(leaf['dims']), path))

    def map_leaf(self, leaf: dict) -> str | None:
        key = (leaf['offset'], canon_leaf_type(leaf['type']), tuple(leaf['dims']))
        return next((p for o, t, d, p in self.paths if (o, t, d) == key), None)

    def map_member(self, mem: dict) -> str | None:
        """The shared member a whole copy member is (same leaves at the same offsets), or None."""
        want = sorted((l['offset'], canon_leaf_type(l['type']), tuple(l['dims'])) for l in leaf_table(mem).values())
        for m in self.members:
            have = sorted((l['offset'], canon_leaf_type(l['type']), tuple(l['dims'])) for l in leaf_table(m).values())
            if have == want and m['wrapper'] == mem['wrapper']:
                return m['name']
        return None

    def covers(self, members, conversions=None) -> str | None:
        """None when every leaf of the copy has a leaf of the shared type at the same offset and type; else why."""
        if union_size(members) != self.size:
            return f'size {union_size(members)} vs {self.size}'
        for m in members:
            if m.get('named_type'):
                return f'{m["name"]} is a record of its own type'
            for lname, leaf in leaf_table(m).items():
                if self.map_leaf(leaf) is None and (m['name'], lname) not in (conversions or {}):
                    return f'{m["name"]}{"." + lname if lname else ""} ({leaf["type"]} at +{leaf["offset"]}) has no member'
        return None


def add_include(text: str, header: str) -> str:
    """`#include "<header>"` after the file's last #include (or its guard's #define, or at the top)."""
    inc = f'#include "{header}"\n'
    last = None
    for m in re.finditer(r'(?m)^[ \t]*#[ \t]*include\b[^\n]*\n', text):
        last = m
    if last is not None:
        return text[:last.end()] + inc + text[last.end():]
    guard = re.search(r'(?m)^[ \t]*#[ \t]*ifndef[ \t]+(\w+)[ \t]*\n[ \t]*#[ \t]*define[ \t]+\1\b[^\n]*\n', text)
    if guard:
        return text[:guard.end()] + '\n' + inc + text[guard.end():]
    return inc + text


def fields_inside(retired_rows, members) -> list:
    """The retired rows that name a field of one of these union members: the owner is a member's name AND the
    row's field is a leaf of that wrapper (a plain member: any row it owns).  Another union of the same
    file whose wrapper happens to carry the same name (`half`) names other leaves and is not inside."""
    out = []
    for r in retired_rows:
        for m in members:
            if r['owner'] != m['name']:
                continue
            if not m.get('wrapper') or r['path'].split('.')[0] in {l['name'] for l in (m.get('leaves') or [])
                                                                    if not l.get('pad')}:
                out.append(r)
                break
    return out


def zero_store_paths(shared, loc, sites):
    """Permit a copied integer leaf of the other sign only for plain zero stores.

    A constant zero is representable by both integer types. Require all accesses
    to that leaf to be direct assignments, with no address, subscripts or use
    of the wrapper as a whole. No other mismatch is eligible.
    """
    conversions = {}
    for m in loc.members:
        if not m['wrapper'] or m.get('named_type'):
            continue
        for name, leaf in leaf_table(m).items():
            if shared.map_leaf(leaf) is not None or leaf['dims'] or leaf['type'] not in ST.FLIP:
                continue
            other = dict(leaf, type=ST.FLIP[leaf['type']])
            target = shared.map_leaf(other)
            if not target:
                continue
            stores = 0
            for text, ss in sites:
                for s in ss:
                    if s['member'] != m['name']:
                        continue
                    sub, end = leaf_after(text, s)
                    if not sub:
                        return {}
                    if sub != name:
                        continue
                    if (s['addr_taken'] or not s['is_lvalue'] or
                            not re.match(r'\s*=\s*0\s*;', text[end:]) or
                            not re.search(r'(?:^|[;{}])\s*$', text[:s['start']])):
                        return {}
                    stores += 1
            if stores:
                conversions[m['name'], name] = target
    return conversions


def run_fold(trial: Trial, row: dict, loc: Loc, shared: SharedType, visible: set, retired_inside=None,
             zero_stores=False) -> dict:
    """Replace the copy's definition by the shared type and respell every access onto its member names."""
    root = trial.root
    if any(m is None or m['leaves'] is None for m in loc.members):
        return dict(status='held', reason='member_not_parsed')
    # a field inside a member that an earlier sign trial retired with value casts cited by its name: folding
    # renames the field and the ledger's citations would no longer name it
    inside = fields_inside((retired_inside or {}).get(loc.rel, ()), loc.members)
    if inside:
        return dict(status='held', reason='retired_field_inside', detail=inside[0]['id'])
    why = shared.covers(loc.members)
    conversions = {}
    if why and (not zero_stores or loc.local or loc.typedef):
        return dict(status='nothing', reason='not_same_shape', detail=why)
    by_name = {m['name']: m for m in loc.members}
    names = list(by_name)
    if loc.typedef or loc.local:
        sites, unresolved, closure, notes = named_sites(trial, loc)
    else:
        if len(loc.names) != 1:
            return dict(status='held', reason='multi_declarator')
        needle = re.compile(r'(?:->|\.)\s*' + re.escape(loc.field) + r'\b')
        closure, texts = closure_texts(root, loc.rel, trial.parents, needle)
        resolver = SP._make_resolver(trial.type_index, loc.owner)
        sites, unresolved, whole = member_sites(texts, trial.type_index, loc.field, names, resolver)
        if why and not whole and not unresolved:
            conversions = zero_store_paths(shared, loc, [(texts[rel], ss) for rel, ss in sites.items()])
            why = shared.covers(loc.members, conversions)
        if why:
            return dict(status='held', reason='not_same_shape', detail=why)
        notes = {}
    if unresolved:
        return dict(status='held', reason='unresolved_base',
                    detail=f'{len(unresolved)} unresolved, first {unresolved[0][0]}:{unresolved[0][1]}')
    units = trial.units(closure)
    refusal = []

    spelled = set()

    def spell(site, seg, leaf):
        mem = by_name[site['member']]
        joint = '->' if site.get('arrow') else '.'
        if mem['wrapper'] and leaf:
            ml = leaf_table(mem).get(leaf)
            path = conversions.get((mem['name'], leaf)) or (shared.map_leaf(ml) if ml else None)
            if path is None:
                refusal.append(f'{mem["name"]}.{leaf}')
                return None
            spelled.add(path)
            return seg + joint + path, True
        if mem['wrapper']:
            path = shared.map_member(mem)
            if path is None:
                refusal.append(f'a whole access of {mem["name"]} (no member of the same leaves)')
                return None
            spelled.add(path)
            return seg + joint + path, False
        spelled.add(shared.map_leaf(leaf_table(mem)['']))
        return seg + joint + shared.map_leaf(leaf_table(mem)['']), False
    out = {}
    try:
        for rel, ss in sites.items():
            out[rel] = respell_named(out.get(rel) or (root / rel).read_text(errors='replace'), ss, spell)
    except ValueError as exc:
        return dict(status='held', reason='fold_no_spelling', detail=f'{refusal[-1] if refusal else exc}')
    base = out.get(loc.rel, loc.text)
    if loc.local:
        if re.search(r'=', SP.strip_comments_keep_len(loc.text[loc.start:loc.end]).rsplit('}', 1)[1]):
            return dict(status='held', reason='initialised_declaration')
        out[loc.rel] = base[:loc.start] + f'{shared.name} {", ".join(loc.names)};' + base[loc.end:]
        what = f'local {", ".join(loc.names)}'
    elif loc.typedef:
        span = SP.find_typedef_union_decl(base, loc.owner)
        if span is None:
            return dict(status='held', reason='typedef_lost')
        out[loc.rel] = base[:span[0]] + base[span[1]:]
        tag = typedef_tag(loc)
        for rel in sorted(set(notes['mention_files']) | set(out)):
            txt = out.get(rel) or (root / rel).read_text(errors='replace')
            out[rel] = replace_type_word(txt, loc.owner, tag, shared.name)
        what = f'typedef {loc.owner} ({notes["mentions"]} mention(s) now name {shared.name})'
    else:
        start, end, _ = SP.find_inline_union_decl(base, loc.owner, loc.field)
        decl = f'{shared.name} {loc.field};'
        out[loc.rel] = drop_census_comment(base[:start] + decl + base[end:], start + len(decl))
        what = f'{loc.owner}.{loc.field}'
    included = ''
    header = shared.rel.removeprefix('include/')
    if loc.rel not in visible and not re.search(r'(?m)^[ \t]*#[ \t]*include[ \t]*"' + re.escape(header) + '"',
                                                out[loc.rel]):
        out[loc.rel] = add_include(out[loc.rel], shared.rel.removeprefix('include/'))
        included = f'; {shared.rel} included in {loc.rel}'
    live, differ = trial.check(out, units)
    if live is None:
        return dict(status='held', reason='no_unit_compiles')
    if differ:
        if included:                            # the include alone: a recorded failure of its own
            _, inc_differ = trial.check({loc.rel: add_include(loc.text, header)}, live)
            if inc_differ:
                return dict(status='held', reason='include_differs',
                            detail=f'{len(inc_differ)} unit(s) differ or fail with {header} included, first {inc_differ[0]}')
        return dict(status='held', reason='fold_differs',
                    detail=f'{len(differ)} unit(s) differ, first {differ[0]}{included}')
    used = sorted({s['member'] for ss in sites.values() for s in ss})
    match = 'its leaves are a subset of ' + shared.name + "'s"
    if conversions:
        match = 'same layout, opposite sign only for zero stores to ' + ', '.join(sorted(conversions.values()))
    return dict(status='retired', how=f'folded_into {shared.name}', texts=out, units=len(live),
                evidence=(f'folded_into {shared.name} ({shared.rel}): {what} is covered by {shared.name} ('
                          f'{match}; members used: {", ".join(sorted(spelled)) or "none"}); '
                          f'its definition is replaced by the shared '
                          f'type and the accesses of {", ".join(used) or "no member"} are spelled with '
                          f'{shared.name}\'s member names{included}; no cast added; all {len(live)} units that '
                          f'include the declaration compile identical; union retired. The same-object proof of the '
                          f'shape is owed once, on the {shared.name} row.'))


# --------------------------------------------------------------------------------------------- pointer or integer
# `union { T *pointer; s32 value; } f;` whose integer member only ever holds a pointer that was cast: every
# store through it is a cast pointer (or 0), every load is cast back to a pointer or tested against 0.  Then the
# field is the pointer member alone and those casts go.

INT_CAST = re.compile(r'\(\s*(?:(?:unsigned|signed)\s+)?(?:s32|u32|int|long|unsigned|uintptr_t|intptr_t)\s*\)\s*')
PTR_CAST_BEFORE = re.compile(r'\(\s*((?:const\s+|struct\s+|union\s+)*[A-Za-z_]\w*\s*\*+)\s*\)\s*$')


def _expr_end(clean: str, pos: int) -> int:
    """End of the expression starting at pos: the first `;`, `,` or unbalanced `)` at depth 0."""
    depth, i = 0, pos
    while i < len(clean):
        ch = clean[i]
        if ch in '([{':
            depth += 1
        elif ch in ')]}':
            if depth == 0:
                return i
            depth -= 1
        elif ch in ';,' and depth == 0:
            return i
        i += 1
    return i


def _one_operand(expr: str) -> bool:
    """A primary or postfix expression (a name, member chain, call, subscript, `&x`, `*p`, one parenthesised
    group), not top-level arithmetic: the cast in front of it converts that one value."""
    flat, depth = [], 0
    for ch in expr.strip():
        if ch in '([':
            depth += 1
            flat.append(ch if depth == 1 else '')
        elif ch in ')]':
            depth -= 1
            flat.append(ch if depth == 0 else '')
        elif depth == 0:
            flat.append(ch)
    top = ''.join(flat).replace('->', '.')
    top = re.sub(r'^[&*]\s*', '', top)
    return bool(top) and depth == 0 and not re.search(r'[-+*/%|^?<>=!&~]', top)


def classify_int_site(clean: str, site: dict, ptr_type: str):
    """How an access of the integer member reads as the pointer member: (edits, casts_removed) or
    (None, why).  edits are (start, end, text) beyond the site's own span (a cast before it, a cast on the
    stored value)."""
    after = clean[site['end']:site['end'] + 64]
    before = clean[max(0, site['start'] - 64):site['start']]
    store = re.match(r'\s*=(?!=)\s*', after)
    if store:
        rhs = site['end'] + store.end()
        end = _expr_end(clean, rhs)
        value = clean[rhs:end].strip()
        if value in ('0', 'NULL', '(void *)0'):
            return [], 0
        cast = INT_CAST.match(clean, rhs)
        if cast and _one_operand(clean[cast.end():end]):
            return [(rhs, cast.end(), '')], 1
        return None, f'stores {value[:40]}'
    if site['is_lvalue']:
        return None, 'arithmetic on the integer (compound assignment or step)'
    if site['addr_taken']:
        return None, 'its address is taken'
    pc = PTR_CAST_BEFORE.search(before)
    if pc:
        ctype = ' '.join(pc[1].split())
        start = site['start'] - (len(before) - pc.start())
        nxt = re.match(r'\s*(?:->|\.|\[)', after)
        if canon_leaf_type(ctype) == canon_leaf_type(ptr_type) and not nxt:
            return [(start, site['start'], '')], 1
        return [], 0                         # cast to another pointer type: the cast stays, now pointer to pointer
    if re.match(r'\s*(?:==|!=)\s*(?:0|NULL)\b', after) or re.search(r'!\s*$', before):
        return [], 0
    if re.search(r'(?:\bif|\bwhile|&&|\|\|)\s*\(?\s*$', before) and re.match(r'\s*(?:\)|&&|\|\||\?)', after):
        return [], 0
    line = clean.count('\n', 0, site['op_pos']) + 1
    return None, f'read as an integer, line {line}'


def run_ptr_int(trial: Trial, row: dict, loc: Loc) -> dict:
    root = trial.root
    if any(m is None or m['leaves'] is None for m in loc.members):
        return dict(status='held', reason='member_not_parsed')
    if loc.typedef:
        return dict(status='held', reason='typedef_not_trialled', detail='pointer-or-integer typedef')
    total = union_size(loc.members)
    ptrs = [m for m in loc.members if not m['wrapper'] and is_pointer(m) and not m['dims']]
    ints = [m for m in loc.members if not m['wrapper'] and not is_pointer(m) and not m['dims'] and m['size'] == 4]
    if len(ptrs) + len(ints) != len(loc.members) or not ptrs or not ints:
        return dict(status='nothing', reason='not_pointer_or_integer')
    ptypes = {canon_leaf_type(p['type']) for p in ptrs}
    if len(ptypes) != 1 or any(p.get('fnptr') for p in ptrs):
        return dict(status='held', reason='several_pointer_types', detail=', '.join(sorted(ptypes)))
    keep = ptrs[0]
    ptr_type = ' '.join(keep['type'].split())
    names = [m['name'] for m in loc.members]
    if loc.local:
        sites, unresolved, closure, _ = named_sites(trial, loc)
    else:
        if len(loc.names) != 1:
            return dict(status='held', reason='multi_declarator')
        needle = re.compile(r'(?:->|\.)\s*' + re.escape(loc.field) + r'\b')
        closure, texts = closure_texts(root, loc.rel, trial.parents, needle)
        resolver = SP._make_resolver(trial.type_index, loc.owner)
        sites, unresolved, _ = member_sites(texts, trial.type_index, loc.field, names, resolver)
    if unresolved:
        return dict(status='held', reason='unresolved_base',
                    detail=f'{len(unresolved)} unresolved, first {unresolved[0][0]}:{unresolved[0][1]}')
    int_names = {m['name'] for m in ints}
    out, removed, pointer_site, n_int = {}, 0, None, 0
    for rel, ss in sites.items():
        text = out.get(rel) or (root / rel).read_text(errors='replace')
        clean = SP.strip_comments_keep_len(text)
        edits = []
        for s in ss:
            seg = text[s['op_pos']:s['dot_pos']]
            new = f'(*{seg})' if s.get('arrow') else seg
            edits.append((s['op_pos'], s['end'], new))
            if s['member'] in int_names:
                n_int += 1
                extra, why = classify_int_site(clean, s, ptr_type)
                if extra is None:
                    return dict(status='held', reason='two_objects',
                                detail=f'{rel}:{ST.line_of(text, s["op_pos"])} {s["member"]} {why}'
                                       + (f'; pointer use {pointer_site}' if pointer_site else ''))
                edits += extra
                removed += why
            elif pointer_site is None:
                pointer_site = f'{rel}:{ST.line_of(text, s["op_pos"])} {s["member"]}'
        edits.sort()
        for a, b in zip(edits, edits[1:]):
            if a[1] > b[0]:
                return dict(status='held', reason='overlapping_edits', detail=f'{rel}:{ST.line_of(text, b[0])}')
        res, pos = [], 0
        for a, b, new in edits:
            res.append(text[pos:a])
            res.append(new)
            pos = b
        res.append(text[pos:])
        out[rel] = ''.join(res)
    if not n_int:
        return run_view(trial, row, loc) if not loc.local else run_view_named(trial, row, loc)
    base = out.get(loc.rel, loc.text)
    if loc.local:
        if re.search(r'=', SP.strip_comments_keep_len(loc.text[loc.start:loc.end]).rsplit('}', 1)[1]):
            return dict(status='held', reason='initialised_declaration')
        out[loc.rel] = base[:loc.start] + '; '.join(decl_of(ptr_type, n) for n in loc.names) + ';' + base[loc.end:]
    else:
        start, end, _ = SP.find_inline_union_decl(base, loc.owner, loc.field)
        decl = decl_of(ptr_type, loc.field) + ';'
        out[loc.rel] = drop_census_comment(base[:start] + decl + base[end:], start + len(decl))
    units = trial.units(closure)
    live, differ = trial.check(out, units)
    if live is None:
        return dict(status='held', reason='no_unit_compiles')
    if differ:
        return dict(status='held', reason='ptr_int_differs', detail=f'{len(differ)} unit(s) differ, first {differ[0]}')
    ints_txt = ', '.join(sorted(int_names))
    return dict(status='retired', how=f'pointer member {keep["name"]}', texts=out, units=len(live), casts_removed=removed,
                evidence=(f'Pointer-or-integer trial: the integer member ({ints_txt}) only ever holds a pointer: its '
                          f'{n_int} access(es) are stores of a cast pointer or 0, loads cast back to a pointer or tests '
                          f'against 0; the field is declared as {keep["name"]} alone ({decl_of(ptr_type, loc.field)}), '
                          f'{removed} integer/pointer cast(s) removed, none added; all {len(live)} units that include '
                          'the declaration compile identical; union retired.'))


if __name__ == '__main__':
    raise SystemExit(main())
