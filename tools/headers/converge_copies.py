#!/usr/bin/env python3
"""Converge placed-copy families (copy_of= rows) and drift-only same-address twins on one source text.

    converge_copies.py plan --out DIR [--only-folders P ...] [--exclude-files F ...]
    converge_copies.py run  --out DIR [--only-folders P ...] [--exclude-files F ...] [--names N ...] [--max N]
                            [--plan DIR/plan.json] [--no-prove]

The measure (tools/lint/readcounts.py) flags a name whose non-static definitions have more than one body text.  A
family clears only when every definition takes one text.  For each flagged name this tool:

  classify  copy  : the name has copy_of= rows in config/names.tsv (name_inputs.copies);
            twin  : no copy_of rows, one names.tsv address, definitions in two or more TUs (town/dungeon twins);
            refused classes (nothing written): facade (a definition file no recipe builds; decision 70),
            type_drift (a differing token is a type name; the typing packages own these), module_local_names (a copy
            spells names its own module defines, so the others cannot spell them), two_non_module_members,
            off_delta (a copy's symbol does not move with the image base), not_an_import, excluded, ...
  source    copy : the member that cannot be respelled (the only non-module member), else the names.tsv canonical;
            twin : the definition inside a native module (config/overlays/modules.json), else the dungeon side.
  apply     every other definition is replaced by the source's text (head to closing brace; the target's comment
            stays); a copy family adds the source file's missing #include lines and retargets its module's import rows
            to the source's symbols with module_copy_respell.retarget_imports (addresses kept), then drops one-line
            declarations of the retired slot names from the target's own headers when nothing else spells them.
            One family per commit (`r <r@invalid>`), every copy of the family in that commit.
  prove     after all families are committed: tools/typing/tu_identity.py roundtrip --proof tu from the run's base
            (twin TUs must be raw-identical); for every retargeted module, the module gate before (on the base,
            built before any edit) and after: both MATCH, and the two gcc streams (module.s) differ only in
            relocation operands that resolve, through each side's import rows, to the same address.
            A family that fails is reverted with `git revert` and written to DIR/refused.tsv with its diff class.
Outputs in DIR: plan.json/plan.tsv, applied.tsv (family, commit), refused.tsv, sweep_claims.tsv, prove/.
Drift: the run stops (exit 3) when the tracked tree is dirty, or when --plan is given and a planned family's
definition bodies differ from the plan's (re-plan on the new master first).
"""
from __future__ import annotations

import argparse
import collections
import csv
import difflib
import json
import re
import sqlite3
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve()
TOKEN = re.compile(r'[A-Za-z_]\w*|0[xX][0-9A-Fa-f]+|\d+|\S')
ADDR_SYM = re.compile(r'^(?:D|func)_([0-9A-Fa-f]{8})$')
COMMENT_OR_STRING = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]+"([^"]+)"[^\n]*\n', re.M)
BUILTIN = {'s8', 'u8', 's16', 'u16', 's32', 'u32', 's64', 'u64', 'int', 'char', 'short', 'long', 'unsigned', 'signed',
           'void', 'f32', 'volatile', 'const', 'register'}
AUTHOR = ['-c', 'user.name=r', '-c', 'user.email=r@invalid']
CAST = re.compile(r'\(\s*(?:const\s+|volatile\s+|struct\s+|union\s+|unsigned\s+|signed\s+)*[A-Za-z_]\w*\s*(?:\*\s*)+\)')


def pointer_casts(text):
    """Pointer casts by spelling and operand kind (a cast of a literal address is not the same cast as one of
    an expression: census fixed_ram_address vs integer_cast_of_pointer)."""
    code = blank(text)
    out = collections.Counter()
    for m in CAST.finditer(code):
        nxt = code[m.end():].lstrip()[:1]
        kind = 'lit' if nxt.isdigit() else {'&': 'addr', '(': 'expr', '*': 'deref', '-': 'lit'}.get(nxt, 'id')
        out[(re.sub(r'\s+', '', m.group(0)), kind)] += 1
    return out


def adds_cast(source_body, target_body):
    """True when the source text spells a pointer cast the target does not (multiset: no new cast, not only no
    more casts)."""
    return bool(pointer_casts(source_body) - pointer_casts(target_body))


class Refuse(Exception):
    def __init__(self, cls, detail=''):
        super().__init__('%s: %s' % (cls, detail))
        self.cls, self.detail = cls, detail


def blank(text):
    """Same-length text with comments and string/char contents blanked (newlines kept), so offsets map back."""
    def sub(m):
        s = m[0]
        if s[0] in '"\'':
            return s[0] + ' ' * (len(s) - 2) + s[-1]
        return ''.join(c if c == '\n' else ' ' for c in s)
    out = COMMENT_OR_STRING.sub(sub, text)
    # preprocessor lines take no part in a definition
    return re.sub(r'^[ \t]*#[^\n]*', lambda m: ' ' * len(m[0]), out, flags=re.M)


def def_span(text, name):
    """(start, end) of the one non-static definition of name in text: head start to just past the closing brace."""
    code = blank(text)
    hits = []
    for m in re.finditer(r'\b%s\s*\(' % re.escape(name), code):
        depth, i = 0, m.end() - 1
        while i < len(code):
            if code[i] == '(':
                depth += 1
            elif code[i] == ')':
                depth -= 1
                if depth == 0:
                    break
            i += 1
        j = i + 1
        while j < len(code) and code[j].isspace():
            j += 1
        if j >= len(code) or code[j] != '{':
            continue
        begin = max(code.rfind(c, 0, m.start()) for c in ';{}') + 1
        head = code[begin:m.start()]
        if '=' in head or '(' in head:
            continue
        while begin < len(code) and code[begin].isspace():
            begin += 1
        depth, k = 0, j
        while k < len(code):
            if code[k] == '{':
                depth += 1
            elif code[k] == '}':
                depth -= 1
                if depth == 0:
                    break
            k += 1
        if re.search(r'\bstatic\b', head):
            continue
        hits.append((begin, k + 1))
    if len(hits) != 1:
        raise Refuse('definition_not_unique', '%s has %d definitions in the file' % (name, len(hits)))
    return hits[0]


def tokens(text):
    return TOKEN.findall(blank(text))


