#!/usr/bin/env python3
"""One sign per 16.16 field: census of integer-half readings, and the compile trial of one declared sign.

    fixed_sign.py census --root . (--field FILE::Owner.field ... | --ids-file F) --out OUT.tsv [--sites SITES.tsv]
    fixed_sign.py apply  --root . (--field ... | --ids-file F) --sign unsigned|signed [--apply] [--jobs 4]
                         [--report OUT.tsv]
    fixed_sign.py respell --root . --files DIR_OR_FILE ... [--apply] [--jobs 4] [--report OUT.tsv]

A record member declared `Fixed1616 field;` (include/shared/entity.h) reads its integer half as `.w.i` (signed)
or `.unsigned_parts.integer` (unsigned).  Every `base->field.m` access in the files whose include closure
reaches the record is found with the union tool's resolver (a base of another record is left alone, an
unresolved base is reported and refuses the field).

census: per field, the signed reads, unsigned reads, stores (a store carries no sign) and whole-word uses, and
with --sites one line per integer-half read: file, line, function, member, sign, context.  The context is read
from the text around the read: `eq` (== / != operand), `order` (< > <= >= operand), `copy` (the right side of a
plain assignment, nothing else), `cast` (already under a value cast), `arg` (a call argument), `arith` (other
arithmetic), `index`, `other`.  Lexical: a lead for the trial, not a verdict.

apply --sign unsigned: the member becomes `UFixed1616 field;` (same shape, integer half unsigned: `w.i` is a
u16) and `.unsigned_parts.integer` / `.unsigned_parts.fraction` become `.w.i` / `.w.frac`; a signed read
`.w.i` takes the value cast `(s16)`.  --sign signed: the member stays Fixed1616 and every unsigned read becomes
`(u16)base->field.w.i`.  Every unit that includes the declaration is compiled against a cached baseline; the
field is kept only when all compile identical, then each added value cast is removed one at a time and kept
only when its removal changes the code (a no-op cast is never kept).  --root is edited in place: a private tree.

respell: Fixed1616 keeps ONE declared sign (w.i, signed) and `unsigned_parts` leaves it.  Every
`.unsigned_parts.integer` (`.fraction`) access in the .c files under --files (the name belongs to Fixed1616 alone,
so the search is lexical and needs no resolver) is respelled per file against the file's cached baseline code:
first every access on `w.i` (`w.frac`) with no cast - a store, a copy or a comparison does not show the sign - and a
read under `(s16)` loses that cast (it is a no-op on w.i); in the functions whose code then differs, each read
takes the value cast `(u16)x.w.i` (the tree's spelling of an unsigned reading) and an `(s16)` read keeps its cast;
then each added cast is removed again, one per function per compile, and kept only when its removal changes the
code.  A compound store has no cast spelling: a function whose code differs whatever the spelling keeps its unsigned_parts
accesses and is reported (left), and so does a file none of whose units compiles alone.  The report has one line
per access: file, line, function, class (read, assign: a plain assignment, store: any other store, ucast: already
under (u16), scast: under (s16)), outcome (w, u16_cast, u16_store_cast, s16_dropped, s16_kept, left).  A plain
assignment whose function differs may take the cast on the stored value instead, `x.w.i = (u16)(v);` (a store needs
no sign; the cast keeps the computation in the unsigned type), removal-trialled like the read casts.
"""
from __future__ import annotations

import argparse
import csv
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE.parent), str(HERE)]

import sign_trial as ST  # noqa: E402
import sign_pun_retire as SP  # noqa: E402
import union_view_retire as UVR  # noqa: E402

MEMBERS = ('v', 'w', 'unsigned_parts')
SIGN_OF = {('w', 'i'): 's', ('unsigned_parts', 'integer'): 'u'}


def parse_spec(spec: str):
    rel, rest = spec.split('::', 1)
    owner, field = rest.split('.', 1)
    return rel, owner, field


