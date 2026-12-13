#!/usr/bin/env python3
"""Retire scalar sign-pun unions by opposite-sign compile trial, and re-settle fields already retired.

    sign_pun_retire.py --units-tsv FILE --package NAME [--apply] [--jobs 4] [--decisions D.tsv] [--report OUT.tsv]
    sign_pun_retire.py --id include/x.h::Owner.field ... [--apply] [--decisions D.tsv]
    sign_pun_retire.py --resettle --id ID ... [--apply] [--decisions D.tsv]     (rows already retired)

For each sign-pun union `union { T0 m0; T1 m1; } field;` listed in ledger/unions.jsonl:
  1. Locate the inline union (single or multi-declarator) or `typedef union` inside its owner.
  2. Find every access of the field in the files whose include closure reaches the owning file.  A base is
     resolved by sign_trial.TypeIndex, with typedef aliases (`typedef Record Alias;`) and, for a name defined
     in several headers, the definition the file can see.  A base that cannot be resolved is refused: the
     union is held (`unresolved_base`), never rewritten.
  3. A field with no access at all has no sign evidence: it becomes padding (`u8 pad_XX[n];`, merged with
     neighbouring padding), not a guessed sign.
  4. Otherwise every access becomes a plain `base->field`, and every 8/16/32-bit value cast of either sign
     already written on the field is stripped, so a sign's count includes the casts that the other sign
     turns into identity casts.  Each declaration is then compiled with no cast; for the units that differ,
     casts to the other sign are placed on reads and pruned greedily one at a time while the unit stays
     identical (an upper bound, order dependent: not a proven minimum).  Stores stay plain (R14).
  5. The declaration that is identical with fewer value casts wins (R17).  A tie is decided only by the
     decisions file (--decisions: id, sign, source - the record the holder is a view of, or a decided twin);
     without a row the union is held (`tie_held`).  A decision whose sign needs more casts is refused.
  6. The winner's casts on whole stored values (`r->f = (T) v;`) are removal-trialled one at a time and
     dropped when the code stays identical.
  7. Every unit that includes the owning file is compiled against the cached baseline before anything is
     written; a differing unit refuses the field.  The union's `accessed as both` comment goes with it.

--resettle runs steps 2-7 on a row already retired (its field is a plain scalar now): the field is padded
when nothing uses it, flipped when the other sign is identical with fewer casts or a decision names it,
and its identity casts are dropped; a tie without a decision keeps its declared sign (`kept_tie`).
Every compile uses the recipe's compiler cell and flags (sign_trial.RecipeCompiler); --root is edited in
place and restored after each trial: use a private tree.
"""
from __future__ import annotations

import argparse
import csv
import json
from pathlib import Path
import re
import sys

HERE = Path(__file__).resolve().parent
TOOLS = HERE.parent
sys.path[:0] = [str(TOOLS), str(HERE)]

import sign_trial as ST

WIDTH_TYPES = {
    's8': ('s8', 'u8'),
    'u8': ('s8', 'u8'),
    's16': ('s16', 'u16'),
    'u16': ('s16', 'u16'),
    's32': ('s32', 'u32'),
    'u32': ('s32', 'u32'),
}

STYLE_PAIRS = {
    'signed char': ('signed char', 'unsigned char'),
    'unsigned char': ('signed char', 'unsigned char'),
    'short': ('short', 'unsigned short'),
    'unsigned short': ('short', 'unsigned short'),
    'int': ('int', 'unsigned int'),
    'unsigned int': ('int', 'unsigned int'),
    'unsigned': ('int', 'unsigned int'),
    's8': ('s8', 'u8'),
    'u8': ('s8', 'u8'),
    's16': ('s16', 'u16'),
    'u16': ('s16', 'u16'),
    's32': ('s32', 'u32'),
    'u32': ('s32', 'u32'),
}
SIZE = {'s8': 1, 'u8': 1, 's16': 2, 'u16': 2, 's32': 4, 'u32': 4}

SIGNED_CANON = {'s8', 's16', 's32'}
UNSIGNED_CANON = {'u8', 'u16', 'u32'}

LVALUE_AFTER = re.compile(r'^\s*(?:\+\+|--|(?:[+\-*/%&|^]|<<|>>)?=(?!=))')
PREINC_BEFORE = re.compile(r'(?:\+\+|--)\s*$')
ADDR_BEFORE = re.compile(r'(?<![&])&\s*$')
IDENT_CHAR = re.compile(r'[A-Za-z0-9_]')
ALIAS_TYPEDEF = re.compile(r'\btypedef\s+(?:struct\s+|union\s+)?([A-Za-z_]\w*)\s+([A-Za-z_]\w*)\s*;')
BOTH_COMMENT = re.compile(r'[ \t]*/\*\s*accessed as both\s*\*/')
# the struct census's note on a union line (how often each member type is read) or a bare offset note:
# wrong or redundant once the field is padding named by its offset
CENSUS_COMMENT = re.compile(r'[ \t]*/\*\s*(?:read as [a-z0-9 ]+ by \d+(?:,\s*[a-z0-9 ]+ by \d+)*|overlapping accesses|\+0x[0-9A-Fa-f]+)\s*\*/')
PAD_LINE = re.compile(r'^([ \t]*)(u8|unsigned char)\s+pad_([0-9A-Fa-f]+)\s*\[\s*(0[xX][0-9A-Fa-f]+|\d+)\s*\]\s*;[ \t]*$')

TRIAL_TEXT = ('existing value casts on the field stripped first, casts placed on reads and pruned greedily '
              'one at a time (an upper bound)')


def strip_comments_keep_len(text: str) -> str:
    """Replace comments with spaces/newlines of identical length so offsets stay exact."""
    def repl(m):
        s = m.group(0)
        return ''.join('\n' if ch == '\n' else ' ' for ch in s)
    return re.sub(r'/\*.*?\*/|//[^\n]*', repl, text, flags=re.S)


def member_scalar_pair(members: list[dict]) -> tuple[str, str, dict[str, str]] | None:
    """Return (signed_type, unsigned_type, {member_name: canon_type}) for a >=2-member same-width scalar sign pun."""
    if len(members) < 2:
        return None
    canons = []
    mem_canon = {}
    pair_style = None
    for m in members:
        t = ' '.join(m['type'].split())
        c = ST.CANON.get(t)
        if c is None:
            return None
        canons.append(c)
        mem_canon[m['name']] = c
        if pair_style is None and t in STYLE_PAIRS:
            pair_style = STYLE_PAIRS[t]
    if len({WIDTH_TYPES[c] for c in canons}) != 1:
        return None
    if pair_style is None:
        pair_style = WIDTH_TYPES[canons[0]]
    return pair_style[0], pair_style[1], mem_canon


def width_spellings(canon: str) -> tuple[str, ...]:
    """Every value-cast spelling of both signs of `canon`'s width."""
    signed, unsigned = WIDTH_TYPES[canon]
    return ST.SPELLINGS[signed] + ST.SPELLINGS[unsigned]


# ---------------------------------------------------------------------------------------------- type index

class _Recording(dict):
    """ids dict that also records every definition of a name (TypeIndex keeps only the first)."""

    def __init__(self, sink):
        super().__init__()
        self.sink = sink

    def setdefault(self, key, value):
        self.sink.setdefault(key, [])
        if value not in self.sink[key]:
            self.sink[key].append(value)
        return super().setdefault(key, value)


class AliasTypeIndex(ST.TypeIndex):
    """sign_trial.TypeIndex plus typedef aliases and per-file visibility.

    `typedef Record Alias;` makes Alias another name of Record.  A name defined in several headers (or as a
    record in one header and an alias in another) resolves, inside one file, to the definition that file's
    include closure reaches; records defined in a .c file are visible in that file only."""

    def __init__(self, root, parents=None):
        self.root = Path(root)
        self.all_ids: dict[str, list] = {}
        self.ids = _Recording(self.all_ids)
        self.members, self.globals = {}, {}
        texts = {}
        for path in sorted((self.root / 'include').rglob('*.h')):
            texts[path.as_posix()] = path.read_text(errors='replace')
            self.add(texts[path.as_posix()], path.as_posix())
        for origin, text in texts.items():
            self._add_aliases(text, origin)
        self.children = {}
        for target, users in (parents or {}).items():
            for user in users:
                self.children.setdefault(user, set()).add(target)
        self._closure, self._local, self._amb = {}, {}, None

    def _add_aliases(self, text, origin):
        for m in ALIAS_TYPEDEF.finditer(strip_comments_keep_len(text)):
            target, alias = m[1], m[2]
            if target == alias or target in ST.KEYWORDS:
                continue
            for ident in self.all_ids.get(target, []):
                entry = ('alias', origin, ident)
                self.all_ids.setdefault(alias, [])
                if entry not in self.all_ids[alias]:
                    self.all_ids[alias].append(entry)
                if alias not in self.ids:
                    dict.__setitem__(self.ids, alias, ident)

    def visible_closure(self, rel):
        if rel not in self._closure:
            seen, todo = {rel}, [rel]
            while todo:
                for child in self.children.get(todo.pop(), ()):
                    if child not in seen:
                        seen.add(child)
                        todo.append(child)
            self._closure[rel] = {(self.root / r).as_posix() for r in seen}
        return self._closure[rel]

    def enter(self, rel, text):
        """Point every ambiguous name at the definition `rel` can see; returns the saved entries."""
        origin = (self.root / rel).as_posix()
        if rel.endswith('.c') and rel not in self._local:
            self.add(text, origin)
            self._add_aliases(text, origin)
            self._local[rel] = True
            self._amb = None
        if self._amb is None:
            self._amb = [(name, idents) for name, idents in self.all_ids.items()
                         if len(idents) > 1 or (idents and idents[0][0] == 'alias')]
        seen = self.visible_closure(rel)
        saved = {}
        for name, idents in self._amb:
            visible = []
            for ident in idents:
                if ident[0] == 'alias':
                    if ident[1] in seen and ident[2] not in visible:
                        visible.append(ident[2])
                elif ident[0] in seen and ident not in visible:
                    visible.append(ident)
            if len(visible) == 1 and dict.get(self.ids, name) != visible[0]:
                saved[name] = dict.get(self.ids, name)
                dict.__setitem__(self.ids, name, visible[0])
        return saved

    def leave(self, saved):
        for name, ident in saved.items():
            if ident is None:
                dict.pop(self.ids, name, None)
            else:
                dict.__setitem__(self.ids, name, ident)