class Tree:
    def __init__(self, root):
        self.root = Path(root).resolve()
        sys.path[:0] = [str(self.root / 'tools/lint'), str(self.root / 'tools/build'), str(self.root / 'tools/headers')]
        import readcounts as RC
        import name_inputs as NI
        self.RC, self.NI = RC, NI
        names_tsv = self.root / 'config/names.tsv'
        self.table = NI.table(names_tsv)          # readable -> old symbol
        self.copies = NI.copies(names_tsv)
        self.evidence = collections.defaultdict(list)   # name -> [(addr, evidence)]
        for line in names_tsv.read_text().splitlines():
            cols = line.split('\t')
            if len(cols) >= 4 and cols[0].startswith('0x'):
                self.evidence[cols[2]].append((int(cols[0], 16), cols[3]))
        manifest = json.loads((self.root / 'config/overlays/modules.json').read_text())
        self.modules = {m['key']: m for m in manifest['modules']}
        self.module_of = {}
        for m in manifest['modules']:
            for src in {m['source'], *(a['source'] for a in m['members'])}:
                self.module_of.setdefault(src, set()).add(m['key'])
        db = self.root / 'build/codemap.db'
        self.db = sqlite3.connect('file:%s?mode=ro' % db, uri=True) if db.exists() else None
        self.defs = collections.defaultdict(list)
        self.file_tokens = {}
        self.includes = {}
        self.type_names = set()
        for p in RC.source_paths(self.root):
            rel = p.relative_to(self.root).as_posix()
            text = p.read_text(errors='replace')
            f = RC.file_facts(text, rel.endswith('.c'), rel)
            for name, line, kind, head, params, static, body in f['decls']:
                if kind == 'def' and not static:
                    self.defs[name].append((rel, line, body))
            code = blank(text)
            self.file_tokens[rel] = set(re.findall(r'[A-Za-z_]\w*', code))
            self.includes[rel] = INCLUDE.findall(text)
            self.type_names.update(re.findall(r'\btypedef\b[^;{]*?(\w+)\s*;', code))
            self.type_names.update(re.findall(r'\btypedef\b[^;]*\}\s*(\w+)\s*;', code))
            self.type_names.update(re.findall(r'\b(?:struct|union|enum)\s+(\w+)', code))

    def flagged(self):
        return {n: v for n, v in self.defs.items() if len(v) > 1 and len({b for _, _, b in v}) > 1}

    def lower(self, tok):
        return self.table.get(tok, tok)

    def built(self, rel):
        if self.db is None:
            return True
        return self.db.execute('select 1 from recipe where source=? limit 1', (rel,)).fetchone() is not None

    def module(self, rel):
        keys = self.module_of.get(rel, set())
        return next(iter(keys)) if len(keys) == 1 else None

    def address(self, name, rel):
        """The address of name's definition in rel: the names.tsv row whose evidence cites rel, else the module member."""
        rows = [a for a, ev in self.evidence.get(name, [])
                if (re.search(r'(?:src|include)/[^\s:;,()]+', ev) or [None])[0] == rel]
        if len(set(rows)) == 1:
            return rows[0]
        key = self.module(rel)
        if key and len(self.modules[key]['members']) == 1:
            return self.modules[key]['members'][0]['vma']
        return None


def read(root, rel):
    return (root / rel).read_text(errors='surrogateescape')


def pairs_between(src_text, tgt_text):
    """Aligned differing token pairs (one-to-one replaces) and whether any other drift exists."""
    a, b = tokens(src_text), tokens(tgt_text)
    out, other = [], 0
    for op, i1, i2, j1, j2 in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
        if op == 'equal':
            continue
        if op == 'replace' and i2 - i1 == j2 - j1:
            out += list(zip(a[i1:i2], b[j1:j2]))
        else:
            other += 1
            out += [(x, None) for x in a[i1:i2]] + [(None, y) for y in b[j1:j2]]
    return out, other


def fam_skip_sources(args, name):
    return args.skip_sources.get(name, ())


def classify(tree, name, defs, args):
    files = [rel for rel, _, _ in defs]
    if len(set(files)) != len(files):
        raise Refuse('same_file_twice', ' '.join(files))
    for rel in files:
        if any(rel == x or rel.startswith(x.rstrip('/') + '/') for x in args.exclude_files):
            raise Refuse('excluded', rel)
        if args.only_folders and not any(rel.startswith(x.rstrip('/') + '/') for x in args.only_folders):
            raise Refuse('outside_folders', rel)
    unbuilt = [rel for rel in files if not tree.built(rel)]
    if unbuilt:
        raise Refuse('facade', 'no recipe builds %s (decision 70: the facade owner)' % ' '.join(unbuilt))
    root = tree.root
    texts = {rel: read(root, rel) for rel in files}
    spans = {rel: def_span(texts[rel], name) for rel in files}
    body = {rel: texts[rel][s:e] for rel, (s, e) in spans.items()}
    kind = 'copy' if name in tree.copies else 'twin'
    fam = dict(name=name, kind=kind, files=files, bodies={rel: b for rel, _, b in defs})
    if kind == 'twin':
        addrs = {a for a, _ in tree.evidence.get(name, [])}
        if not addrs and not args.class_of.get(name, '').startswith('a_twin'):
            raise Refuse('address_unknown', '%s has no names.tsv address and no twin class' % name)
        if len(addrs) > 1:
            raise Refuse('not_same_address', '%s has %d names.tsv addresses' % (name, len(addrs)))
        # candidate sources: the module-text side first, then the dungeon side, then the rest (stable order)
        order = sorted(files, key=lambda rel: (not tree.module(rel), not rel.startswith('src/dungeon/'), rel))
        for rel in order:
            for other in files:
                if other == rel:
                    continue
                pairs, _ = pairs_between(body[rel], body[other])
                typed = sorted({t for p in pairs for t in p if t and t in tree.type_names and t not in BUILTIN})
                if typed:
                    raise Refuse('type_drift', 'type names differ: ' + ' '.join(typed[:6]))
        # paired names that resolve (names.tsv) to two different addresses: one text cannot serve both images
        for rel in files[1:]:
            pairs, _ = pairs_between(body[files[0]], body[rel])
            for s_tok, t_tok in pairs:
                if not s_tok or not t_tok or s_tok == t_tok:
                    continue
                sa, ta = ADDR_SYM.match(tree.lower(s_tok)), ADDR_SYM.match(tree.lower(t_tok))
                if sa and ta and sa[1].upper() != ta[1].upper():
                    raise Refuse('data_address_differs', '%s (%s) / %s (%s): one name cannot serve both images' % (
                        s_tok, tree.lower(s_tok), t_tok, tree.lower(t_tok)))
        # no new pointer cast: a source whose text would add one to any target is not a candidate
        ok = [rel for rel in order if not any(adds_cast(body[rel], body[o]) for o in files if o != rel)]
        if not ok:
            raise Refuse('adds_pointer_cast', 'every candidate source adds a pointer cast to another definition')
        skip = set(fam_skip_sources(args, name))
        ok = [rel for rel in ok if rel not in skip]
        if not ok:
            raise Refuse('no_source_left', 'every candidate source was tried')
        source = ok[0]
        fam.update(source=source, targets=[rel for rel in files if rel != source], retarget={},
                   includes={rel: [inc for inc in INCLUDE.findall(texts[source]) if inc not in set(INCLUDE.findall(texts[rel]))]
                             for rel in files if rel != source} if name in args.twin_includes else {},
                   alternatives=ok[1:])
        return fam
    # copy family
    non_module = [rel for rel in files if not tree.module(rel)]
    addr = {rel: tree.address(name, rel) for rel in files}
    if any(v is None for v in addr.values()):
        raise Refuse('address_unknown', ' '.join(rel for rel, v in addr.items() if v is None))
    if len(non_module) > 1:
        raise Refuse('two_non_module_members', ' '.join(non_module))
    canonical = int(tree.copies[name]['canonical'][-8:], 16)
    source = non_module[0] if non_module else next((rel for rel in files if addr[rel] == canonical), sorted(files)[0])
    if any(adds_cast(body[source], body[o]) for o in files if o != source):
        raise Refuse('adds_pointer_cast', '%s spells a pointer cast another copy does not' % source)
    retarget, includes, adds = {}, {}, {}
    src_incs = INCLUDE.findall(texts[source])
    for rel in files:
        if rel == source:
            continue
        key = tree.module(rel)
        m = tree.modules[key]
        imports = {d['symbol']: d for d in m['imports']}
        local = {a['function'] for a in m['members']}
        delta = addr[rel] - addr[source]
        mapping = {}
        pairs, _ = pairs_between(body[source], body[rel])
        for s_tok, t_tok in pairs:
            if s_tok is None or t_tok is None or not re.match(r'[A-Za-z_]', s_tok) or not re.match(r'[A-Za-z_]', t_tok):
                continue
            s_sym, t_sym = tree.lower(s_tok), tree.lower(t_tok)
            if s_sym == t_sym:
                continue
            sa, ta = ADDR_SYM.match(s_sym), ADDR_SYM.match(t_sym)
            if not ta and not sa:
                if (t_tok in tree.type_names or s_tok in tree.type_names) and not {s_tok, t_tok} <= BUILTIN:
                    raise Refuse('type_drift', '%s / %s' % (s_tok, t_tok))
                continue                                   # local names: text drift, the proof decides
            if not ta:
                raise Refuse('module_local_names', '%s spells %s, no address symbol' % (rel, t_tok))
            if not sa:
                raise Refuse('module_local_names', '%s spells %s, no address symbol' % (source, s_tok))
            if t_sym in local:
                raise Refuse('module_member_symbol', '%s defines %s' % (key, t_sym))
            if t_sym not in imports:
                raise Refuse('not_an_import', '%s does not import %s' % (key, t_sym))
            if int(ta[1], 16) - int(sa[1], 16) not in (delta, 0):     # moves with the image, or one resident address
                raise Refuse('off_delta', '%s -> %s is not the image delta %#x' % (t_sym, s_sym, delta & 0xFFFFFFFF))
            if imports[t_sym]['kind'] == 'runtime_data':
                raise Refuse('runtime_storage', t_sym)
            if mapping.get(t_sym, s_sym) != s_sym:
                raise Refuse('ambiguous_symbol', t_sym)
            mapping[t_sym] = s_sym
        # the source's symbols that the target module must spell are its imports' retargets only: a source
        # address symbol with no pair in the target and no import or member of the target module is refused here,
        # before any proof (the module gate would fail on the import inventory)
        have = set(imports) - set(mapping) | set(mapping.values()) | local
        for tok in set(re.findall(r'[A-Za-z_]\w*', blank(body[source]))):
            sym = tree.lower(tok)
            if ADDR_SYM.match(sym) and sym not in have and tok not in have:
                mine = {tree.lower(x) for x in re.findall(r'[A-Za-z_]\w*', blank(body[rel]))}
                if sym not in mine:
                    if not getattr(args, 'add_imports', False) or not sym.startswith('D_'):
                        raise Refuse('unpaired_source_symbol', '%s spells %s (%s); %s neither imports nor pairs it' % (
                            source, tok, sym, key))
                    # --add-imports: the target module imports the source's data symbol at the image delta
                    adds.setdefault(key, []).append((sym, (int(sym[2:], 16) + delta) & 0xFFFFFFFF))
        retarget[key] = mapping
        have = set(INCLUDE.findall(texts[rel]))
        includes[rel] = [inc for inc in src_incs if inc not in have]
    fam.update(source=source, targets=[rel for rel in files if rel != source], retarget=retarget, adds=adds,
               includes=includes, addresses={rel: '0x%08X' % a for rel, a in addr.items()})
    return fam