def decl_span(text: str, owner: str, field: str):
    """(start, end) of `Fixed1616 field;` / `UFixed1616 field;` inside the record `owner` of text, or None."""
    clean = SP.strip_comments_keep_len(text)
    for m in re.finditer(r'\b(?:typedef\s+)?struct\s+(?:' + re.escape(owner) + r'\s*)?\{', clean):
        close = UVR._match_brace(clean, m.end() - 1)
        tail = clean[close + 1:close + 200]
        if not (re.match(r'\s*' + re.escape(owner) + r'\b', tail) or m.group(0).find(owner) >= 0):
            continue
        d = re.search(r'\b(U?Fixed1616)\s+' + re.escape(field) + r'\s*;', clean[m.end():close])
        if d:
            return m.end() + d.start(1), m.end() + d.end(1), d.group(1)
    return None


def function_at(clean: str, pos: int) -> str:
    best = ''
    for m in re.finditer(r'(?m)^[A-Za-z_][\w \t\*]*?\b([A-Za-z_]\w*)\s*\([^;{]*\)\s*\{', clean[:pos]):
        best = m.group(1)
    return best


def context_of(clean: str, start: int, end: int) -> str:
    before = clean[max(0, start - 40):start]
    after = clean[end:end + 40]
    if re.search(r'\(\s*(?:s8|u8|s16|u16|s32|u32|int|short|unsigned short|unsigned|unsigned int|long)\s*\)\s*\(*\s*$', before):
        return 'cast'
    if re.match(r'\s*(==|!=)', after) or re.search(r'(==|!=)\s*\(*\s*$', before):
        return 'eq'
    if re.match(r'\s*(<=|>=|<(?!<)|>(?!>))', after) or re.search(r'(<=|>=|(?<!<)<|(?<!>)>)\s*\(*\s*$', before):
        return 'order'
    if re.search(r'\[\s*$', before):
        return 'index'
    if re.search(r'(?<![=!<>+\-*/&|^%])=\s*$', before) and re.match(r'\s*;', after):
        return 'copy'
    if re.search(r'[(,]\s*$', before) and re.match(r'\s*[,)]', after):
        return 'arg'
    if re.search(r'[-+*/&|^%<>]\s*$', before) or re.match(r'\s*[-+*/&|^%]', after):
        return 'arith'
    return 'other'


class Field:
    def __init__(self, root, spec, parents, type_index):
        self.spec = spec
        self.rel, self.owner, self.field = parse_spec(spec)
        self.root = root
        needle = re.compile(r'(?:->|\.)\s*' + re.escape(self.field) + r'\b')
        self.closure, self.texts = UVR.closure_texts(root, self.rel, parents, needle)
        resolver = SP._make_resolver(type_index, self.owner)
        self.sites, self.unresolved, self.whole = UVR.member_sites(self.texts, type_index, self.field, MEMBERS,
                                                                   resolver)
        self.reads = []                      # (rel, site, leaf, sign)
        self.stores = 0
        self.words = 0
        for rel, ss in self.sites.items():
            clean = SP.strip_comments_keep_len(self.texts[rel])
            for s in ss:
                leaf, leaf_end = UVR.leaf_after(clean, s)
                s['leaf'], s['leaf_end'] = leaf, leaf_end
                sign = SIGN_OF.get((s['member'], leaf))
                if s['member'] == 'v':
                    self.words += 1
                elif s['is_lvalue']:
                    self.stores += 1
                elif sign:
                    self.reads.append((rel, s, leaf, sign))

    def counts(self):
        return (sum(1 for r in self.reads if r[3] == 's'), sum(1 for r in self.reads if r[3] == 'u'))