def _make_resolver(type_index, owner: str | None):
    if not owner:
        return None
    base_resolver = type_index.resolver(owner)
    if '.' in owner:
        return base_resolver
    nested_pat = re.compile(r'(?:->|\.)\s*' + re.escape(owner) + r'\s*$')

    def resolve(clean: str, base_start: int, base: str) -> str:
        st = base_resolver(clean, base_start, base)
        if st == 'unresolved' and nested_pat.search(base):
            return 'match'
        return st

    return resolve


# ------------------------------------------------------------------------------------- declarations

def all_owner_spans(text: str, owner: str) -> list[tuple[int, int]]:
    """All (brace_open, brace_close) spans of struct/union `owner` (typedef tail, nested field, or tag)."""
    spans: list[tuple[int, int]] = []
    seen: set[tuple[int, int]] = set()
    for tail in re.finditer(r'\}\s*' + re.escape(owner) + r'\s*;', text):
        depth, i = 0, tail.start()
        while i >= 0:
            if text[i] == '}':
                depth += 1
            elif text[i] == '{':
                depth -= 1
                if depth == 0:
                    sp = (i, tail.start())
                    if sp not in seen:
                        seen.add(sp)
                        spans.append(sp)
                    break
            i -= 1
    for head in re.finditer(r'\b(?:struct|union)\s+' + re.escape(owner) + r'\s*\{', text):
        depth, i = 0, head.end() - 1
        while i < len(text):
            if text[i] == '{':
                depth += 1
            elif text[i] == '}':
                depth -= 1
                if depth == 0:
                    sp = (head.end() - 1, i)
                    if sp not in seen:
                        seen.add(sp)
                        spans.append(sp)
                    break
            i += 1
    return spans


def enclosing_chain(clean: str, pos: int) -> list[str]:
    """Names of the structs/unions enclosing offset `pos`, outermost first (a member name for a nested
    `struct {...} name;`, the typedef or tag name at the top level)."""
    chain = []
    while True:
        depth, i = 0, pos - 1
        while i >= 0:
            if clean[i] == '}':
                depth += 1
            elif clean[i] == '{':
                if depth == 0:
                    break
                depth -= 1
            i -= 1
        if i < 0:
            return chain
        name = _enclosing_owner(clean, i + 1)
        if name is None:
            return chain
        chain.insert(0, name)
        pos = i


def nested_owner_path(text: str, owner: str, field: str, ordinal: int = 1) -> str | None:
    """For an owner name declared several times as a nested member (`struct { ... } parts;` in two unions),
    the dotted path Record.member...owner of the `ordinal`-th declaration that still holds `field` as a union;
    None when the owner is declared once or no such declaration is left."""
    clean = strip_comments_keep_len(text)
    spans = all_owner_spans(clean, owner)
    if len(spans) < 2:
        return None
    hits = []
    for span in sorted(spans):
        chain = enclosing_chain(clean, span[0])
        if chain and find_inline_union_decl(text, '.'.join(chain + [owner]), field) is not None:
            hits.append(span)
    if len(hits) < ordinal:
        return None
    chain = enclosing_chain(clean, hits[ordinal - 1][0])
    return '.'.join(chain + [owner]) if chain else None


def spans_for(clean: str, owner: str) -> list[tuple[int, int]]:
    """Spans of `owner`, or of the one nested declaration a dotted path Record.member...owner names."""
    if '.' not in owner:
        return all_owner_spans(clean, owner)
    *chain, name = owner.split('.')
    return [sp for sp in all_owner_spans(clean, name) if enclosing_chain(clean, sp[0]) == chain]


def duplicate_owner(text: str, owner: str) -> bool:
    return len(all_owner_spans(strip_comments_keep_len(text), owner)) > 1


def live_ordinal(uid: str, unions_by_id: dict) -> int:
    """Position of the row among the unions of its name still in the source: `#k` minus the earlier
    siblings (`#j`, j < k) already retired."""
    head, _, num = uid.rpartition('#')
    if not (head and num.isdigit()):
        return 1
    k = int(num)
    done = 0
    for j in range(1, k):
        sib = unions_by_id.get(head if j == 1 else f'{head}#{j}')
        if sib is not None and sib.get('status') == 'retired':
            done += 1
    return k - done


def find_inline_union_decl(text: str, owner: str, field: str) -> tuple[int, int, list[str]] | None:
    """Return (start, end, [declarator_names]) of `union [Tag] { ... } field[, ...];` inside `owner` (a name or
    a dotted path), or None."""
    clean = strip_comments_keep_len(text)
    for span in spans_for(clean, owner):
        body_start, body_end = span[0] + 1, span[1]
        i = body_start
        depth = 0
        while i < body_end:
            ch = clean[i]
            if ch == '{':
                depth += 1
                i += 1
                continue
            if ch == '}':
                depth -= 1
                i += 1
                continue
            if depth == 0 and clean.startswith('union', i):
                before_ok = (i == 0 or not IDENT_CHAR.match(clean[i - 1]))
                after_ok = (i + 5 < body_end and not IDENT_CHAR.match(clean[i + 5]))
                if before_ok and after_ok:
                    m = re.match(r'union(?:\s+[A-Za-z_]\w*)?\s*\{', clean[i:body_end])
                    if m:
                        brace_open = i + m.end() - 1
                        d = 0
                        j = brace_open
                        while j < body_end:
                            if clean[j] == '{':
                                d += 1
                            elif clean[j] == '}':
                                d -= 1
                                if d == 0:
                                    break
                            j += 1
                        if d == 0 and j < body_end:
                            tail = re.match(
                                r'\s*([A-Za-z_]\w*(?:\s*,\s*[A-Za-z_]\w*)*)\s*;',
                                clean[j + 1:body_end],
                            )
                            if tail:
                                names = [n.strip() for n in tail.group(1).split(',')]
                                if field in names:
                                    return i, j + 1 + tail.end(), names
                        i = j + 1
                        continue
            i += 1
    return None


def drop_both_comment(text: str, end: int) -> str:
    """Remove an `/* accessed as both */` comment (and the blanks before it) that follows offset `end` on its line."""
    m = BOTH_COMMENT.match(text, end)
    if m is None:
        blank = re.match(r'[ \t]*', text[end:])
        m = BOTH_COMMENT.match(text, end + blank.end()) if blank else None
        if m is None:
            return text
        return text[:end] + text[m.end():]
    return text[:end] + text[m.end():]


def replace_union_decl(text: str, owner: str, field: str, scalar_types: str | dict[str, str]) -> str:
    loc = find_inline_union_decl(text, owner, field)
    if loc is None:
        raise ValueError(f'inline union declaration not found for {owner}.{field}')
    start, end, names = loc
    if isinstance(scalar_types, str):
        decls = ' '.join(f'{scalar_types} {n};' for n in names)
    else:
        decls = ' '.join(f'{scalar_types[n]} {n};' for n in names)
    out = text[:start] + decls + text[end:]
    return drop_both_comment(out, start + len(decls))


def scalar_decl(text: str, owner: str, field: str) -> tuple[int, str]:
    """(offset of the type token, declared type) of a plain scalar member; ValueError if there is none."""
    return ST.field_declaration(text, owner, field)


def set_scalar_decl(text: str, owner: str, field: str, dtype: str) -> str:
    """The text with the scalar member's type token replaced (spelled in the declaration's style)."""
    start, declared = scalar_decl(text, owner, field)
    if ST.CANON[declared] != ST.CANON.get(dtype, dtype):
        if declared in STYLE_PAIRS:
            pair = STYLE_PAIRS[declared]
            dtype = pair[0] if ST.CANON[dtype] in SIGNED_CANON else pair[1]
        out = text[:start] + dtype + text[start + len(declared):]
    else:
        out = text
    semi = out.find(';', start)
    return drop_both_comment(out, semi + 1)


def find_typedef_union_decl(text: str, typename: str) -> tuple[int, int] | None:
    """Return (start, end) including trailing newline of `typedef union [Tag] { ... } TypeName;`."""
    clean = strip_comments_keep_len(text)
    pat = re.compile(r'\btypedef\s+union(?:\s+[A-Za-z_]\w*)?\s*\{')
    for m in pat.finditer(clean):
        brace_open = m.end() - 1
        d = 0
        j = brace_open
        while j < len(clean):
            if clean[j] == '{':
                d += 1
            elif clean[j] == '}':
                d -= 1
                if d == 0:
                    break
            j += 1
        if d == 0 and j < len(clean):
            tail = re.match(r'\s*' + re.escape(typename) + r'\s*;', clean[j + 1:])
            if tail:
                start = m.start()
                end = j + 1 + tail.end()
                line_start = text.rfind('\n', 0, start) + 1
                if text[line_start:start].strip() == '':
                    start = line_start
                if end < len(text) and text[end] == '\n':
                    end += 1
                return start, end
    return None