def apply(tree, fam):
    """Edit the tree for one family; returns the changed paths."""
    root, name = tree.root, fam['name']
    src_text = read(root, fam['source'])
    s, e = def_span(src_text, name)
    new_def = src_text[s:e]
    changed = {}
    retired = set()
    for rel in fam['targets']:
        text = read(root, rel)
        ts, te = def_span(text, name)
        old_tokens = set(re.findall(r'[A-Za-z_]\w*', blank(text[ts:te])))
        text = text[:ts] + new_def + text[te:]
        adds = fam.get('includes', {}).get(rel, [])
        if adds:
            last = list(INCLUDE.finditer(text))
            at = last[-1].end() if last else 0
            text = text[:at] + ''.join('#include "%s"\n' % inc for inc in adds) + text[at:]
        changed[rel] = text
        retired |= old_tokens - set(re.findall(r'[A-Za-z_]\w*', blank(new_def)))
    if fam['kind'] == 'copy' and any(fam['retarget'].values()):
        sys.path.insert(0, str(root / 'tools/headers'))
        import module_copy_respell as MCR
        changed.update(MCR.retarget_imports(root, {k: v for k, v in fam['retarget'].items() if v}))
    if fam.get('adds'):
        sys.path.insert(0, str(root / 'tools/headers'))
        import module_copy_respell as MCR
        for rel, text in changed.items():           # add on top of the retargeted rows
            if rel.endswith('.json') or rel.endswith('.jsonl'):
                (root / rel).write_text(text)
        try:
            changed.update(MCR.add_imports(root, fam['adds']))
        except ValueError as e:
            for rel in [r for r in changed if r.endswith(('.json', '.jsonl'))]:
                (root / rel).write_text(git(root, 'show', 'HEAD:' + rel))
            raise Refuse('add_import', str(e))
    # one-line declarations of retired slot names in the targets' own headers, when no other file spells them
    if fam['kind'] == 'copy':
        users = collections.Counter()
        for rel, toks in tree.file_tokens.items():
            if rel in changed:
                toks = set(re.findall(r'[A-Za-z_]\w*', blank(changed[rel])))
            for t in retired & toks:
                users[t] += 1
        for rel in fam['targets']:
            for inc in INCLUDE.findall(changed[rel]):
                hrel = 'include/' + inc
                if not (root / hrel).exists():
                    continue
                key = tree.module(rel)
                if key is None or hrel not in tree.modules[key]['headers']:
                    continue                      # only the target module's own contract header
                htext = changed.get(hrel, read(root, hrel))
                lines = htext.splitlines(keepends=True)
                keep = []
                for line in lines:
                    toks = set(re.findall(r'[A-Za-z_]\w*', blank(line)))
                    dead = [t for t in toks & retired if users[t] == 1 and (ADDR_SYM.match(tree.lower(t)))]
                    if dead and line.rstrip().endswith(';') and not line.lstrip().startswith(('#', '/*', 'typedef')):
                        continue
                    keep.append(line)
                if len(keep) != len(lines):
                    changed[hrel] = ''.join(keep)
    if not getattr(tree, 'no_decls', False):
        try:
            fam['owner_header'] = declare_once(tree, name, fam['files'], home_of(tree, name, fam['files'], fam['source']), changed)
        except Refuse as r:
            fam['owner_header'] = 'none: %s %s' % (r.cls, r.detail)
    for rel, text in changed.items():
        (root / rel).write_text(text, errors='surrogateescape')
    return sorted(changed)


DECL_LINE = r'^[ \t]*(?:extern[ \t]+)?[A-Za-z_][^;{}()=#\n]*?\b%s[ \t]*\([^;{}]*\)[ \t]*;[ \t]*(?:/\*[^\n]*\*/)?[ \t]*\n'