def census(args, fields):
    rows, site_rows = [], []
    for f in fields:
        s, u = f.counts()
        reading = 'none' if not (s or u) else 'both' if s and u else 'signed' if s else 'unsigned'
        rows.append([f.spec, s, u, f.stores, f.words, len(f.unresolved), reading])
        for rel, site, leaf, sign in f.reads:
            clean = SP.strip_comments_keep_len(f.texts[rel])
            site_rows.append([f.spec, rel, ST.line_of(f.texts[rel], site['op_pos']), function_at(clean, site['start']),
                              f'{site["member"]}.{leaf}', sign, context_of(clean, site['start'], site['leaf_end'])])
    with open(args.out, 'w', newline='') as fh:
        w = csv.writer(fh, delimiter='\t', lineterminator='\n')
        w.writerow(['field', 'signed_reads', 'unsigned_reads', 'stores', 'whole_word', 'unresolved', 'reading'])
        w.writerows(r[:7] for r in rows)
    if args.sites:
        with open(args.sites, 'w', newline='') as fh:
            w = csv.writer(fh, delimiter='\t', lineterminator='\n')
            w.writerow(['field', 'file', 'line', 'function', 'member', 'sign', 'context'])
            w.writerows(site_rows)
    for r in rows:
        print('\t'.join(map(str, r[:7])), flush=True)
    return 0


def respelled(f: Field, sign: str):
    """{rel: text} with the declaration and accesses respelled; and the added casts as (rel, marker index)."""
    out, casts = {}, []
    for rel, ss in f.sites.items():
        text = f.texts[rel]
        edits = []                            # (start, end, replacement)
        for s in ss:
            leaf = s['leaf']
            if s['member'] == 'unsigned_parts':
                new = {'integer': 'i', 'fraction': 'frac'}.get(leaf)
                if new is None:
                    raise ValueError(f'{rel}: unsigned_parts.{leaf}')
                if sign == 'unsigned':
                    edits.append((s['dot_pos'], s['leaf_end'], f'.w.{new}'))
                elif new == 'i' and not s['is_lvalue']:
                    edits.append((s['dot_pos'], s['leaf_end'], '.w.i'))
                    casts.append((rel, len(casts)))
                    edits.append((s['start'], s['start'], f'(u16)/*@fs{casts[-1][1]}@*/'))
                else:
                    edits.append((s['dot_pos'], s['leaf_end'], f'.w.{new}'))
            elif s['member'] == 'w' and leaf == 'i' and sign == 'unsigned' and not s['is_lvalue']:
                casts.append((rel, len(casts)))
                edits.append((s['start'], s['start'], f'(s16)/*@fs{casts[-1][1]}@*/'))
        for a, b, r in sorted(edits, key=lambda e: (e[0], e[1]), reverse=True):
            text = text[:a] + r + text[b:]
        out[rel] = text
    if sign == 'unsigned':
        base = out.get(f.rel) or (f.root / f.rel).read_text(errors='replace')
        span = decl_span(base, f.owner, f.field)
        if span is None:
            raise ValueError('declaration not found')
        out[f.rel] = base[:span[0]] + 'UFixed1616' + base[span[1]:]
    return out, casts