def find_typedef_field_decls(text: str, typename: str) -> list[dict]:
    """Find every `TypeName field[...];` member declaration inside structs/unions in `text`."""
    clean = strip_comments_keep_len(text)
    td_span = find_typedef_union_decl(text, typename)
    pat = re.compile(
        r'\b' + re.escape(typename) + r'\s+([A-Za-z_]\w*)(\s*(?:\[[^\]]*\])?)\s*;'
    )
    out = []
    for m in pat.finditer(clean):
        if td_span and td_span[0] <= m.start() < td_span[1]:
            continue
        owner = _enclosing_owner(clean, m.start())
        out.append(dict(
            start=m.start(),
            end=m.end(),
            type_end=m.start() + len(typename),
            field=m.group(1),
            suffix=m.group(2),
            owner=owner,
        ))
    return out


def _enclosing_owner(clean: str, pos: int) -> str | None:
    """Find the innermost enclosing struct/union typedef name or tag around `pos`."""
    depth = 0
    i = pos - 1
    while i >= 0:
        if clean[i] == '}':
            depth += 1
        elif clean[i] == '{':
            if depth == 0:
                d2 = 0
                j = i
                while j < len(clean):
                    if clean[j] == '{':
                        d2 += 1
                    elif clean[j] == '}':
                        d2 -= 1
                        if d2 == 0:
                            break
                    j += 1
                if d2 == 0:
                    tail = re.match(r'\s*([A-Za-z_]\w*)\s*;', clean[j + 1:])
                    if tail:
                        return tail.group(1)
                head = re.search(r'\b(?:struct|union)\s+([A-Za-z_]\w*)\s*$', clean[max(0, i - 80):i])
                if head:
                    return head.group(1)
                return None
            depth -= 1
        i -= 1
    return None


# --------------------------------------------------------------------------------------------- accesses

def find_union_member_accesses(
    text: str,
    field: str,
    member_names: tuple[str, ...],
    resolver,
) -> tuple[list[dict], list[dict]]:
    """Find every `base->field[idx].m` / `base.field[idx].m` occurrence in `text`.

    Returns (matched_sites, unresolved_sites); an unresolved base is never matched."""
    clean = strip_comments_keep_len(text)
    pat = re.compile(
        r'(->|\.)\s*' + re.escape(field) + r'(?:\s*\[[^\]]*\])*\s*(\.)\s*('
        + '|'.join(re.escape(m) for m in sorted(member_names, key=len, reverse=True))
        + r')\b'
    )
    matched, unresolved = [], []
    for m in pat.finditer(clean):
        op_pos = m.start()
        base_start = ST.base_before(clean, op_pos)
        base = clean[base_start:op_pos].strip()
        if not base:
            continue
        status = resolver(clean, base_start, base) if resolver else 'match'
        if status == 'other':
            continue
        after = clean[m.end():m.end() + 32]
        before = clean[max(0, base_start - 32):base_start]
        site = dict(
            start=base_start,
            op_pos=op_pos,
            dot_pos=m.start(2),
            end=m.end(),
            base=base,
            member=m.group(3),
            is_lvalue=bool(LVALUE_AFTER.match(after) or PREINC_BEFORE.search(before)),
            addr_taken=bool(ADDR_BEFORE.search(before)),
            status=status,
        )
        (unresolved if status == 'unresolved' else matched).append(site)
    return matched, unresolved


def scalar_sites(text: str, field: str, resolver) -> tuple[list[dict], list[dict]]:
    """Every `base->field` / `base.field[i]` access in `text` whose base resolves to the owner.

    An access followed by `.`/`->` (a member of a union still in place) is reported with its member."""
    clean = strip_comments_keep_len(text)
    pat = re.compile(r'(->|\.)\s*' + re.escape(field) + r'\b((?:\s*\[[^\]]*\])*)')
    matched, unresolved = [], []
    for m in pat.finditer(clean):
        base_start = ST.base_before(clean, m.start())
        base = clean[base_start:m.start()].strip()
        if not base:
            continue
        status = resolver(clean, base_start, base) if resolver else 'match'
        if status == 'other':
            continue
        after = clean[m.end():m.end() + 32]
        before = clean[max(0, base_start - 32):base_start]
        member = re.match(r'\s*(?:\.|->)\s*([A-Za-z_]\w*)', after)
        site = dict(
            start=base_start,
            end=m.end(),
            base=base,
            member=member[1] if member else None,
            is_lvalue=bool(LVALUE_AFTER.match(after) or PREINC_BEFORE.search(before)),
            addr_taken=bool(ADDR_BEFORE.search(before)),
            line=ST.line_of(clean, m.start()),
            status=status,
        )
        (unresolved if status == 'unresolved' else matched).append(site)
    return matched, unresolved


def rewrite_accesses(
    text: str,
    sites: list[dict],
    cast_indices: set[int],
    cast_type: str,
) -> tuple[str, list[tuple[int, str]]]:
    """Rewrite matched `base->field.m` sites to `base->field` or `(cast_type)base->field`.

    Returns (new_text, [(line_number_in_new_text, cast_type)])."""
    if not sites:
        return text, []
    ordered = sorted(enumerate(sites), key=lambda kv: kv[1]['dot_pos'])
    out = []
    pos = 0
    cast_offsets = []
    for idx, site in ordered:
        if idx in cast_indices:
            if site['start'] < pos:
                raise ValueError('overlapping cast rewrite')
            out.append(text[pos:site['start']])
            cast_offsets.append(sum(len(chunk) for chunk in out))
            out.append(f'({cast_type})')
            expr = text[site['start']:site['dot_pos']]
            if '\n' in expr:
                expr = re.sub(r'[ \t]*\n[ \t]*', ' ', expr)
            out.append(expr)
            pos = site['end']
        else:
            if site['dot_pos'] < pos:
                raise ValueError('overlapping rewrite')
            out.append(text[pos:site['dot_pos']])
            pos = site['end']
    out.append(text[pos:])
    new_text = ''.join(out)
    return new_text, [(ST.line_of(new_text, off), cast_type) for off in cast_offsets]


def insert_casts(text: str, sites: list[dict], cast_indices: set[int], cast_type: str) -> tuple[str, list[int]]:
    """Put `(cast_type)` before the chosen scalar sites (a base spanning lines is joined); returns (text, lines)."""
    out, pos, offsets = [], 0, []
    for idx in sorted(cast_indices, key=lambda i: sites[i]['start']):
        site = sites[idx]
        if site['start'] < pos:
            raise ValueError('overlapping cast placement')
        out.append(text[pos:site['start']])
        offsets.append(sum(len(chunk) for chunk in out))
        out.append(f'({cast_type})')
        expr = text[site['start']:site['end']]
        if '\n' in expr:
            expr = re.sub(r'[ \t]*\n[ \t]*', ' ', expr)
        out.append(expr)
        pos = site['end']
    out.append(text[pos:])
    new = ''.join(out)
    return new, [ST.line_of(new, off) for off in offsets]


def strip_field_casts(text: str, field: str, canon: str, resolver) -> tuple[str, list[tuple[int, int, str]]]:
    """Strip every value cast of the field's width (either sign) written on a matching access.

    Returns (text, [(cut start, cut end, cast canon)]) with the cuts in the old text's offsets."""
    spellings = width_spellings(canon)
    found = [c for c in ST.field_casts(text, spellings, field, resolver) if c[3] == 'match']
    out, last, cuts = [], 0, []
    for start, length, base, _ in found:
        if start < last:
            continue
        out.append(text[last:start])
        cast = re.match(r'\(\s*([^)]*?)\s*\)', text[start:start + length])
        end = start + length
        while end < len(text) and text[end] in ' \t':
            end += 1
        cuts.append((start, end, ST.CANON.get(' '.join(cast[1].split()), '?') if cast else '?'))
        last = end
    out.append(text[last:])
    return ''.join(out), cuts


def shift_through(offset: int, cuts: list[tuple[int, int, str]]) -> int:
    """`offset` of the old text in the text with `cuts` removed (an offset inside a cut maps to its start)."""
    delta = 0
    for start, end, _ in cuts:
        if end <= offset:
            delta += end - start
        elif start < offset:
            delta += offset - start
    return offset - delta


def unwrap_stored_group(text: str, start: int) -> str:
    """Drop the parentheses of a stored value that is one parenthesised group on one line (`= (a + b);`)."""
    if text[start:start + 1] != '(':
        return text
    close = ST.TypeIndex._group_end(text[start:])
    if close is None or not re.match(r'\s*;', text[start + close + 1:]) or '\n' in text[start:start + close]:
        return text                                 # a group over several lines is layout: left as written
    return text[:start] + text[start + 1:start + close] + text[start + close + 1:]


def tidy_store_groups(text: str, field: str, resolver) -> str:
    """Plain stores of the field whose whole value is one parenthesised group lose the parentheses."""
    clean = strip_comments_keep_len(text)
    starts = []
    for m in re.finditer(r'(?:->|\.)\s*' + re.escape(field) + r'\s*=(?!=)\s*', clean):
        base_start = ST.base_before(clean, m.start())
        base = clean[base_start:m.start()].strip()
        if base and (resolver(clean, base_start, base) if resolver else 'match') == 'match':
            starts.append(m.end())
    for start in sorted(starts, reverse=True):
        text = unwrap_stored_group(text, start)
    return text


# --------------------------------------------------------------------------------------------- compiling