def home_of(tree, name, files, source):
    """The home definition of a converged family: the module-text side, else the canonical
    copy (names.tsv copy_of canonical address), else the file the names.tsv row's evidence cites first, else the
    convergence source."""
    mods = [rel for rel in files if tree.module(rel)]
    if len(mods) == 1:
        return mods[0]
    if name in tree.copies:
        non_module = [rel for rel in files if not tree.module(rel)]
        if len(non_module) == 1:
            return non_module[0]
        canonical = int(tree.copies[name]['canonical'][-8:], 16)
        hit = [rel for rel in files if tree.address(name, rel) == canonical]
        if len(hit) == 1:
            return hit[0]
    for _, ev in tree.evidence.get(name, []):
        m = re.search(r'src/[^\s:;,()]+', ev)
        if m and m.group(0) in files:
            return m.group(0)
    return source


def resolve_include(root, rel, inc):
    if (root / 'include' / inc).exists():
        return 'include/' + inc
    local = (Path(rel).parent / inc).as_posix()
    if (root / local).exists():
        return local
    return None


def closure(tree, rel, text_of, memo):
    """Headers (repo paths) in the include closure of rel, with the current (possibly edited) texts."""
    if rel in memo:
        return memo[rel]
    memo[rel] = set()
    out = set()
    for inc in INCLUDE.findall(text_of(rel)):
        h = resolve_include(tree.root, rel, inc)
        if h:
            out.add(h)
            out |= closure(tree, h, text_of, memo)
    memo[rel] = out
    return out


def file_scope_decls(text, pat, name=None):
    """Spans of one-line prototypes of the name at file scope (brace depth 0); with name, also a prototype that
    follows other declarations on the same line (`struct A; struct B; void name(...);`): only its own segment."""
    code = blank(text)
    out = []
    for m in pat.finditer(text):
        if code[:m.start()].count('{') - code[:m.start()].count('}') == 0 and not text[m.start()].isspace():
            out.append((m.start(), m.end()))
    if name:
        seg = re.compile(r'(?<=;)[ \t]*(?:extern[ \t]+)?[A-Za-z_][^;{}()=#\n]*?\b%s[ \t]*\([^;{}]*\)[ \t]*;' % re.escape(name))
        for m in seg.finditer(text):
            ls = text.rfind('\n', 0, m.start()) + 1
            if (code[:m.start()].count('{') - code[:m.start()].count('}') == 0 and not text[ls].isspace()
                    and not any(a <= m.start() < b for a, b in out)):
                out.append((m.start(), m.end()))
    return sorted(out)


PROTO = re.compile(r'^[ \t]*(?:extern[ \t]+)?[A-Za-z_][^;{}()=#\n]*?\b(\w+)[ \t]*\(([^;{}()]*(?:\([^;{}()]*\)[^;{}()]*)*)\)[ \t]*;', re.M)


def arity_of(inner):
    inner = inner.strip()
    return 0 if inner in ('', 'void') else inner.count(',') + 1 - inner.count('(') * 0


def declare_once(tree, name, files, home, changed, log=None):
    """One declaration per name, in the owning folder header of the home definition (definition of done: types once;
    decision 74).  Every other one-line prototype of the name in a header goes; each .c file that spells the name and
    would lose its prototype includes the owner header instead (a cross-folder include; never a per-function header);
    file-scope prototypes of the name in .c files that see the owner header go (local_redeclaration).  Returns the
    owner header, or raises Refuse."""
    root = tree.root
    pat = re.compile(DECL_LINE % re.escape(name), re.M)
    final, changed = changed, dict(changed)        # nothing reaches the caller's edits unless the step completes

    def text_of(rel):
        return changed[rel] if rel in changed else read(root, rel)
    headers = [rel for rel in tree.file_tokens if rel.endswith('.h') and name in tree.file_tokens[rel]
               and pat.search(text_of(rel))]
    def arity(decl):
        inner = decl[decl.index('(') + 1:decl.rindex(')')].strip()
        return 0 if inner in ('', 'void') else inner.count(',') + 1
    htext = text_of(home)
    hs_, he_ = def_span(htext, name)
    want = arity(htext[hs_:htext.index('{', hs_)])
    local = [rel for rel, toks in tree.file_tokens.items() if rel.endswith('.c') and name in toks]
    def ptypes(decl):
        inner = decl[decl.index('(') + 1:decl.rindex(')')]
        out = []
        for p_ in inner.split(','):
            p_ = re.sub(r'/\*.*?\*/', '', p_).strip()
            toks = re.findall(r'[A-Za-z_]\w*|\*|\[\]', p_)
            if len(toks) > 1 and re.match(r'[A-Za-z_]', toks[-1]) and toks[-1] not in BUILTIN | {'void', 'const'}:
                toks = toks[:-1]                  # drop the parameter name
            out.append(' '.join(t_ for t_ in toks if t_ not in ('struct', 'const', 'register')))
        return out
    want_types = ptypes(htext[hs_:htext.index('{', hs_)])
    for h in headers + local:
        for m in pat.finditer(text_of(h)):
            if arity(m.group(0)) != want:
                raise Refuse('signature_differs', '%s declares %s with %d parameters, the definition has %d' % (
                    h, name, arity(m.group(0)), want))
            if ptypes(m.group(0)) != want_types:
                raise Refuse('signature_differs', '%s declares %s(%s), the definition has (%s)' % (
                    h, name, ', '.join(ptypes(m.group(0))), ', '.join(want_types)))
    memo = {}
    seen = closure(tree, home, text_of, memo)
    cands = [h for h in headers if h in seen]
    folder = 'include/' + Path(home).parent.as_posix().replace('src/', '', 1) + '/'
    if not cands:
        cands = [h for h in headers if h.startswith(folder)]
    if cands:
        cands.sort(key=lambda h: (('owned by ' + home) not in text_of(h), not h.startswith(folder), h))
        owner = cands[0]
    else:
        # the home sees no prototype: the declaration moves into the home's existing folder header (the one that
        # names the home as its owner, else the nearest folder header the home includes); never a new header
        hs = [h for h in seen if h.startswith(folder) or h == folder.rstrip('/') + '.h']
        hs.sort(key=lambda h: (('owned by ' + home) not in text_of(h), h.count('/'), h))
        if not hs:
            raise Refuse('no_owner_header', '%s includes no folder header to declare %s in' % (home, name))
        owner = hs[0]
        text = text_of(home)
        s, e = def_span(text, name)
        head = text[s:text.index('{', s)].rstrip()
        head = re.sub(r'\s+', ' ', re.sub(r'/\*.*?\*/', '', head, flags=re.S)).strip()
        if '(' not in head or head.endswith(')') is False:
            raise Refuse('no_owner_header', 'cannot spell the prototype of %s' % name)
        htext = text_of(owner)
        m = list(re.finditer(r'^#endif', htext, re.M))
        at = m[-1].start() if m else len(htext)
        changed[owner] = htext[:at].rstrip('\n') + '\n\n' + head + ';\n\n' + htext[at:]
        headers = headers + [owner]
    owner_inc = owner[len('include/'):]
    users = {rel for rel, toks in tree.file_tokens.items() if name in toks}
    # header users that are not declarations of the name (macros, tables): leave those headers alone
    odd_headers = {h for h in users if h.endswith('.h') and h not in headers}
    drop = []
    for h in headers:
        if h == owner:
            continue
        if any(h in closure(tree, x, text_of, memo) for x in odd_headers):
            if log is not None:
                log.append('%s: kept in %s (a header that uses the name includes it)' % (name, h))
            continue
        drop.append(h)
    for h in drop:
        changed[h] = pat.sub('', text_of(h))
    memo.clear()
    for rel in sorted(users):
        if not rel.endswith('.c'):
            continue
        if owner not in closure(tree, rel, text_of, memo):
            text = text_of(rel)
            mine = {m.group(1): arity_of(m.group(2)) for m in PROTO.finditer(blank(text))}
            for m in PROTO.finditer(blank(text_of(owner))):
                if m.group(1) in mine and mine[m.group(1)] != arity_of(m.group(2)):
                    raise Refuse('owner_header_conflicts', '%s declares %s with %d parameters, %s with %d' % (
                        rel, m.group(1), mine[m.group(1)], owner, arity_of(m.group(2))))
            incs = list(INCLUDE.finditer(text))
            at = incs[-1].end() if incs else 0
            changed[rel] = text[:at] + '#include "%s"\n' % owner_inc + text[at:]
            memo.pop(rel, None)
        text = text_of(rel)
        spans = file_scope_decls(text, pat, name)
        for a, b in reversed(spans):
            text = text[:a] + text[b:]
        if spans:
            changed[rel] = text
    final.update(changed)
    return owner