def apply(args, specs, make, trial):
    results = []
    for spec in specs:
        f = make(spec)                       # read after the earlier fields' edits
        if f.unresolved:
            results.append((f.spec, 'held', 'unresolved_base', f'{f.unresolved[0][0]}:{f.unresolved[0][1]}', 0))
            continue
        try:
            out, casts = respelled(f, args.sign)
        except ValueError as exc:
            results.append((f.spec, 'held', 'no_spelling', str(exc), 0))
            continue
        units = trial.units(f.closure)
        live, differ = trial.check(out, units)
        if live is None or differ:
            results.append((f.spec, 'held', 'differs', (differ or ['no unit'])[0], len(casts)))
            continue
        # removal trial: drop each added cast alone; keep it only when the code changes without it
        kept = []
        cast_text = '(s16)' if args.sign == 'unsigned' else '(u16)'
        for rel, n in casts:               # each inserted cast carries its marker comment until decided
            mark = f'{cast_text}/*@fs{n}@*/'
            trial_out = dict(out)
            trial_out[rel] = out[rel].replace(mark, '', 1)
            _, d2 = trial.check(trial_out, live)
            if d2:
                kept.append((rel, out[rel].index(mark)))
                out[rel] = out[rel].replace(mark, cast_text, 1)
            else:
                out = trial_out
        if args.apply:
            for rel, txt in out.items():
                (f.root / rel).write_text(txt)
                if rel.endswith('.h'):
                    trial.type_index.add(txt, (f.root / rel).as_posix())
        lines = [f'{rel}:{ST.line_of(out[rel], i)}' for rel, i in kept]
        results.append((f.spec, 'kept', f'{len(kept)} value cast(s)', ' '.join(lines), len(casts)))
    for r in results:
        print('\t'.join(map(str, r)), flush=True)
    if args.report:
        with open(args.report, 'w', newline='') as fh:
            w = csv.writer(fh, delimiter='\t', lineterminator='\n')
            w.writerow(['field', 'status', 'how_or_reason', 'detail', 'casts_tried'])
            w.writerows(results)
    return 0


# ------------------------------------------------------------------------------------ respell (unsigned_parts)

PARTS_RE = re.compile(r'(\.|->)\s*unsigned_parts\s*\.\s*(integer|fraction)\b')
UCAST_RE = re.compile(r'\(\s*(?:u16|unsigned\s+short(?:\s+int)?)\s*\)\s*$')
SCAST_RE = re.compile(r'\(\s*(?:s16|short(?:\s+int)?|signed\s+short(?:\s+int)?)\s*\)\s*$')
ASSIGN_AFTER = re.compile(r'\s*(?:=(?!=)|\+=|-=|\*=|/=|%=|&=|\|=|\^=|<<=|>>=|\+\+|--)')


def base_start(clean: str, op: int) -> int:
    """Start of the postfix expression that ends at `op` (the `.` or `->` before unsigned_parts)."""
    i = op
    while True:
        j = i
        while j > 0 and clean[j - 1] in ' \t\n':
            j -= 1
        if j == 0:
            return i
        c = clean[j - 1]
        if c in ')]':
            depth, k = 0, j - 1
            while k >= 0:
                if clean[k] in ')]':
                    depth += 1
                elif clean[k] in '([':
                    depth -= 1
                    if depth == 0:
                        break
                k -= 1
            i = k
            if c == ']':
                continue                                  # an index: the array expression is before it
            # a parenthesised expression or a call: a call's callee (an identifier) is before it
            m = re.search(r'[A-Za-z_]\w*\s*$', clean[:k])
            if m and not re.fullmatch(r'(?:if|while|for|switch|return|sizeof)\s*', m.group(0)):
                i = m.start()
            else:
                return i
        elif c.isalnum() or c == '_':
            m = re.search(r'[A-Za-z_]\w*$', clean[:j])
            i = m.start()
        else:
            return i
        # continue only through a member operator before this primary
        k = i
        while k > 0 and clean[k - 1] in ' \t\n':
            k -= 1
        if clean[k - 1:k] == '.' and not clean[k - 2:k - 1].isdigit():
            i = k - 1
        elif clean[k - 2:k] == '->':
            i = k - 2
        else:
            return i