class Compiler(ST.RecipeCompiler):
    """RecipeCompiler with up to four jobs, per-unit errors, and a baseline cache.

    Every change the tool keeps is byte-exact, so a unit's baseline code never changes during a run."""

    def __init__(self, root, jobs=4, build_root=None):
        super().__init__(root, build_root=build_root, jobs=2)
        self.jobs = max(1, min(int(jobs), 4))
        self.cache: dict[str, dict | None] = {}

    def compile_or_none(self, tu):
        try:
            return self.compile(tu)
        except ValueError:
            return None

    def __call__(self, tus):
        from concurrent.futures import ThreadPoolExecutor
        with ThreadPoolExecutor(self.jobs) as pool:
            out = dict(zip(tus, pool.map(self.compile_or_none, tus)))
        bad = [tu for tu, code in out.items() if code is None]
        if bad:
            raise ValueError(f'compile failed: {bad[:3]}')
        return out

    def base(self, tus):
        missing = [tu for tu in tus if tu not in self.cache]
        if missing:
            from concurrent.futures import ThreadPoolExecutor
            with ThreadPoolExecutor(self.jobs) as pool:
                self.cache.update(zip(missing, pool.map(self.compile_or_none, missing)))
        return {tu: self.cache[tu] for tu in tus}


def baseline(compiler, tus):
    """{tu: code} of the units as they stand (None: the file does not compile as a unit of its own)."""
    if hasattr(compiler, 'base'):
        return compiler.base(tus)
    out = {}
    for tu in tus:
        try:
            out.update(compiler([tu]))
        except ValueError:
            out[tu] = None
    return out


def compile_with(root: Path, compiler, texts: dict[str, str], tus: list[str], before: dict) -> list[str]:
    """Units of `tus` whose code differs from `before` with `texts` written (restored afterwards)."""
    tus = [tu for tu in tus if before.get(tu) is not None]
    if not tus:
        return []
    with ST.Edits(root) as edits:
        for rel, txt in texts.items():
            edits.write(rel, txt)
        try:
            after = compiler(tus)
        except ValueError:
            bad = []
            for tu in tus:
                try:
                    one = compiler([tu])[tu]
                except ValueError:
                    bad.append(tu)
                    continue
                if ST.diff_functions(before[tu], one):
                    bad.append(tu)
            return bad
    return [tu for tu in tus if ST.diff_functions(before[tu], after[tu])]


def closure_of(root: Path, rel: str, parents: dict) -> set[str]:
    if rel.endswith('.c'):
        return {rel}
    from layout_dependencies import consumer_paths
    return consumer_paths(root, {rel}, parents=parents) | {rel}


def closure_units(root: Path, closure: set[str]) -> list[str]:
    return sorted(rel for rel in closure if rel.endswith('.c') and (root / rel).is_file())


# ----------------------------------------------------------------------------------------- field trial

class FieldTrial:
    """The opposite-sign trial of one field over its closure.

    `texts` are the files with the field's accesses already plain (`base->field`) and its value casts
    stripped; `set_decl(text, dtype)` writes the declaration into the declaring file."""

    def __init__(self, root, compiler, decl_file, set_decl, field, resolver, texts, hints, units, site_units,
                 type_index=None, pending=None):
        self.pending = dict(pending or {})
        self.root, self.compiler, self.decl_file, self.set_decl = root, compiler, decl_file, set_decl
        self.field, self.resolver, self.texts, self.hints = field, resolver, texts, hints
        self.units, self.site_units, self.type_index = units, site_units, type_index
        self.before = baseline(compiler, units)

    def _compare(self, texts, units):
        # An earlier field of the same typedef may already be scalar in
        # this header. Its users must see their matching edits even when
        # they never mention the field currently being tried.
        return compile_with(self.root, self.compiler, {**self.pending, **texts}, units, self.before)

    def _sites(self, rel, text):
        saved = self.type_index.enter(rel, text) if self.type_index is not None else {}
        try:
            return scalar_sites(text, self.field, self.resolver)[0]
        finally:
            if self.type_index is not None:
                self.type_index.leave(saved)

    def run(self, decl_type: str, opp_type: str) -> dict:
        decl_canon = ST.CANON[decl_type]
        base = dict(self.texts)
        base[self.decl_file] = self.set_decl(base[self.decl_file], decl_type)
        sites = {rel: self._sites(rel, txt) for rel, txt in base.items()}
        reads = {rel: [i for i, s in enumerate(ss) if not s['is_lvalue'] and not s['addr_taken']]
                 for rel, ss in sites.items()}

        def build(casts):
            texts, lines = {}, []
            for rel, txt in base.items():
                chosen = casts.get(rel, set())
                if chosen:
                    txt, ls = insert_casts(txt, sites[rel], chosen, opp_type)
                    lines += [(rel, ln, opp_type) for ln in ls]
                texts[rel] = txt
            return texts, lines

        def bad_units(texts, subset):
            return self._compare(texts, subset)

        casts: dict[str, set[int]] = {}
        texts, _ = build(casts)
        bad = bad_units(texts, self.site_units)
        if bad:
            headers_with_reads = {rel for rel in base if rel.endswith('.h') and reads.get(rel)}
            files = set(bad) | headers_with_reads
            for rel in files:                       # first the reads the other member or an other-sign cast spelled
                hinted = self.hints.get(rel, {})
                casts[rel] = {i for i in reads.get(rel, [])
                              if hinted.get(sites[rel][i]['start'], set()) - {decl_canon}}
            texts, _ = build(casts)
            still = bad_units(texts, bad)
            if still:
                for rel in set(still) | headers_with_reads:
                    casts[rel] = set(reads.get(rel, []))
                texts, _ = build(casts)
                still = bad_units(texts, still)
                if still:
                    return dict(ok=False, decl_type=decl_type, casts=None, differing=still)
            for rel in sorted(casts):               # greedy pruning, one cast at a time
                check = [rel] if rel.endswith('.c') else sorted(set(self.site_units))
                for idx in sorted(casts[rel]):
                    casts[rel].discard(idx)
                    trial_texts, _ = build(casts)
                    if bad_units(trial_texts, check):
                        casts[rel].add(idx)
        texts, lines = build(casts)
        return dict(ok=True, decl_type=decl_type, casts=len(lines), cast_sites=lines, texts=texts)

    def drop_store_casts(self, result: dict) -> tuple[dict, int]:
        """Removal trial of the casts on whole stored values in the winner's texts; returns (result, dropped)."""
        texts = dict(result['texts'])
        dropped = 0
        for rel in sorted(texts):
            index = 0
            while True:
                saved = self.type_index.enter(rel, texts[rel]) if self.type_index is not None else {}
                try:
                    found = [c for c in ST.store_casts(texts[rel], self.field, self.resolver) if c[3] == 'match']
                finally:
                    if self.type_index is not None:
                        self.type_index.leave(saved)
                if index >= len(found):
                    break
                start, length = found[index][:2]
                end = start + length
                while end < len(texts[rel]) and texts[rel][end] in ' \t':
                    end += 1
                trial = dict(texts)
                trial[rel] = unwrap_stored_group(texts[rel][:start] + texts[rel][end:], start)
                check = [rel] if rel.endswith('.c') else sorted(set(self.site_units))
                if self._compare(trial, check):
                    index += 1
                else:
                    texts = trial
                    dropped += 1
        for rel in sorted(texts):                   # `r->f = (a + b);` -> `r->f = a + b;` (no code change)
            saved = self.type_index.enter(rel, texts[rel]) if self.type_index is not None else {}
            try:
                tidy = tidy_store_groups(texts[rel], self.field, self.resolver)
            finally:
                if self.type_index is not None:
                    self.type_index.leave(saved)
            if tidy != texts[rel]:
                trial = dict(texts)
                trial[rel] = tidy
                check = [rel] if rel.endswith('.c') else sorted(set(self.site_units))
                if not self._compare(trial, check):
                    texts = trial
        out = dict(result, texts=texts)
        return out, dropped

    def verify(self, texts: dict) -> list[str]:
        """Units of the whole closure that differ with `texts`."""
        return self._compare(texts, self.units)


def prepare_texts(root, field, canon, resolver, texts: dict[str, str], type_index=None,
                  union_sites: dict[str, list[dict]] | None = None,
                  mem_canon: dict[str, str] | None = None) -> tuple[dict, dict, int]:
    """Make the field's accesses plain and strip its value casts.

    Returns (texts, hints, stripped): hints[rel][base offset] = the sign canons a site was spelled with (its
    union member, or a stripped cast)."""
    out, hints, stripped = {}, {}, 0
    for rel, text in texts.items():
        pre_hint = {}
        if union_sites and union_sites.get(rel):
            ss = union_sites[rel]
            text, _ = rewrite_accesses(text, ss, set(), 'int')
            order = sorted(ss, key=lambda s: s['start'])
            # offsets move only by the removed `.m` text of earlier sites
            shift = 0
            for s in order:
                pre_hint[s['start'] - shift] = {mem_canon[s['member']]} if mem_canon else set()
                shift += s['end'] - s['dot_pos']
        saved = type_index.enter(rel, text) if type_index is not None else {}
        try:
            new, cuts = strip_field_casts(text, field, canon, resolver)
        finally:
            if type_index is not None:
                type_index.leave(saved)
        if cuts:
            # a cast sits right before its access's base: the base starts where the cut ends
            moved = {shift_through(off, cuts): set(kinds) for off, kinds in pre_hint.items()}
            for start, end, kind in cuts:
                moved.setdefault(shift_through(end, cuts), set()).add(kind)
            pre_hint = moved
        stripped += len(cuts)
        out[rel], hints[rel] = new, pre_hint
    return out, hints, stripped


# --------------------------------------------------------------------------------------------- padding