def git(root, *args, check=True):
    return subprocess.run(['git', *args], cwd=root, capture_output=True, text=True, check=check).stdout


def dirty(root):
    return git(root, 'status', '--porcelain', '--untracked-files=no').strip()


def plan(tree, args):
    fams, refused = [], []
    for name, defs in sorted(tree.flagged().items()):
        try:
            if args.class_of.get(name) in args.skip_class:
                raise Refuse('skip_class', args.class_of[name])
            fams.append(classify(tree, name, defs, args))
        except Refuse as r:
            refused.append(dict(name=name, kind='copy' if name in tree.copies else 'twin', cls=r.cls, detail=r.detail,
                                files=' '.join(rel for rel, _, _ in defs), rows=len(defs),
                                worklist_class=args.class_of.get(name, '')))
    return fams, refused


def write_tsv(path, rows, fields):
    with open(path, 'w', newline='') as fh:
        w = csv.DictWriter(fh, fields, delimiter='\t', extrasaction='ignore')
        w.writeheader()
        w.writerows(rows)


def gate_builds(root, keys, out):
    """Module gate build of each key in a child process; {key: (result, detail)}."""
    script = r'''
import json, sys
from pathlib import Path
root = Path(sys.argv[1]); out = Path(sys.argv[2]); keys = sys.argv[3:]
sys.path[:0] = [str(root/'tools/gate')]
import overlay_module_gate as G
res = {}
try:
    mods = {m['key']: m for m in G.load_modules(root)}
except Exception as e:
    print(json.dumps({k: ['LOAD_FAIL', repr(e)[:300]] for k in keys})); sys.exit(0)
for k in keys:
    try:
        r, b = G.build(mods[k], out/k, root)
        res[k] = ['MATCH' if r['gate']['result'] == 'MATCH' and r['genuine']['result'] == 'MATCH' else 'MISMATCH', r['gate']['rebuilt_sha256']]
    except Exception as e:
        res[k] = ['FAIL', repr(e)[:300]]
print(json.dumps(res))
'''
    r = subprocess.run(['nice', '-n', '10', sys.executable, '-c', script, str(root), str(out), *keys], cwd=root,
                       capture_output=True, text=True)
    try:
        return json.loads(r.stdout.strip().splitlines()[-1])
    except Exception:
        return {k: ['FAIL', (r.stderr or r.stdout)[-300:]] for k in keys}


OPERAND = re.compile(r'%(hi|lo|gp_rel)\(([A-Za-z_.$][\w.$]*)([-+](?:0x[0-9A-Fa-f]+|\d+))?\)')
WORD = re.compile(r'^(\s*\.word\s+)([A-Za-z_.$][\w.$]*)([-+](?:0x[0-9A-Fa-f]+|\d+))?\s*$')
MEMSYM = re.compile(r'^(\s*(?:lb|lbu|lh|lhu|lw|lwl|lwr|sb|sh|sw|swl|swr|la|lwc2|swc2)\s+[^,]+,\s*)'
                    r'([A-Za-z_.][\w.$]*)([-+](?:0x[0-9A-Fa-f]+|\d+))?(\s*\(\s*\$\w+\s*\))?\s*$')


def stream_retarget(before, after, bind_b, bind_a, names=None):
    """Lines of two gcc streams of one module; every differing line must differ only in relocation operands that
    resolve to the same address through each side's import rows.  Returns the retargeted operand pairs."""
    b, a = before.splitlines(), after.splitlines()
    if len(b) != len(a):
        raise Refuse('stream_length', '%d / %d lines' % (len(b), len(a)))
    pairs = []

    def norm(line, bind, ops):
        def res(sym, add):
            sym = sym if sym in bind else (names or {}).get(sym, sym)
            if sym not in bind:
                raise Refuse('unbound_symbol', sym)
            return (bind[sym] + (int(add, 0) if add else 0)) & 0xFFFFFFFF

        def sub(m):
            v = res(m[2], m[3])
            ops.append(m[0])
            return '@%s(%08X)' % (m[1], v)
        w = WORD.match(line)
        if w:
            ops.append(w[2])
            return w[1] + '@word(%08X)' % res(w[2], w[3])
        out = OPERAND.sub(sub, line)
        if out == line:
            k = MEMSYM.match(line)
            if k:
                ops.append(k[2])
                return k[1] + '@mem(%08X)' % res(k[2], k[3]) + (k[4] or '')
        return out
    for n, (x, y) in enumerate(zip(b, a), 1):
        if x == y:
            continue
        ox, oy = [], []
        nx, ny = norm(x, bind_b, ox), norm(y, bind_a, oy)
        if not ox or nx != ny:
            raise Refuse('stream_differs', 'line %d: %r / %r' % (n, x.strip(), y.strip()))
        pairs += [(p, q) for p, q in zip(ox, oy) if p != q]
    return pairs


def bindings(root, key):
    m = next(x for x in json.loads((root / 'config/overlays/modules.json').read_text())['modules'] if x['key'] == key)
    out = {d['symbol']: d['vma'] for d in m['imports']}
    out.update({a['function']: a['vma'] + a.get('body_offset', 0) for a in m['members']})
    out.update({d['symbol']: d['vma'] for d in m.get('owned_data', []) if d.get('symbol')})
    return out