def part_sites(text: str) -> list[dict]:
    """Every `.unsigned_parts.integer` / `.fraction` access of the text, with its class:
    store (assigned, incremented or address taken: no value cast possible), ucast (already under (u16)),
    scast (under (s16): a signed reading), read (anything else)."""
    clean = SP.strip_comments_keep_len(text)
    sites = []
    for m in PARTS_RE.finditer(clean):
        start = base_start(clean, m.start())
        before = clean[:start]
        after = clean[m.end():]
        pre = before.rstrip()
        address = pre.endswith('&') and not pre.endswith('&&') and \
            (not pre[:-1].rstrip() or pre[:-1].rstrip()[-1] in '(,=;{}?:!~+-*/%<>|^&[')
        if ASSIGN_AFTER.match(after) or pre.endswith(('++', '--')) or address:
            kind = 'store'
        elif m.group(2) == 'fraction':
            kind = 'store' if ASSIGN_AFTER.match(after) else 'fraction'
        elif UCAST_RE.search(before):
            kind = 'ucast'
        elif SCAST_RE.search(before):
            kind = 'scast'
        else:
            kind = 'read'
        cast = SCAST_RE.search(before) if kind == 'scast' else None
        rhs = None
        if kind == 'store' and m.group(2) == 'integer':
            a = re.match(r'\s*=(?!=)\s*', after)
            end = statement_end(clean, m.end() + a.end()) if a else None
            if end is not None:
                kind, rhs = 'assign', (m.end() + a.end(), end)
        sites.append(dict(start=start, op=m.start(), end=m.end(), op_text=m.group(1), leaf=m.group(2), kind=kind,
                          cast_start=cast.start() if cast else None, rhs=rhs, function=function_at(clean, start),
                          line=ST.line_of(text, start)))
    return sites


def statement_end(clean: str, pos: int) -> int | None:
    """Position of the `;` that ends the expression starting at pos (None: a `,` or an unbalanced bracket first)."""
    depth = 0
    for k in range(pos, len(clean)):
        c = clean[k]
        if c in '([{':
            depth += 1
        elif c in ')]}':
            depth -= 1
            if depth < 0:
                return None
        elif depth == 0 and c == ',':
            return None
        elif depth == 0 and c == ';':
            return k
    return None


# per class: the spellings tried, first the one without a new cast.  A plain assignment's other spelling is the
# value cast on the stored value, `x.w.i = (u16)(v);` (a store carries no sign; the cast keeps the value's type)
VARIANTS = {'store': ('plain',), 'ucast': ('plain',), 'fraction': ('plain',), 'scast': ('drop', 'keep'),
            'read': ('plain', 'cast'), 'assign': ('plain', 'storecast')}


def render(text: str, sites: list[dict], choice: list[str | None]) -> str:
    """The text with each site spelled as `choice[i]` (None: left as it is)."""
    edits = []
    for s, c in zip(sites, choice):
        if c is None:
            continue
        leaf = 'i' if s['leaf'] == 'integer' else 'frac'
        edits.append((s['op'], s['end'], f'{s["op_text"]}w.{leaf}'))
        if c == 'cast':
            edits.append((s['start'], s['start'], '(u16)'))
        elif c == 'drop':
            edits.append((s['cast_start'], s['start'], ''))
        elif c == 'storecast':
            a, b = s['rhs']
            edits.append((a, a, '(u16)('))
            edits.append((b, b, ')'))
    for a, b, r in sorted(edits, key=lambda e: (e[0], e[1]), reverse=True):
        text = text[:a] + r + text[b:]
    return text


def asm_names(root: Path) -> dict[str, set[str]]:
    """{C function name: the code labels it compiles to} from config/names.tsv (address name kept by ccproc)."""
    out: dict[str, set[str]] = {}
    names = root / 'config/names.tsv'
    if names.is_file():
        for line in names.read_text(errors='replace').splitlines():
            c = line.split('\t')
            if len(c) >= 3 and not line.startswith('#'):
                out.setdefault(c[2].strip(), set()).add(c[1].strip())
    return out