def field_offset(root: Path, compiler, decl_file: str, owner: str, field: str, units: list[str]) -> int | None:
    """Byte offset of owner.field, read from a compile (the probe is written next to a unit and removed)."""
    host = decl_file if decl_file.endswith('.c') else (units[0] if units else None)
    if host is None:
        return None
    text = (root / host).read_text(errors='replace')
    for spelled in (owner, 'struct ' + owner):
        probe_rel = str(Path(host).with_name('sign_pun_offset_probe.c'))
        body = text + f'\nconst int sign_pun_offset_probe[] = {{ (int)&((({spelled} *)0)->{field}) }};\n'
        try:
            (root / probe_rel).write_text(body)
            code = ST.RecipeCompiler.compile(compiler, probe_rel)
        except ValueError:
            continue
        finally:
            (root / probe_rel).unlink(missing_ok=True)
        for line in code.get('sign_pun_offset_probe', []):
            m = re.match(r'\s*\.word\s+(0x[0-9a-fA-F]+|\d+)', line)
            if m:
                return int(m[1], 0)
    return None


def pad_field(text: str, owner: str, field: str, offset: int, size: int) -> str:
    """Replace the scalar member by `u8 pad_XX[n];` and merge it with padding on the lines next to it."""
    start, declared = scalar_decl(text, owner, field)
    line_start = text.rfind('\n', 0, start) + 1
    line_end = text.find('\n', start)
    line_end = len(text) if line_end < 0 else line_end
    line = text[line_start:line_end]
    rest = line[start - line_start:]
    m = re.match(re.escape(declared) + r'\s+' + re.escape(field) + r'\s*;', rest)
    if m is None or line[:start - line_start].strip() or CENSUS_COMMENT.sub('', BOTH_COMMENT.sub('', rest[m.end():])).strip():
        raise ValueError(f'{owner}.{field}: not alone on its line')
    indent = line[:start - line_start]
    style = 'u8' if re.search(r'\bu8\s+pad_', text) or not re.search(r'\bunsigned char\s+pad_', text) else 'unsigned char'
    lines = text[:line_start].split('\n')[:-1], text[line_end + 1:].split('\n') if line_end < len(text) else []
    before_lines, after_lines = lines
    lo, n = offset, size
    prev = PAD_LINE.match(before_lines[-1]) if before_lines else None
    if prev and int(prev[3], 16) + int(prev[4], 0) == offset:
        lo, n = int(prev[3], 16), int(prev[4], 0) + size
        before_lines = before_lines[:-1]
        indent, style = prev[1], prev[2]
    nxt = PAD_LINE.match(after_lines[0]) if after_lines else None
    if nxt and int(nxt[3], 16) == lo + n:
        n += int(nxt[4], 0)
        after_lines = after_lines[1:]
    name = f'pad_{lo:02X}'
    new_line = f'{indent}{style} {name}[0x{n:X}];'
    return '\n'.join(before_lines + [new_line] + after_lines)


# ------------------------------------------------------------------------------------------ decisions

def load_decisions(path: Path | None) -> dict[str, dict]:
    if not path:
        return {}
    out = {}
    with path.open() as fh:
        for row in csv.DictReader((l for l in fh if not l.startswith('#')), delimiter='\t'):
            if row.get('id'):
                out[row['id']] = dict(sign=row['sign'].strip(), source=row.get('source', '').strip())
    return out


def pick(res_s: dict, res_u: dict, decision: dict | None):
    """(winner, loser, how) by fewest casts; a tie only by decision; (None, None, reason) when held."""
    if res_s['ok'] and not res_u['ok']:
        return res_s, res_u, 'only'
    if res_u['ok'] and not res_s['ok']:
        return res_u, res_s, 'only'
    if res_s['casts'] < res_u['casts']:
        return res_s, res_u, 'fewer'
    if res_u['casts'] < res_s['casts']:
        return res_u, res_s, 'fewer'
    if decision and decision['sign'] in ST.CANON.values():
        sign = decision['sign']
        win = res_s if ST.CANON[res_s['decl_type']] == sign else res_u if ST.CANON[res_u['decl_type']] == sign else None
        if win is not None:
            return win, (res_u if win is res_s else res_s), 'decision'
    return None, None, 'tie_held'


def _pick_winner(field, row, signed_type, unsigned_type, res_s, res_u, decision=None):
    """Back-compatible wrapper of pick(): (winner, loser) or (None, None) on an undecided tie."""
    win, lose, _ = pick(res_s, res_u, decision)
    return win, lose


def decision_check(decision: dict | None, res_s: dict, res_u: dict) -> str | None:
    """A decision that names the sign needing more casts, or one that fails, is refused."""
    if not decision or decision['sign'] not in ST.CANON.values():
        return None
    named = res_s if ST.CANON[res_s['decl_type']] == decision['sign'] else res_u
    other = res_u if named is res_s else res_s
    if not named['ok']:
        return 'decision_sign_fails'
    if other['ok'] and other['casts'] < named['casts']:
        return 'decision_needs_more_casts'
    return None


def _addr_required_canon(addr_taken: list[tuple], mem_canon: dict[str, str]) -> str | None:
    """If any site takes &field.<member>, require the declared sign to match all such sites."""
    if not addr_taken:
        return None
    canons = {mem_canon[m] for _, _, m in addr_taken}
    if len(canons) > 1:
        return 'CONFLICT'
    return next(iter(canons))


def _evidence(win, lose, how, decision, units, site_units, stripped, dropped, what='union retired'):
    lose_desc = f"{lose['casts']} value cast(s)" if lose['ok'] else 'not identical'
    text = (f"Opposite-sign compile trial ({TRIAL_TEXT}; {stripped} existing cast(s) stripped): declared "
            f"{win['decl_type']} needs {win['casts']} value cast(s), {lose['decl_type']} {lose_desc}")
    if how == 'decision':
        text += f"; tie decided by {decision['source']}"
    if dropped:
        text += f'; {dropped} cast(s) on stored values removed by removal trial'
    return (text + f"; trial units {len(site_units)}, all {len(units)} units that include the declaration "
            f"compile identical; {what}.")


# ---------------------------------------------------------------------------------------- one field

def settle_field(root, compiler, type_index, parents, decl_file, owner, field, resolver, decl_texts_override,
                 set_decl, canon, signed_type, unsigned_type, union_sites=None, mem_canon=None,
                 decision=None, req_canon=None):
    member_names = set(mem_canon or ())
    """Trial one field; returns a dict with status and, when settled, `texts` (not written)."""
    closure = closure_of(root, decl_file, parents)
    units = closure_units(root, closure)
    texts = {}
    for rel in sorted(closure):
        if not rel.endswith(('.c', '.h')) or not (root / rel).is_file():
            continue
        txt = decl_texts_override.get(rel) if rel in decl_texts_override else (root / rel).read_text(errors='replace')
        if rel == decl_file or re.search(r'(?:->|\.)\s*' + re.escape(field) + r'\b', txt):
            texts[rel] = txt
    if decl_file not in texts:
        texts[decl_file] = decl_texts_override.get(decl_file) or (root / decl_file).read_text(errors='replace')
    # every access, with or without a union member, through any base: unresolved refuses the field
    access, unresolved = {}, []
    for rel, txt in texts.items():
        saved = type_index.enter(rel, txt) if type_index is not None else {}
        try:
            m, u = scalar_sites(txt, field, resolver)
        finally:
            if type_index is not None:
                type_index.leave(saved)
        if m:
            access[rel] = m
        # a union still in place: an unresolved base is ours only when it selects one of the union's members
        unresolved += [(rel, s['line'], s['base']) for s in u if not member_names or s['member'] in member_names]
    if unresolved:
        return dict(status='held', reason='unresolved_base',
                    detail=f'{field}: {len(unresolved)} unresolved, first {unresolved[0]}')
    if not access:
        return dict(status='unused', units=units)
    site_units = sorted({rel for rel in access if rel.endswith('.c')})
    if any(rel.endswith('.h') for rel in access):
        site_units = sorted(set(site_units) | {tu for tu in units})
    if union_sites is not None:
        loose = sum(1 for rel, ss in access.items() for s in ss if s['member'] not in member_names)
        if loose:
            return dict(status='held', reason='whole_union_access',
                        detail=f'{field}: {loose} access(es) of the union as a whole')
    prepared, hints, stripped = prepare_texts(root, field, canon, resolver, texts, type_index, union_sites, mem_canon)
    trial = FieldTrial(root, compiler, decl_file, set_decl, field, resolver, prepared, hints, units, site_units,
                       type_index, pending=decl_texts_override)
    failed = [tu for tu in site_units if trial.before.get(tu) is None]
    if failed:
        return dict(status='failed', reason='baseline_compile_error', detail=str(failed[:3]))
    res_s = trial.run(signed_type, unsigned_type) if req_canon in (None, ST.CANON[signed_type]) else \
        dict(ok=False, decl_type=signed_type, casts=None, differing=['address_taken_sign_mismatch'])
    res_u = trial.run(unsigned_type, signed_type) if req_canon in (None, ST.CANON[unsigned_type]) else \
        dict(ok=False, decl_type=unsigned_type, casts=None, differing=['address_taken_sign_mismatch'])
    summary = dict(casts_s=res_s['casts'] if res_s['ok'] else 'fail', casts_u=res_u['casts'] if res_u['ok'] else 'fail',
                   tus=len(site_units), units=len(units), stripped=stripped)
    if not res_s['ok'] and not res_u['ok']:
        return dict(summary, status='failed', reason='both_signs_differ',
                    detail=f'{field}: s_diff={res_s.get("differing", [])[:2]} u_diff={res_u.get("differing", [])[:2]}')
    refused = decision_check(decision, res_s, res_u)
    if refused:
        return dict(summary, status='held', reason=refused, detail=f'{field}: {decision["source"]}')
    win, lose, how = pick(res_s, res_u, decision)
    if win is None:
        return dict(summary, status='held', reason='tie_held',
                    detail=f'{field}: both signs need {res_s["casts"]} value cast(s)', res_s=res_s, res_u=res_u,
                    trial=trial)
    win, dropped = trial.drop_store_casts(win)
    current = {rel: decl_texts_override.get(rel) or (root / rel).read_text(errors='replace') for rel in win['texts']}
    differ = [] if all(win['texts'][rel] == current[rel] for rel in current) else trial.verify(win['texts'])
    if differ:
        return dict(summary, status='failed', reason='closure_differs', detail=f'{field}: {differ[:3]}')
    return dict(summary, status='settled', win=win, lose=lose, how=how, dropped=dropped, trial=trial,
                site_units=site_units, units_list=units)