def one_pass(args, root, tree, fams, refused, base, out, npass):
    """Apply, commit, prove and revert one pass of families; returns (claims, failed)."""
    failed = []
    keys = sorted({k for f in fams for k, v in f['retarget'].items() if v})
    prove_dir = out / ('prove' if npass == 1 else 'prove%d' % npass)
    before = gate_builds(root, keys, prove_dir / 'before') if keys and not args.no_prove else {}
    applied = []
    for f in fams:
        try:
            paths = apply(tree, f)
        except Refuse as r:
            refused.append(dict(name=f['name'], kind=f['kind'], cls=r.cls, detail=r.detail, files=' '.join(f['files']),
                                rows=len(f['files'])))
            continue
        msg = ('converge %s %s: %d definitions take %s\'s text%s' % (
            f['kind'], f['name'], len(f['files']), f['source'],
            '; imports retargeted, addresses kept' if any(f['retarget'].values()) else '')) + (('\n\n' + args.trailer.replace('\\n', '\n').rstrip() + '\n') if args.trailer else '')
        git(root, 'add', '--', *paths)
        git(root, *AUTHOR, 'commit', '-q', '-m', msg, '--', *paths)
        f['commit'] = git(root, 'rev-parse', 'HEAD').strip()
        f['paths'] = paths
        applied.append(f)
        print('applied', f['name'], f['commit'][:10], flush=True)
    check = Tree(root)
    flagged = check.flagged()
    for f in applied:
        if f['name'] in flagged:
            f['fail'] = ('no_convergence', 'still %d bodies' % len({b for _, _, b in flagged[f['name']]}))
    if not args.no_prove and applied:
        rcpt = prove_dir / 'roundtrip.jsonl'
        for p in prove_dir.glob('roundtrip*'):
            p.unlink()
        results = rcpt.with_name('roundtrip_results.jsonl')
        cmd = (['bash', args.rcompare] if args.rcompare else ['nice', '-n', '10', sys.executable, 'tools/typing/tu_identity.py'])
        r = subprocess.run(cmd + ['roundtrip', '--base', base, '--proof', 'tu', '--receipt', str(rcpt), '--results', str(results)],
                           cwd=root, capture_output=True, text=True)
        (prove_dir / 'roundtrip.out').write_text(r.stdout + r.stderr)
        verdict = {}
        if results.exists():
            for line in results.read_text().splitlines():
                if line.strip():
                    x = json.loads(line)
                    verdict[x.get('source')] = x
        after = gate_builds(root, keys, prove_dir / 'after')
        # a TU outside every family's targets (a header user the declaration step edited, or one whose header it
        # changed) that is not raw- and canonical-object equal fails the families whose commits reach it
        all_targets = {rel for f in applied for rel in f['targets']}
        memo = {}
        for tu, v in verdict.items():
            if tu in all_targets or (v.get('raw_equal') and v.get('canonical_object_equal') and not v.get('error')):
                continue
            for f in applied:
                if 'fail' not in f and (tu in f['paths'] or set(f['paths']) & closure(check, tu, lambda r: read(root, r), memo)):
                    f['fail'] = ('compile_error' if v.get('error') else 'not_identical', 'non-target %s: %s' % (
                        tu, ' '.join(str(v.get('error') or '').split())[-160:]))
        for f in applied:
            if 'fail' in f:
                continue
            mods = {k for k, v in f['retarget'].items() if v}
            for rel in f['targets']:
                v = verdict.get(rel)
                same = v and v.get('raw_equal') and v.get('canonical_object_equal')
                key = check.module(rel)
                if same:
                    continue
                if v is None:
                    f['fail'] = ('no_identity_result', rel)
                    break
                if v.get('error'):
                    f['fail'] = ('compile_error', '%s: %s' % (rel, str(v['error'])[:200]))
                    break
                if key not in mods:
                    f['fail'] = ('not_identical', rel)
                    break
            if 'fail' in f:
                continue
            for k in sorted(mods):
                if before.get(k, [''])[0] != 'MATCH' or after.get(k, [''])[0] != 'MATCH':
                    f['fail'] = ('module_gate', '%s before %s after %s' % (k, before.get(k), after.get(k)))
                    break
                try:
                    f.setdefault('certificate', {})[k] = stream_retarget(
                        (prove_dir / 'before' / k / 'module.s').read_text(), (prove_dir / 'after' / k / 'module.s').read_text(),
                        bindings_at(root, base, k), bindings(root, k), check.table)
                except Refuse as e:
                    f['fail'] = (e.cls, '%s: %s' % (k, e.detail))
                    break
    claims = []
    for f in reversed(applied):
        if 'fail' in f:
            git(root, *AUTHOR, 'revert', '--no-edit', f['commit'])
            failed.append(dict(name=f['name'], kind=f['kind'], cls=f['fail'][0], detail=f['fail'][1], source=f['source'],
                               files=' '.join(f['files']), rows=len(f['files']), commit=f['commit'], npass=npass,
                               worklist_class=args.class_of.get(f['name'], '')))
            print('reverted', f['name'], f['fail'][0], flush=True)
        else:
            claims.append(dict(family=f['name'], kind=f['kind'], rows=len(f['files']), commit=f['commit'], npass=npass,
                               worklist_class=args.class_of.get(f['name'], ''),
                               source=f['source'], files=' '.join(f['paths']),
                               modules=' '.join(sorted(k for k, v in f['retarget'].items() if v)),
                               certificate=json.dumps(f.get('certificate', {}))))
    return claims, failed


def run(args):
    root = Path(args.root).resolve()
    out = Path(args.out).resolve()
    out.mkdir(parents=True, exist_ok=True)
    if dirty(root):
        print('DRIFT/STOP: the tracked tree has changes; commit or drop them first:\n' + dirty(root))
        return 3
    tree = Tree(root)
    fams, refused = plan(tree, args)
    if args.names:
        fams = [f for f in fams if f['name'] in set(args.names)]
    if args.plan:
        planned = {f['name']: f for f in json.loads(Path(args.plan).read_text())['families']}
        for f in fams:
            p = planned.get(f['name'])
            if p and p['bodies'] != f['bodies']:
                print('DRIFT/STOP: %s changed since the plan (%s); re-run `plan` on this tree' % (f['name'], args.plan))
                return 3
        fams = [f for f in fams if f['name'] in planned]
    if args.max:
        fams = fams[:args.max]
    base = git(root, 'rev-parse', 'HEAD').strip()
    (out / 'plan.json').write_text(json.dumps(dict(base=base, families=fams, refused=refused), indent=1) + '\n')
    write_tsv(out / 'plan.tsv', [dict(f, files=' '.join(f['files']), rows=len(f['files']),
                                      retarget=json.dumps(f['retarget'])) for f in fams],
              ['name', 'kind', 'rows', 'source', 'files', 'retarget'])
    write_tsv(out / 'refused.tsv', refused, ['name', 'kind', 'rows', 'cls', 'detail', 'files'])
    print('plan: %d families to apply (%d rows), %d refused (%d rows) at %s' % (
        len(fams), sum(len(f['files']) for f in fams), len(refused), sum(r['rows'] for r in refused), base[:10]))
    if args.mode == 'plan':
        return 0
    if args.mode == 'decls':
        return decls_mode(args, root, out)
    if args.mode == 'prune':
        return prune_mode(args, root, out)
    claims, npass = [], 1
    while True:
        got, failed = one_pass(args, root, tree, fams, refused, base, out, npass)
        claims += got
        retry = []
        for x in failed:
            if npass >= args.passes or x['kind'] != 'twin' or x['cls'] not in ('not_identical', 'compile_error'):
                refused.append(x)
                continue
            if x['cls'] == 'not_identical':
                args.skip_sources.setdefault(x['name'], []).append(x['source'])
            else:
                if x['name'] in args.twin_includes:      # includes were already tried: the next source instead
                    args.skip_sources.setdefault(x['name'], []).append(x['source'])
                args.twin_includes.add(x['name'])
            retry.append(x)
        if not retry:
            break
        npass += 1
        tree = Tree(root)
        base = git(root, 'rev-parse', 'HEAD').strip()
        names = {x['name'] for x in retry}
        fams, again = [], []
        for name, defs in sorted(tree.flagged().items()):
            if name not in names:
                continue
            try:
                fams.append(classify(tree, name, defs, args))
            except Refuse as r:
                x = next(y for y in retry if y['name'] == name)
                refused.append(dict(x, cls=r.cls, detail='pass %d: %s (pass %d: %s)' % (npass, r.detail, npass - 1, x['detail'][:120])))
        print('pass %d: %d families retried' % (npass, len(fams)), flush=True)
        if not fams:
            break
    write_tsv(out / 'refused.tsv', refused, ['name', 'kind', 'rows', 'cls', 'detail', 'worklist_class', 'files', 'commit'])
    write_tsv(out / 'sweep_claims.tsv', claims,
              ['family', 'kind', 'rows', 'worklist_class', 'npass', 'commit', 'source', 'modules', 'files', 'certificate'])
    print('done: %d families converged (%d rows), %d refused; head %s' % (
        len(claims), sum(c['rows'] for c in claims), len(refused), git(root, 'rev-parse', 'HEAD').strip()[:10]))
    return 0