class PartsUnit:
    """One .c file with unsigned_parts accesses, decided against its cached baseline."""

    def __init__(self, root, rel, compiler, units, labels):
        self.root, self.rel, self.compiler, self.units, self.labels = root, rel, compiler, units, labels
        self.text = (root / rel).read_text(errors='replace')
        self.sites = part_sites(self.text)
        self.compiles = 0

    def differ(self, choice) -> set[str] | None:
        """Code labels that differ with `choice` written (None: no unit of the file compiles alone)."""
        before = SP.baseline(self.compiler, self.units)
        live = [u for u in self.units if before.get(u) is not None]
        if not live:
            return None
        out = set()
        with ST.Edits(self.root) as edits:
            edits.write(self.rel, render(self.text, self.sites, choice))
            for tu in live:
                self.compiles += 1
                try:
                    after = self.compiler.compile(tu)
                except ValueError:
                    out.add(f'<compile failed: {tu}>')
                    continue
                out |= {name.split('@')[0] for name, _ in ST.diff_functions(before[tu], after)}
        return out

    def owns(self, site, labels: set[str]) -> bool:
        fn = site['function']
        return bool(({fn} | self.labels.get(fn, set())) & labels)

    def decide(self):
        """[(site, spelling)]: spelling plain / cast / drop / keep, or None (left, with the reason in .left)."""
        n = len(self.sites)
        choice = [VARIANTS[s['kind']][0] for s in self.sites]
        d = self.differ(choice)
        if d is None:
            self.left = 'no unit compiles alone'
            return [None] * n
        if not d:
            return choice
        unknown = {x for x in d if not any(self.owns(s, {x}) for s in self.sites)}
        for i, s in enumerate(self.sites):           # the reads of the functions that differ take the cast
            if (unknown or self.owns(s, d)) and len(VARIANTS[s['kind']]) > 1 and s['kind'] != 'assign':
                choice[i] = VARIANTS[s['kind']][1]
        d = self.differ(choice)
        if d:                                         # then their plain assignments take it on the stored value
            unknown = {x for x in d if not any(self.owns(s, {x}) for s in self.sites)}
            for i, s in enumerate(self.sites):
                if (unknown or self.owns(s, d)) and s['kind'] == 'assign':
                    choice[i] = 'storecast'
            d = self.differ(choice)
        if d:                                         # these functions keep unsigned_parts: no spelling is identical
            if any(not any(self.owns(s, {x}) for s in self.sites) for x in d):
                self.left = f'differs whatever the spelling: {sorted(d)[:3]}'
                return [None] * n
            for i, s in enumerate(self.sites):
                if self.owns(s, d):
                    choice[i] = None
            self.left = f'functions differ with every spelling: {sorted(d)[:3]}'
            if self.differ(choice):
                self.left = f'differs whatever the spelling: {sorted(d)[:3]}'
                return [None] * n
        # removal trial: drop each added cast (or restore a dropped (s16)) one per function per round
        pending = ([i for i, c in enumerate(choice) if c == 'storecast'] +     # the fallback spelling goes first
                   [i for i, c in enumerate(choice) if c in ('cast', 'keep')])
        while pending:
            by_fn, this = {}, []
            for i in pending:
                if self.sites[i]['function'] not in by_fn:
                    by_fn[self.sites[i]['function']] = i
                    this.append(i)
            trial = list(choice)
            for i in this:
                trial[i] = VARIANTS[self.sites[i]['kind']][0]
            d = self.differ(trial)
            if d is None:
                break
            unknown = {x for x in d if not any(self.owns(self.sites[i], {x}) for i in this)}
            if unknown and len(this) > 1:             # unattributed difference: decide these one at a time
                for i in this:
                    t1 = list(choice)
                    t1[i] = VARIANTS[self.sites[i]['kind']][0]
                    if not self.differ(t1):
                        choice = t1
                    pending.remove(i)
                continue
            for i in this:
                if not (unknown or self.owns(self.sites[i], d)):
                    choice[i] = trial[i]
                pending.remove(i)
        if self.differ(choice):
            self.left = 'final check differs'
            return [None] * n
        return choice