def _changed(texts: dict, root: Path, override: dict) -> dict:
    out = {}
    for rel, txt in texts.items():
        cur = override.get(rel)
        if cur is None:
            cur = (root / rel).read_text(errors='replace')
        if txt != cur:
            out[rel] = txt
    return out


def _pad(root, compiler, decl_file, owner, field, canon, units, text, reason, pending=None):
    before = baseline(compiler, units)
    offset = field_offset(root, compiler, decl_file, owner, field, [u for u in units if before.get(u) is not None])
    if offset is None:
        return None, 'offset_unknown'
    try:
        new = pad_field(text, owner, field, offset, SIZE[canon])
    except ValueError as exc:
        return None, str(exc)
    texts = dict(pending or {})
    texts[decl_file] = new
    differ = compile_with(root, compiler, texts, units, before)
    if differ:
        return None, f'padding_differs {differ[:3]}'
    return new, None


def settle_union(
    root: Path,
    uid: str,
    row: dict,
    unions_by_id: dict,
    type_index,
    include_parents_map: dict,
    compiler,
    apply_changes: bool = False,
    decisions: dict | None = None,
) -> dict:
    """Settle one sign-pun union (inline single/multi-declarator or typedef) by opposite-sign compile trial."""
    decisions = decisions or {}
    owner_file = row['file']
    owner = row['owner']
    field = row['path']
    if owner == field:
        return settle_typedef_union(root, uid, row, unions_by_id, type_index, include_parents_map, compiler,
                                    apply_changes, decisions)
    pair = member_scalar_pair(row.get('members', []))
    if pair is None:
        return dict(id=uid, status='skipped', reason='unsupported_members')
    signed_type, unsigned_type, mem_canon = pair
    member_names = tuple(m['name'] for m in row['members'])
    canon = ST.CANON[signed_type]
    owner_path = root / owner_file
    if not owner_path.is_file():
        return dict(id=uid, status='skipped', reason='missing_file')
    owner_text = owner_path.read_text(errors='replace')
    path = nested_owner_path(owner_text, owner, field, live_ordinal(uid, unions_by_id))
    if path is not None:
        owner = path
    loc = find_inline_union_decl(owner_text, owner, field)
    if loc is None:
        return dict(id=uid, status='skipped', reason='decl_not_found')
    decl_start, decl_end, decl_names = loc
    closure = closure_of(root, owner_file, include_parents_map)
    resolver = _make_resolver(type_index, owner)

    pending: dict[str, str] = {}
    if len(decl_names) > 1:                         # `union { ... } x, y;` -> one union per declarator first
        raw = owner_text[decl_start:decl_end]
        prefix = raw[:raw.rfind('}') + 1]
        pending[owner_file] = owner_text[:decl_start] + ' '.join(f'{prefix} {n};' for n in decl_names) + owner_text[decl_end:]
    summaries, retired_casts, total = [], [], dict(s=0, u=0, kept=0, stripped=0, dropped=0)
    all_units, all_site_units, hows = set(), set(), []
    for sub in decl_names:
        texts = {}
        for rel in sorted(closure):
            if rel.endswith(('.c', '.h')) and (root / rel).is_file():
                txt = pending.get(rel) or (root / rel).read_text(errors='replace')
                if rel == owner_file or re.search(r'(?:->|\.)\s*' + re.escape(sub) + r'\b', txt):
                    texts[rel] = txt
        union_sites, unresolved, addr = {}, [], []
        for rel, txt in texts.items():
            saved = type_index.enter(rel, txt) if hasattr(type_index, 'enter') else {}
            try:
                m, u = find_union_member_accesses(txt, sub, member_names, resolver)
            finally:
                if hasattr(type_index, 'leave'):
                    type_index.leave(saved)
            if m:
                union_sites[rel] = m
                addr += [(rel, ST.line_of(txt, s['op_pos']), s['member']) for s in m if s['addr_taken']]
            unresolved += [(rel, ST.line_of(txt, s['op_pos']), s['base']) for s in u]
        if unresolved:
            return dict(id=uid, status='held', reason='unresolved_base',
                        detail=f'{sub}: {len(unresolved)} unresolved, first {unresolved[0]}')
        req = _addr_required_canon(addr, mem_canon)
        if req == 'CONFLICT':
            return dict(id=uid, status='held', reason='address_taken',
                        detail=f'{sub}: conflicting address_taken signs, first {addr[0][0]}:{addr[0][1]}')

        def set_decl(txt, dtype, sub=sub):
            if find_inline_union_decl(txt, owner, sub) is not None:
                return replace_union_decl(txt, owner, sub, dtype)
            return set_scalar_decl(txt, owner, sub, dtype)

        res = settle_field(root, compiler, type_index if hasattr(type_index, 'enter') else None,
                           include_parents_map, owner_file, owner, sub, resolver, pending, set_decl, canon,
                           signed_type, unsigned_type, union_sites=union_sites, mem_canon=mem_canon,
                           decision=decisions.get(uid if sub == field else f'{uid}#{sub}') or decisions.get(uid),
                           req_canon=req)
        if res['status'] == 'unused':
            base = pending.get(owner_file) or owner_text
            base = replace_union_decl(base, owner, sub, signed_type)
            new, why = _pad(root, compiler, owner_file, owner, sub, canon, res['units'],
                            base, 'unused', pending)
            if new is None:
                return dict(id=uid, status='held', reason='unused_not_padded', detail=f'{sub}: {why}')
            pending[owner_file] = new
            summaries.append(f'{sub}->padding')
            hows.append('padding')
            all_units.update(res['units'])
            continue
        if res['status'] != 'settled':
            out = dict(id=uid, status=res['status'], reason=res['reason'], detail=res.get('detail', ''))
            out.update({k: res[k] for k in ('casts_s', 'casts_u', 'tus') if k in res})
            return out
        win = res['win']
        pending.update(_changed(win['texts'], root, pending))
        for k, v in (('s', res['casts_s']), ('u', res['casts_u'])):
            total[k] = total[k] + v if isinstance(total[k], int) and isinstance(v, int) else 'fail'
        total['kept'] += win['casts']
        total['stripped'] += res['stripped']
        total['dropped'] += res['dropped']
        all_units.update(res['units_list'])
        all_site_units.update(res['site_units'])
        hows.append(res['how'] if res['how'] != 'decision' else f"decision: {decisions.get(uid, {}).get('source', '')}")
        summaries.append(f'{sub}->{win["decl_type"]}({win["casts"]})')
        for rel, ln, ct in win['cast_sites']:
            retired_casts.append(f'{rel}:{ln} ({ct})' + ('' if sub == field else f' value cast of {sub}'))
        last = res
    if len(decl_names) == 1 and summaries and summaries[0].endswith('->padding'):
        evidence = (f'No access of {field} in the {len(all_units)} units that include the declaration: no sign '
                    'evidence, so the union is padding; every unit compiles identical; union retired.')
        chosen = 'padding'
    elif len(decl_names) == 1:
        evidence = _evidence(last['win'], last['lose'], last['how'], decisions.get(uid), last['units_list'],
                             last['site_units'], total['stripped'], total['dropped'])
        chosen = last['win']['decl_type']
    else:
        evidence = (f"Opposite-sign compile trial on multi-declarator union ({TRIAL_TEXT}): "
                    f"{', '.join(summaries)}; {total['stripped']} existing cast(s) stripped; total {total['kept']} "
                    f"value cast(s); trial units {len(all_site_units)}, all {len(all_units)} units that include the "
                    f"declaration compile identical; union retired.")
        chosen = ','.join(sorted({s.split('->')[1].split('(')[0] for s in summaries}))
    if apply_changes:
        for rel, txt in pending.items():
            (root / rel).write_text(txt)
            if rel.endswith('.h'):
                type_index.add(txt, (root / rel).as_posix())
    return dict(id=uid, status='retired', chosen=chosen, casts_s=total['s'], casts_u=total['u'],
                casts_kept=total['kept'], tus=len(all_site_units), units=len(all_units),
                edited_files=sorted(pending), evidence=evidence, retired_to_cast=retired_casts, how=';'.join(hows))