def prove_and_revert(args, root, tree, base, done, out, tag):
    """One worker roundtrip from base over the step's commits; families blamed for a TU that is not raw- and
    canonical-object equal are reverted (newest first, with the families that share their files)."""
    applied = [d for d in done if d['status'] == 'applied']
    if applied and not args.no_prove:
        prove_dir = out / ('prove_' + tag)
        prove_dir.mkdir(parents=True, exist_ok=True)
        rcpt, results = prove_dir / 'roundtrip.jsonl', prove_dir / 'roundtrip_results.jsonl'
        for q in prove_dir.glob('roundtrip*'):
            q.unlink()
        cmd = (['bash', args.rcompare] if args.rcompare else ['nice', '-n', '10', sys.executable, 'tools/typing/tu_identity.py'])
        r = subprocess.run(cmd + ['roundtrip', '--base', base, '--proof', 'tu', '--receipt', str(rcpt), '--results', str(results)],
                           cwd=root, capture_output=True, text=True)
        (prove_dir / 'roundtrip.out').write_text(r.stdout + r.stderr)
        bad = {}
        if results.exists():
            for line in results.read_text().splitlines():
                if line.strip():
                    x = json.loads(line)
                    if not (x.get('raw_equal') and x.get('canonical_object_equal')) or x.get('error'):
                        bad[x.get('source')] = ('compile_error' if x.get('error') else 'not_identical', str(x.get('error') or ''))
        else:
            bad['*'] = ('no_results', (prove_dir / 'roundtrip.out').read_text()[-300:])
        memo = {}
        text_of = lambda rel: read(root, rel)
        # blame: a compile error that names a family's routine blames that family only; otherwise every family
        # whose changed files reach the TU
        for tu, (cls, err) in bad.items():
            named = [d for d in applied if re.search(r'`%s\'' % re.escape(d['family']), err)
                     or tu in set(d['files'].split())]
            for d in named or [d for d in applied if tu == '*'
                                or set(d['files'].split()) & closure(tree, tu, text_of, memo)]:
                d['status'], d['detail'] = 'reverted', '%s: %s %s' % (cls, tu, ' '.join(err.split())[-160:])
        # revert newest first; families after a reverted one that touch the same files are reverted too, so every
        # revert applies on the state it was made from (no out-of-order conflicts)
        touched = set()
        for d in reversed(applied):
            mine = set(d['files'].split())
            if d['status'] != 'reverted' and mine & touched:
                d['status'], d['detail'] = 'reverted', 'shares files with a reverted family; re-run decls'
            if d['status'] == 'reverted':
                touched |= mine
        for d in reversed(applied):
            if d['status'] == 'reverted':
                git(root, *AUTHOR, 'revert', '--no-edit', d['commit'])
                print('reverted', d['family'], d['detail'], flush=True)


KEYWORDS = set('auto break case char const continue default do double else enum extern float for goto if int long '
               'register return short signed sizeof static struct switch typedef union unsigned void volatile while '
               'defined include define ifdef ifndef endif'.split())
DECLARED = [
    r'^[ \t]*#[ \t]*define[ \t]+(\w+)',
    r'\btypedef\b[^;{]*?(\w+)\s*;', r'\btypedef\b[^;]*\}\s*(\w+)\s*;', r'\btypedef\b[^;]*?\(\s*\*\s*(\w+)\s*\)',
    r'\b(?:struct|union|enum)\s+(\w+)\s*\{',
    r'^[^#\n;{}]*?\b(\w+)\s*\([^;{}]*\)\s*;', r'\bextern\b[^;(]*?\b(\w+)\s*(?:\[[^\]]*\]\s*)*;',
]


def declared_names(text, blank):
    code = blank(text)
    out = set()
    for rx in DECLARED:
        out.update(re.findall(rx, code if not rx.startswith('^[ \\t]*#') else text, re.M))
    for body in re.findall(r'\benum\b[^{;]*\{([^}]*)\}', code):
        out.update(re.findall(r'(\w+)\s*(?:=[^,]*)?(?:,|$)', body))
    return out


def prune_includes(tree, rel, candidates, changed):
    """Drop #include lines of `candidates` from rel when rel spells no identifier that the header's closure
    mentions and the rest of rel's include closure does not declare.  The proof (roundtrip) decides."""
    root = tree.root

    def text_of(r):
        return changed[r] if r in changed else read(root, r)
    removed = []
    for inc in candidates:
        text = text_of(rel)
        m = re.search(r'^[ \t]*#[ \t]*include[ \t]+"%s"[^\n]*\n' % re.escape(inc), text, re.M)
        if not m:
            continue
        h = resolve_include(root, rel, inc)
        if not h:
            continue
        rest = text[:m.start()] + text[m.end():]
        memo = {}
        changed_tmp = dict(changed); changed_tmp[rel] = rest
        rest_cl = closure(tree, rel, lambda r: changed_tmp[r] if r in changed_tmp else read(root, r), memo)
        if h in rest_cl:
            changed[rel] = rest          # reached through another include anyway
            removed.append(inc)
            continue
        h_cl = {h} | closure(tree, h, text_of, {})
        mentions = set()
        for x in h_cl - rest_cl:
            mentions |= set(re.findall(r'[A-Za-z_]\w*', blank(text_of(x))))
        mentions -= KEYWORDS
        declared = set()
        for x in rest_cl:
            declared |= set(re.findall(r'[A-Za-z_]\w*', blank(text_of(x))))
        own = declared_names(rest, blank)
        used = set(re.findall(r'[A-Za-z_]\w*', blank(rest)))
        need = (used & mentions) - declared - own
        if not need:
            changed[rel] = rest
            removed.append(inc)
    return removed