def respell(args, root, parents):
    """--mode respell: every unsigned_parts access of the files respelled on w (see the module text)."""
    from concurrent.futures import ThreadPoolExecutor
    from layout_dependencies import consumer_paths
    files = []
    for f in args.files:
        p = root / f
        cands = sorted(p.rglob('*.c')) if p.is_dir() else [p]
        for c in cands:
            if 'unsigned_parts' in c.read_text(errors='replace'):
                files.append(c.relative_to(root).as_posix())
    compiler = SP.Compiler(root, jobs=1)
    labels = asm_names(root)

    def one(rel):
        units = sorted(u for u in consumer_paths(root, {rel}, parents=parents) | {rel}
                       if u.endswith('.c') and (root / u).is_file())
        unit = PartsUnit(root, rel, compiler, units, labels)
        unit.left = ''
        return unit, unit.decide()

    with ThreadPoolExecutor(max(1, min(args.jobs, 4))) as pool:
        done = list(pool.map(one, files))
    rows, totals = [], {}
    for unit, choice in done:
        if args.apply and any(c is not None for c in choice):
            (root / unit.rel).write_text(render(unit.text, unit.sites, choice))
        for s, c in sorted(zip(unit.sites, choice), key=lambda p: p[0]['start']):
            outcome = {None: 'left', 'plain': 'w', 'cast': 'u16_cast', 'drop': 's16_dropped', 'keep': 's16_kept',
                       'storecast': 'u16_store_cast'}[c]
            totals[outcome] = totals.get(outcome, 0) + 1
            rows.append([unit.rel, s['line'], s['function'], s['kind'], outcome,
                         unit.left if c is None else '', unit.compiles])
    rows.sort(key=lambda r: (r[0], r[1]))
    if args.report:
        with open(args.report, 'w', newline='') as fh:
            w = csv.writer(fh, delimiter='\t', lineterminator='\n')
            w.writerow(['file', 'line', 'function', 'class', 'outcome', 'left_reason', 'unit_compiles'])
            w.writerows(rows)
    for r in rows:
        if r[4] in ('u16_cast', 'u16_store_cast', 'left'):
            print('\t'.join(map(str, r)), flush=True)
    print('SUMMARY: files=%d %s' % (len(done), ' '.join(f'{k}={v}' for k, v in sorted(totals.items()))), flush=True)
    return 0


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('mode', choices=('census', 'apply', 'respell'))
    ap.add_argument('--files', nargs='*', default=[], help='respell: .c files or folders (searched for *.c)')
    ap.add_argument('--root', type=Path, default=HERE.parent.parent)
    ap.add_argument('--field', nargs='*', default=[])
    ap.add_argument('--ids-file', type=Path)
    ap.add_argument('--out', type=Path)
    ap.add_argument('--sites', type=Path)
    ap.add_argument('--sign', choices=('unsigned', 'signed'))
    ap.add_argument('--apply', action='store_true')
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--report', type=Path)
    ap.add_argument('--resolve-objects', action='store_true')
    args = ap.parse_args(argv)
    ST.TypeIndex.RESOLVE_OBJECTS = args.resolve_objects
    root = args.root.resolve()
    specs = list(args.field)
    if args.ids_file:
        specs += [l.split('\t')[0].strip() for l in args.ids_file.read_text().splitlines()
                  if l.strip() and not l.startswith('#')]
    from layout_dependencies import include_parents
    parents = include_parents(root)
    if args.mode == 'respell':
        if not args.files:
            ap.error('respell needs --files')
        return respell(args, root, parents)
    type_index = SP.AliasTypeIndex(root, parents)
    if args.mode == 'census':
        fields = [Field(root, s, parents, type_index) for s in specs]
        if not args.out:
            ap.error('census needs --out')
        return census(args, fields)
    if not args.sign:
        ap.error('apply needs --sign')
    trial = UVR.Trial(root, SP.Compiler(root, jobs=args.jobs), type_index, parents)
    return apply(args, specs, lambda s: Field(root, s, parents, type_index), trial)


if __name__ == '__main__':
    sys.exit(main())