def settle_typedef_union(
    root: Path,
    uid: str,
    row: dict,
    unions_by_id: dict,
    type_index,
    include_parents_map: dict,
    compiler,
    apply_changes: bool = False,
    decisions: dict | None = None,
) -> dict:
    """Settle a `typedef union [Tag] { ... } TypeName;` by trialing each field of that type."""
    decisions = decisions or {}
    owner_file = row['file']
    typename = row['owner']
    pair = member_scalar_pair(row.get('members', []))
    if pair is None:
        return dict(id=uid, status='skipped', reason='unsupported_members')
    signed_type, unsigned_type, mem_canon = pair
    member_names = tuple(m['name'] for m in row['members'])
    canon = ST.CANON[signed_type]
    owner_path = root / owner_file
    if not owner_path.is_file():
        return dict(id=uid, status='skipped', reason='missing_file')
    owner_text = owner_path.read_text(errors='replace')
    if find_typedef_union_decl(owner_text, typename) is None:
        return dict(id=uid, status='skipped', reason='typedef_decl_not_found')
    closure = closure_of(root, owner_file, include_parents_map)
    decls: list[tuple[str, dict]] = []
    other_mentions: list[str] = []
    type_word_pat = re.compile(r'\b' + re.escape(typename) + r'\b')
    for rel in sorted(closure):
        p = root / rel
        if p.suffix not in ('.c', '.h') or not p.is_file():
            continue
        txt = owner_text if rel == owner_file else p.read_text(errors='replace')
        clean = strip_comments_keep_len(txt)
        if not type_word_pat.search(clean):
            continue
        file_decls = find_typedef_field_decls(txt, typename)
        td_span = find_typedef_union_decl(txt, typename) if rel == owner_file else None
        decls += [(rel, d) for d in file_decls]
        covered = [(d['start'], d['end']) for d in file_decls] + ([td_span] if td_span else [])
        for m in type_word_pat.finditer(clean):
            if not any(s <= m.start() < e for s, e in covered):
                other_mentions.append(f'{rel}:{ST.line_of(txt, m.start())}')
    if other_mentions:
        return dict(id=uid, status='held', reason='typedef_other_use',
                    detail=f'{len(other_mentions)} non-field mention(s), first {other_mentions[0]}')
    units = closure_units(root, closure)
    if not decls:
        td_span = find_typedef_union_decl(owner_text, typename)
        new_owner = owner_text[:td_span[0]] + owner_text[td_span[1]:]
        before = baseline(compiler, units)
        if compile_with(root, compiler, {owner_file: new_owner}, units, before):
            return dict(id=uid, status='failed', reason='unused_typedef_differs')
        if apply_changes:
            owner_path.write_text(new_owner)
            if owner_file.endswith('.h'):
                type_index.add(new_owner, owner_path.as_posix())
        return dict(id=uid, status='retired', chosen='unused', casts_s=0, casts_u=0, casts_kept=0, tus=0,
                    units=len(units), edited_files=[owner_file], retired_to_cast=[],
                    evidence=f'Unused sign-pun typedef {typename} had zero field declarations; removed; all '
                             f'{len(units)} units that include it compile identical.')
    pending: dict[str, str] = {}
    summaries, retired_casts, total = [], [], dict(s=0, u=0, kept=0, stripped=0)
    all_units, all_site_units = set(), set()
    for decl_file, d in decls:
        sub, sub_owner = d['field'], d['owner']
        resolver = _make_resolver(type_index, sub_owner)
        fclosure = closure_of(root, decl_file, include_parents_map)
        texts = {}
        for rel in sorted(fclosure):
            if rel.endswith(('.c', '.h')) and (root / rel).is_file():
                txt = pending.get(rel) or (root / rel).read_text(errors='replace')
                if rel == decl_file or re.search(r'(?:->|\.)\s*' + re.escape(sub) + r'\b', txt):
                    texts[rel] = txt
        union_sites, unresolved, addr = {}, [], []
        for rel, txt in texts.items():
            saved = type_index.enter(rel, txt) if hasattr(type_index, 'enter') else {}
            try:
                m, u = find_union_member_accesses(txt, sub, member_names, resolver)
            finally:
                if hasattr(type_index, 'leave'):
                    type_index.leave(saved)
            if m:
                union_sites[rel] = m
                addr += [(rel, ST.line_of(txt, s['op_pos']), s['member']) for s in m if s['addr_taken']]
            unresolved += [(rel, ST.line_of(txt, s['op_pos']), s['base']) for s in u]
        if unresolved:
            return dict(id=uid, status='held', reason='unresolved_base',
                        detail=f'{sub}: {len(unresolved)} unresolved, first {unresolved[0]}')
        req = _addr_required_canon(addr, mem_canon)
        if req == 'CONFLICT':
            return dict(id=uid, status='held', reason='address_taken',
                        detail=f'{sub}: conflicting address_taken signs, first {addr[0][0]}:{addr[0][1]}')

        def set_decl(txt, dtype, sub=sub, sub_owner=sub_owner):
            for cd in find_typedef_field_decls(txt, typename):
                if cd['field'] == sub and cd['owner'] == sub_owner:
                    return txt[:cd['start']] + dtype + txt[cd['type_end']:]
            return set_scalar_decl(txt, sub_owner, sub, dtype)

        res = settle_field(root, compiler, type_index if hasattr(type_index, 'enter') else None,
                           include_parents_map, decl_file, sub_owner, sub, resolver, pending, set_decl, canon,
                           signed_type, unsigned_type, union_sites=union_sites, mem_canon=mem_canon,
                           decision=decisions.get(f'{uid}#{sub_owner}.{sub}') or decisions.get(uid), req_canon=req)
        if res['status'] == 'unused':
            return dict(id=uid, status='held', reason='typedef_field_unused', detail=f'{sub_owner}.{sub}')
        if res['status'] != 'settled':
            out = dict(id=uid, status=res['status'], reason=res['reason'], detail=res.get('detail', ''))
            out.update({k: res[k] for k in ('casts_s', 'casts_u', 'tus') if k in res})
            return out
        win = res['win']
        pending.update(_changed(win['texts'], root, pending))
        for k, v in (('s', res['casts_s']), ('u', res['casts_u'])):
            total[k] = total[k] + v if isinstance(total[k], int) and isinstance(v, int) else 'fail'
        total['kept'] += win['casts']
        total['stripped'] += res['stripped']
        all_units.update(res['units_list'])
        all_site_units.update(res['site_units'])
        summaries.append(f'{sub}->{win["decl_type"]}({win["casts"]})')
        retired_casts += [f'{rel}:{ln} ({ct}) value cast of {sub}' for rel, ln, ct in win['cast_sites']]
    cur = pending.get(owner_file) or owner_text
    td_span = find_typedef_union_decl(cur, typename)
    if td_span is None:
        return dict(id=uid, status='failed', reason='typedef_lost_before_delete')
    td_line, removed_nl = ST.line_of(cur, td_span[0]), cur[td_span[0]:td_span[1]].count('\n')
    pending[owner_file] = cur[:td_span[0]] + cur[td_span[1]:]
    if removed_nl:
        adjusted = []
        for entry in retired_casts:
            m = re.match(r'^([^:]+):(\d+) (.*)$', entry)
            if m and m.group(1) == owner_file and int(m.group(2)) > td_line:
                adjusted.append(f'{m.group(1)}:{int(m.group(2)) - removed_nl} {m.group(3)}')
            else:
                adjusted.append(entry)
        retired_casts = adjusted
    units_all = sorted(all_units | set(units))
    before = baseline(compiler, units_all)
    differ = compile_with(root, compiler, pending, units_all, before)
    if differ:
        return dict(id=uid, status='failed', reason='final_verify_differs', detail=str(differ[:3]))
    evidence = (f"Opposite-sign compile trial on typedef {typename} ({TRIAL_TEXT}; {len(decls)} field(s): "
                f"{', '.join(summaries)}); {total['stripped']} existing cast(s) stripped; total {total['kept']} "
                f"value cast(s); trial units {len(all_site_units)}, all {len(units_all)} units that include the "
                f"declarations compile identical; typedef union retired.")
    if apply_changes:
        for rel, txt in pending.items():
            (root / rel).write_text(txt)
            if rel.endswith('.h'):
                type_index.add(txt, (root / rel).as_posix())
    chosen = ','.join(sorted({s.split('->')[1].split('(')[0] for s in summaries}))
    return dict(id=uid, status='retired', chosen=chosen, casts_s=total['s'], casts_u=total['u'],
                casts_kept=total['kept'], tus=len(all_site_units), units=len(units_all),
                edited_files=sorted(pending), evidence=evidence, retired_to_cast=retired_casts)