def prune_mode(args, root, out):
    """Unneeded #include lines that a copy family's convergence commit added to its targets (rows of --claims with
    kind copy): dropped when the file spells no identifier that only the header's closure provides; one commit per
    family; the roundtrip decides."""
    if dirty(root):
        print('DRIFT/STOP: the tracked tree has changes; commit or drop them first:\n' + dirty(root))
        return 3
    tree = Tree(root)
    base = git(root, 'rev-parse', 'HEAD').strip()
    done = []
    for row in csv.DictReader(open(args.claims), delimiter='\t'):
        if row.get('kind') != 'copy':
            continue
        name, commit = row['family'], row['commit']
        diff = git(root, 'show', '--format=', commit)
        cands, cur = collections.defaultdict(list), None
        for line in diff.splitlines():
            if line.startswith('+++ b/'):
                cur = line[6:]
            else:
                m = re.match(r'^\+[ \t]*#[ \t]*include[ \t]+"([^"]+)"', line)
                if m and cur and cur.endswith('.c'):
                    cands[cur].append(m.group(1))
        changed, removed = {}, []
        for rel, incs in sorted(cands.items()):
            if (root / rel).exists():
                removed += ['%s:%s' % (rel, inc) for inc in prune_includes(tree, rel, incs, changed)]
        if not changed:
            done.append(dict(family=name, status='nothing'))
            continue
        for rel, text in changed.items():
            (root / rel).write_text(text, errors='surrogateescape')
        paths = sorted(changed)
        msg = 'includes %s: %d #include lines the convergence added and the targets do not need dropped' % (
            name, len(removed))
        msg += (('\n\n' + args.trailer.replace('\\n', '\n').rstrip() + '\n') if args.trailer else '')
        git(root, 'add', '--', *paths)
        git(root, *AUTHOR, 'commit', '-q', '-m', msg, '--', *paths)
        done.append(dict(family=name, status='applied', commit=git(root, 'rev-parse', 'HEAD').strip(),
                         files=' '.join(paths), detail=' '.join(removed)))
        print('prune', name, done[-1]['commit'][:10], ' '.join(removed), flush=True)
    prove_and_revert(args, root, tree, base, done, out, 'prune')
    write_tsv(out / 'prune.tsv', done, ['family', 'status', 'commit', 'files', 'detail'])
    return 0


def decls_mode(args, root, out):
    """The declaration step alone for families already converged: one commit per family, then
    one worker roundtrip from the step's base; a family whose changes reach a TU that is not raw- and
    canonical-object equal is reverted."""
    if dirty(root):
        print('DRIFT/STOP: the tracked tree has changes; commit or drop them first:\n' + dirty(root))
        return 3
    names = list(args.names)
    if args.claims:
        for row in csv.DictReader(open(args.claims), delimiter='\t'):
            if row.get('kind') in ('twin', 'copy') and row['family'] not in names:
                names.append(row['family'])
    tree = Tree(root)
    base = git(root, 'rev-parse', 'HEAD').strip()
    done = []
    for name in names:
        defs = tree.defs.get(name, [])
        files = [rel for rel, _, _ in defs]
        if len(defs) < 2 or len({b for _, _, b in defs}) != 1:
            done.append(dict(family=name, status='skipped', detail='not a converged family (%d defs)' % len(defs)))
            continue
        home = home_of(tree, name, files, sorted(files)[0])
        changed, log = {}, []
        try:
            owner = declare_once(tree, name, files, home, changed, log)
        except Refuse as r:
            done.append(dict(family=name, status=r.cls, detail=r.detail, home=home))
            continue
        if not changed:
            done.append(dict(family=name, status='nothing', home=home, owner=owner, detail='; '.join(log)))
            continue
        for rel, text in changed.items():
            (root / rel).write_text(text, errors='surrogateescape')
        paths = sorted(changed)
        msg = 'declare once %s: owner header %s (home %s), duplicate prototypes dropped' % (name, owner, home)
        msg += (('\n\n' + args.trailer.replace('\\n', '\n').rstrip() + '\n') if args.trailer else '')
        git(root, 'add', '--', *paths)
        git(root, *AUTHOR, 'commit', '-q', '-m', msg, '--', *paths)
        done.append(dict(family=name, status='applied', commit=git(root, 'rev-parse', 'HEAD').strip(), home=home,
                         owner=owner, files=' '.join(paths), detail='; '.join(log)))
        print('declare', name, done[-1]['commit'][:10], owner, ' '.join(paths), flush=True)
    prove_and_revert(args, root, tree, base, done, out, 'decls')
    write_tsv(out / 'decls.tsv', done, ['family', 'status', 'commit', 'home', 'owner', 'files', 'detail'])
    print('decls: %d applied, %d reverted, %d other; head %s' % (
        sum(d['status'] == 'applied' for d in done), sum(d['status'] == 'reverted' for d in done),
        sum(d['status'] not in ('applied', 'reverted') for d in done), git(root, 'rev-parse', 'HEAD').strip()[:10]))
    return 0


def bindings_at(root, rev, key):
    doc = json.loads(git(root, 'show', '%s:config/overlays/modules.json' % rev))
    m = next(x for x in doc['modules'] if x['key'] == key)
    out = {d['symbol']: d['vma'] for d in m['imports']}
    out.update({a['function']: a['vma'] + a.get('body_offset', 0) for a in m['members']})
    out.update({d['symbol']: d['vma'] for d in m.get('owned_data', []) if d.get('symbol')})
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('mode', choices=['plan', 'run', 'decls', 'prune'])
    ap.add_argument('--root', default=str(HERE.parents[2]))
    ap.add_argument('--out', required=True)
    ap.add_argument('--only-folders', nargs='*', default=[])
    ap.add_argument('--exclude-files', nargs='*', default=[])
    ap.add_argument('--names', nargs='*', default=[])
    ap.add_argument('--plan')
    ap.add_argument('--max', type=int, default=0)
    ap.add_argument('--no-prove', action='store_true')
    ap.add_argument('--rcompare', help='path of the worker rcompare wrapper: the roundtrip runs there (closures over 40 TUs)')
    ap.add_argument('--passes', type=int, default=2,
                    help='a twin that fails (not identical: the next candidate source; compile error: the source\'s '
                         'missing #include lines, then the next source) is retried in the next pass, up to this many')
    ap.add_argument('--classes', help='TSV with name and class columns (e.g. reviews/twins_rename_worklist.tsv): '
                                      'labels claims and refusals')
    ap.add_argument('--skip-class', nargs='*', default=[], help='refuse names whose --classes class is one of these')
    ap.add_argument('--add-imports', action='store_true',
                    help='a copy source data symbol the target module lacks is added as an import at the image delta '
                         '(module_copy_respell.add_imports); the module gate and the stream certificate decide')
    ap.add_argument('--claims', help='decls mode: sweep_claims.tsv whose twin/copy families get the declaration step')
    ap.add_argument('--trailer', default='', help='lines appended to every commit message (\\n separates lines)')
    args = ap.parse_args(argv)
    args.class_of = {}
    if args.classes:
        for row in csv.DictReader(open(args.classes), delimiter='\t'):
            args.class_of.setdefault(row['name'], row['class'])
    args.skip_sources, args.twin_includes = {}, set()
    return run(args)


if __name__ == '__main__':
    sys.exit(main())