def resettle_retired(root, uid, row, type_index, include_parents_map, compiler, apply_changes=False,
                     decisions=None) -> dict:
    """Re-run the trial on a row whose union is already retired (the field is a plain scalar)."""
    decisions = decisions or {}
    owner_file, owner, field = row['file'], row['owner'], row['path']
    if owner == field:
        return dict(id=uid, status='skipped', reason='typedef_row_not_resettled')
    path = root / owner_file
    text = path.read_text(errors='replace')
    if duplicate_owner(text, owner):
        return dict(id=uid, status='skipped', reason='duplicate_nested_owner')
    names = [field]
    try:
        _, declared = scalar_decl(text, owner, field)
    except ValueError:
        return dict(id=uid, status='skipped', reason='decl_not_scalar')
    canon = ST.CANON[declared]
    signed_type, unsigned_type = STYLE_PAIRS.get(declared, WIDTH_TYPES[canon])
    resolver = _make_resolver(type_index, owner)
    decision = decisions.get(uid)

    def set_decl(txt, dtype):
        return set_scalar_decl(txt, owner, field, dtype)

    res = settle_field(root, compiler, type_index if hasattr(type_index, 'enter') else None, include_parents_map,
                       owner_file, owner, field, resolver, {}, set_decl, canon, signed_type, unsigned_type,
                       decision=decision)
    if res['status'] == 'unused':
        new, why = _pad(root, compiler, owner_file, owner, field, canon, res['units'], text, 'unused')
        if new is None:
            return dict(id=uid, status='held', reason='unused_not_padded', detail=why)
        if apply_changes:
            path.write_text(new)
            type_index.add(new, path.as_posix()) if owner_file.endswith('.h') else None
        return dict(id=uid, status='padded', chosen='padding', casts_s=0, casts_u=0, casts_kept=0, tus=0,
                    units=len(res['units']), edited_files=[owner_file], retired_to_cast=[],
                    evidence=(f'No access of {field} in the {len(res["units"])} units that include the declaration: '
                              'no sign evidence, so the field is padding; every unit compiles identical; union retired.'))
    if res['status'] == 'held' and res['reason'] == 'tie_held':
        # keep the declared sign, but drop the identity casts the stripped trial shows are not needed
        trial = res['trial']
        kept = res['res_s'] if ST.CANON[res['res_s']['decl_type']] == canon else res['res_u']
        other = res['res_u'] if kept is res['res_s'] else res['res_s']
        kept, dropped = trial.drop_store_casts(kept)
        if trial.verify(kept['texts']):
            return dict(id=uid, status='held', reason='tie_held', detail=res['detail'])
        changed = _changed(kept['texts'], root, {})
        if apply_changes:
            for rel, txt in changed.items():
                (root / rel).write_text(txt)
        evidence = (f"Opposite-sign compile trial ({TRIAL_TEXT}; {res['stripped']} existing cast(s) stripped): both "
                    f"signs need {kept['casts']} value cast(s); the tie is not decided (no record or twin decides it), "
                    f"the declared {kept['decl_type']} is kept; trial units {res['tus']}, all {res['units']} units that "
                    "include the declaration compile identical; union retired, sign held.")
        return dict(id=uid, status='kept_tie', chosen=kept['decl_type'], casts_s=res['casts_s'],
                    casts_u=res['casts_u'], casts_kept=kept['casts'], tus=res['tus'], units=res['units'],
                    edited_files=sorted(changed), evidence=evidence,
                    retired_to_cast=[f'{rel}:{ln} ({ct})' for rel, ln, ct in kept['cast_sites']])
    if res['status'] != 'settled':
        out = dict(id=uid, status=res['status'], reason=res['reason'], detail=res.get('detail', ''))
        out.update({k: res[k] for k in ('casts_s', 'casts_u', 'tus') if k in res})
        return out
    win = res['win']
    changed = _changed(win['texts'], root, {})
    if apply_changes:
        for rel, txt in changed.items():
            (root / rel).write_text(txt)
            if rel.endswith('.h'):
                type_index.add(txt, (root / rel).as_posix())
    status = 'flipped' if ST.CANON[win['decl_type']] != canon else ('cleaned' if changed else 'unchanged')
    return dict(id=uid, status=status, chosen=win['decl_type'], casts_s=res['casts_s'], casts_u=res['casts_u'],
                casts_kept=win['casts'], tus=len(res['site_units']), units=len(res['units_list']),
                edited_files=sorted(changed),
                evidence=_evidence(win, res['lose'], res['how'], decision, res['units_list'], res['site_units'],
                                   res['stripped'], res['dropped']),
                retired_to_cast=[f'{rel}:{ln} ({ct})' for rel, ln, ct in win['cast_sites']])


def union_in_source(root: Path, uid: str, row: dict, unions_by_id: dict | None = None) -> bool:
    """A row marked retired whose union is written in its file again (restored from history) is settled again."""
    path = root / row['file']
    if not path.is_file():
        return False
    text = path.read_text(errors='replace')
    if row['owner'] == row['path']:
        return find_typedef_union_decl(text, row['owner']) is not None
    if duplicate_owner(text, row['owner']):
        owner = nested_owner_path(text, row['owner'], row['path'], live_ordinal(uid, unions_by_id or {}))
        return owner is not None
    return find_inline_union_decl(text, row['owner'], row['path']) is not None


# ---------------------------------------------------------------------------------------------- ledger

def update_unions_ledger(ledger_path: Path, updates: dict[str, dict]) -> int:
    """Rewrite settled rows in ledger/unions.jsonl in place; return count updated."""
    if not updates:
        return 0
    lines = ledger_path.read_text().splitlines()
    out = []
    changed = 0
    for line in lines:
        if not line.strip():
            continue
        row = json.loads(line)
        upd = updates.get(row['id'])
        if upd is not None:
            row['status'] = 'retired'
            row['evidence'] = upd['evidence']
            row['retired_to_cast'] = upd['retired_to_cast']
            changed += 1
        out.append(json.dumps(row, sort_keys=True))
    ledger_path.write_text('\n'.join(out) + '\n')
    return changed


def load_ids_from_tsv(tsv_path: Path, packages: list[str]) -> list[tuple[str, str]]:
    pkg_set = set(packages)
    rows = []
    with tsv_path.open() as fh:
        for r in csv.DictReader(fh, delimiter='\t'):
            if r['package'] in pkg_set:
                rows.append((r['package'], r['site']))
    return rows


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--root', type=Path, default=TOOLS.parent)
    ap.add_argument('--id', dest='ids', nargs='*', default=[])
    ap.add_argument('--ids-file', type=Path, help='one union id per line (# comments)')
    ap.add_argument('--units-tsv', type=Path)
    ap.add_argument('--package', nargs='*', default=[])
    ap.add_argument('--skip', nargs='*', default=[], help='union ids left alone')
    ap.add_argument('--decisions', type=Path, help='TSV id, sign, source: the only way a tie is decided')
    ap.add_argument('--resettle', action='store_true', help='re-run the trial on rows already retired')
    ap.add_argument('--apply', action='store_true')
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--report', type=Path)
    ap.add_argument('--fallout', type=Path)
    args = ap.parse_args(argv)

    root = args.root.resolve()
    ledger_path = root / 'ledger/unions.jsonl'
    unions_by_id = {}
    for line in ledger_path.read_text().splitlines():
        if line.strip():
            row = json.loads(line)
            unions_by_id[row['id']] = row
    targets: list[tuple[str, str]] = []
    if args.units_tsv and args.package:
        targets.extend(load_ids_from_tsv(args.units_tsv, args.package))
    for uid in args.ids:
        targets.append(('manual', uid))
    if args.ids_file:
        targets += [('manual', l.strip()) for l in args.ids_file.read_text().splitlines()
                    if l.strip() and not l.startswith('#')]
    if not targets:
        ap.error('provide --id ..., --ids-file F or --units-tsv FILE --package P...')
    decisions = load_decisions(args.decisions)

    from layout_dependencies import include_parents
    parents = include_parents(root)
    type_index = AliasTypeIndex(root, parents)
    compiler = Compiler(root, jobs=args.jobs)

    results, ledger_updates, edited_all = [], {}, set()
    for pkg, uid in targets:
        row = unions_by_id.get(uid)
        if uid in args.skip:
            res = dict(id=uid, status='skipped', reason='skipped_by_request')
        elif row is None:
            res = dict(id=uid, status='skipped', reason='not_in_ledger')
        elif args.resettle:
            if row.get('status') != 'retired':
                res = dict(id=uid, status='skipped', reason='not_retired')
            else:
                res = resettle_retired(root, uid, row, type_index, parents, compiler, args.apply, decisions)
        elif row.get('status') == 'retired' and not union_in_source(root, uid, row, unions_by_id):
            res = dict(id=uid, status='already_retired', reason='already_retired')
        else:
            res = settle_union(root, uid, row, unions_by_id, type_index, parents, compiler,
                               apply_changes=args.apply, decisions=decisions)
        res['package'] = pkg
        results.append(res)
        if res['status'] in ('retired', 'padded', 'flipped', 'cleaned', 'kept_tie', 'unchanged'):
            ledger_updates[uid] = res
            row['status'] = 'retired'
            edited_all.update(res['edited_files'])
        print(f"{pkg}\t{res['status']}\t{uid}\t"
              f"chosen={res.get('chosen', '-')}\ts={res.get('casts_s', '-')}\tu={res.get('casts_u', '-')}\t"
              f"{res.get('reason', '')} {res.get('detail', '')}".rstrip(), flush=True)

    if args.apply and ledger_updates:
        n = update_unions_ledger(ledger_path, ledger_updates)
        print(f'Updated {n} rows in ledger/unions.jsonl; edited {len(edited_all)} files', flush=True)
    if args.report:
        args.report.parent.mkdir(parents=True, exist_ok=True)
        with args.report.open('w', newline='') as fh:
            w = csv.writer(fh, delimiter='\t')
            w.writerow(['package', 'id', 'status', 'chosen', 'casts_s', 'casts_u', 'casts_kept', 'tus', 'units',
                        'reason', 'detail'])
            for r in results:
                w.writerow([r.get('package', ''), r['id'], r['status'], r.get('chosen', ''), r.get('casts_s', ''),
                            r.get('casts_u', ''), r.get('casts_kept', ''), r.get('tus', ''), r.get('units', ''),
                            r.get('reason', ''), r.get('detail', '')])
    if args.fallout:
        args.fallout.parent.mkdir(parents=True, exist_ok=True)
        with args.fallout.open('w', newline='') as fh:
            w = csv.writer(fh, delimiter='\t')
            w.writerow(['package', 'unit', 'what_differed', 'what_was_tried'])
            for r in results:
                if r['status'] not in ('retired', 'already_retired', 'padded', 'flipped', 'cleaned', 'unchanged'):
                    w.writerow([r.get('package', ''), r['id'],
                                f"{r['status']}:{r.get('reason', '')} {r.get('detail', '')}".strip(),
                                'opposite-sign compile trial: casts stripped, placed and pruned; whole closure compiled'])
    counts = {}
    for r in results:
        counts[r['status']] = counts.get(r['status'], 0) + 1
    print('SUMMARY: total=%d %s' % (len(results), ' '.join(f'{k}={v}' for k, v in sorted(counts.items()))),
          flush=True)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
