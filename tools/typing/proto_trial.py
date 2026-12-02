#!/usr/bin/env python3
"""One-prototype compile trial for a function declared in many spellings.

    proto_trial.py NAME --header include/x.h --proto 'RET NAME(T1 a, T2 b, ...);' [--root DIR] [--jobs 4]
                   [--keep-definition] [--no-strip] [--fallback] [--apply] [--json OUT] [--tsv OUT]
                   [--cache build/proto_trial_cache.json] [--strip-only]

Every unit of src/ that names NAME (its callers, the units declaring it locally and the unit defining it) is
compiled as it stands (cached by the unit's preprocessed text), then the tree is rewritten so that NAME has ONE
declaration, the --proto text in --header:

  1. every other declaration of NAME in src/ and include/ is deleted (the definition is kept; unless
     --keep-definition its head is respelled to the prototype's return and parameter types, names kept);
  2. a unit that then sees no declaration of NAME gets `#include "<header>"` after its last #include line;
  3. unless --no-strip, every value cast on a call argument that the prototype makes redundant is removed:
     a cast to an integer type at least as wide as the parameter (the argument is converted to the
     parameter's type anyway: (s16)(u16)v == (s16)v);

and every unit whose preprocessed text changed is compiled again and compared per function with its baseline
(normalised code streams, as tools/typing/sign_trial.py compares them).

--fallback then tries, for each unit that differs or fails: (a) its argument casts back, then each call's
removals one at a time (greedy, kept only while the unit stays identical); (b) when (a) cannot make it
identical, its own original local declaration back (a recorded second view of the function).  Units that
neither repairs are `unresolved`.

The tree is restored afterwards unless --apply, which keeps the rewrite only when every unit is identical
(after fallback).  Edit a private clone only.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(HERE.parent))

import proto_census as C  # noqa: E402
from sign_trial import CANON, Edits, RecipeCompiler, diff_functions  # noqa: E402

WIDTH = {'s8': 1, 'u8': 1, 's16': 2, 'u16': 2, 's32': 4, 'u32': 4, 'long': 4, 'unsigned long': 4}
RESULT_CAST = re.compile(r'\(\s*((?:unsigned\s+|signed\s+)?(?:s8|u8|s16|u16|s32|u32|int|short|long|char))\s*\)\s*$')
CAST_AT = re.compile(r'\(\s*((?:unsigned\s+|signed\s+)?(?:s8|u8|s16|u16|s32|u32|int|short|long|char))\s*\)\s*')


def canon(t):
    t = ' '.join(t.split())
    return CANON.get(t, {'long': 's32', 'unsigned long': 'u32', 'char': 's8'}.get(t, t))


def parse_proto(text, name):
    """'s16 f(u16 x, u16 y, s16 z);' -> ('s16', ['u16', 'u16', 's16'])."""
    m = re.match(r'\s*(?:extern\s+)?(.*?)\b' + re.escape(name) + r'\s*\((.*)\)\s*;?\s*$', text)
    if not m:
        raise ValueError(f'cannot parse prototype {text!r}')
    params = C.normalise_params(m[2])
    return ' '.join(m[1].split()), [p for p in params.split(',') if p] if params not in ('', 'void') else []


def redundant(cast, param):
    """A value cast to `cast` on an argument passed to a parameter of type `param` changes nothing: a narrowing
    cast at least as wide as the parameter ((s16)(u16)v == (s16)v).  A 32-bit cast is never stripped: lexically it
    cannot be told from a pointer-to-integer conversion, which the parameter does not perform."""
    c, p = canon(cast), canon(param)
    return c in WIDTH and p in WIDTH and WIDTH[p] <= WIDTH[c] < 4


def result_redundant(cast, ret):
    """A value cast to `cast` on a result of type `ret` changes nothing: the same type, or a wider signed one."""
    c, r = canon(cast), canon(ret)
    return c == r or (c in WIDTH and r in WIDTH and WIDTH[c] > WIDTH[r] and c.startswith('s') and r.startswith('s'))


def cast_span(text, a, b):
    """(start, end) of the leading value cast of the argument text[a:b] (through enclosing parentheses)."""
    arg = text[a:b]
    if not C.leading_cast(arg):
        return None
    offset = a + arg.index(C.strip_parens(arg))
    m = CAST_AT.match(text, offset)
    return (m.start(), m.end()) if m else None


def definition_span(text, name):
    m = re.search(r'^([A-Za-z_][\w \t\*]*?)\b' + re.escape(name) + r'\s*\(([^;{)]*)\)\s*\{', text, re.M)
    return m


def respell_definition(text, name, ret, params):
    m = definition_span(text, name)
    if not m:
        return text
    old = [p.strip() for p in m[2].split(',')]
    if len(old) != len(params):
        raise ValueError(f'definition of {name} has {len(old)} parameters, prototype {len(params)}')
    names = [re.search(r'(\w+)\s*$', p)[1] for p in old]
    head = f'{ret} {name}(' + ', '.join(f'{t} {n}' for t, n in zip(params, names)) + ')'
    end = m.end() - 1
    while text[end - 1].isspace():
        end -= 1
    return text[:m.start()] + head + text[m.end() - 1 - (m.end() - 1 - end):]


def delete_declarations(text, name, keep_line=None):
    """Text with every declaration line of `name` removed; returns (text, [removed lines])."""
    removed = []
    lines = text.split('\n')
    pattern = C.decl_regex(name)
    out = []
    for i, line in enumerate(lines, 1):
        if i != keep_line and pattern.match(line):
            removed.append((i, line))
            continue
        out.append(line)
    return '\n'.join(out), removed


def insertion_point(text, name=None):
    """Offset just after the last #include line that precedes the first use of `name` (or of the text's
    first function definition), so that a declaration placed there is seen by every call."""
    limit = len(text)
    if name:
        m = re.search(r'\b' + re.escape(name) + r'\s*\(', C.COMMENT.sub(lambda m: ' ' * len(m[0]), text))
        if m:
            limit = m.start()
    last = None
    for m in re.finditer(r'^#include .*$', text, re.M):
        if m.start() < limit:
            last = m
    return last.end() if last else None


def add_line_after_includes(text, line, name=None):
    at = insertion_point(text, name)
    if at is None:
        return line + '\n' + text
    return text[:at] + '\n' + line + text[at:]


def add_include(text, header, name=None):
    inc = header[len('include/'):] if header.startswith('include/') else header
    line = f'#include "{inc}"'
    if line in text:
        return text
    return add_line_after_includes(text, line, name)


class Trial:
    def __init__(self, root, name, header, proto, jobs=4, cache=None, log=print):
        self.root = Path(root).resolve()
        self.name, self.header, self.proto = name, header, proto.strip().rstrip(';') + ';'
        self.ret, self.params = parse_proto(self.proto, name)
        self.compiler = RecipeCompiler(self.root)
        self.jobs = jobs
        self.cache_path = Path(cache) if cache else None
        self.cache = json.loads(self.cache_path.read_text()) if self.cache_path and self.cache_path.is_file() else {}
        self.log = log

    # -- compile with a cache keyed by the preprocessed text -------------------------------------------
    def key(self, tu):
        h = hashlib.sha1()
        for recipe in self.compiler.recipes(tu):
            cc = self.compiler.build_root / 'toolchain/compilers' / ('gcc-' + recipe['cell'])
            flags = [f for f in recipe['flags'] if f.startswith(('-D', '-U', '-I'))]
            run = subprocess.run(['nice', '-n', '15', str(cc / 'gcc'), '-B' + str(cc) + '/', '-E', '-P', *flags,
                                  '-I' + str(self.root / 'include'), str(self.root / tu)],
                                 cwd=self.root, capture_output=True, text=True)
            h.update(recipe['cell'].encode() + b'\0' + ' '.join(recipe['flags']).encode() + b'\0')
            h.update(run.stdout.encode() if run.returncode == 0 else b'ERROR' + run.stderr.encode())
        return h.hexdigest()

    def keys(self, tus):
        with ThreadPoolExecutor(self.jobs) as pool:
            return dict(zip(tus, pool.map(self.key, tus)))

    def compile_one(self, tu):
        try:
            return self.compiler.compile(tu)
        except ValueError as exc:
            return {'__error__': [str(exc)[-400:]]}

    def compile(self, tus, keys):
        todo = [tu for tu in tus if keys[tu] not in self.cache]
        with ThreadPoolExecutor(self.jobs) as pool:
            for tu, out in zip(todo, pool.map(self.compile_one, todo)):
                self.cache[keys[tu]] = out
        if self.cache_path:
            self.cache_path.write_text(json.dumps(self.cache))
        return {tu: self.cache[keys[tu]] for tu in tus}

    # -- the rewrite ----------------------------------------------------------------------------------
    def units(self):
        return [r for r in C.files_naming(self.root, [self.name], ['src']) if r.endswith('.c')]

    def declaring_files(self):
        return [r for r in C.files_naming(self.root, [self.name], ['src', 'include'])
                if C.declarations((self.root / r).read_text(errors='replace'), self.name)]

    def header_text(self, text):
        """The owner header with exactly one declaration of the function, spelled as the prototype."""
        decls = C.declarations(text, self.name)
        if not decls:
            end = text.rfind('#endif')
            return (text[:end] + self.proto + '\n\n' + text[end:]) if end >= 0 else text + '\n' + self.proto + '\n'
        new, _ = delete_declarations(text, self.name, decls[0][0])
        lines = new.split('\n')
        idx = next(i for i, l in enumerate(lines) if C.decl_regex(self.name).match(l))
        lines[idx] = self.proto
        return '\n'.join(lines)

    def unit_start(self, text, include=False):
        """A unit's text with its local declarations gone and its definition respelled (no cast touched)."""
        text, _ = delete_declarations(text, self.name)
        if not self.keep_definition and definition_span(text, self.name):
            text = respell_definition(text, self.name, self.ret, self.params)
        return add_include(text, self.header, self.name) if include else text

    def toggles(self, text, base_params, base_ret='s32'):
        """Cast edits of one unit's text: [dict(kind, line, function, arg, cast, edits=[(start, end, new)])].
        'strip': a value cast the prototype makes redundant (on = removed); 'add': a cast to the parameter type
        the unit saw before (16-bit) where the prototype's parameter is wider and the argument has none
        (on = added)."""
        out = []
        for offset, line, func, args, _ctx, spans in C.calls(text, self.name):
            base = max(0, offset - 40)
            m = RESULT_CAST.search(text[base:offset])
            if m and result_redundant(m[1], self.ret):       # a value cast on the call's result
                out.append(dict(kind='strip', line=line, function=func, arg=-1, cast=canon(m[1]),
                                edits=[(base + m.start(), base + m.end(), '')]))
            elif not m and canon(base_ret) in WIDTH and WIDTH[canon(base_ret)] < WIDTH.get(canon(self.ret), 4):
                out.append(dict(kind='add', line=line, function=func, arg=-1, cast=canon(base_ret),
                                edits=[(offset, offset, f'({canon(base_ret)})')]))
            for i, (a, b) in enumerate(spans):
                if i >= len(self.params):
                    continue
                arg = text[a:b]
                cast = C.leading_cast(arg)
                if cast and redundant(cast, self.params[i]):
                    span = cast_span(text, a, b)
                    if span:
                        edits = [(span[0], span[1], '')]
                        if text[span[1]] == '(':   # '(s16)(z - 0x20)' -> 'z - 0x20': the operand's parentheses go too
                            close = C.balanced(text, span[1]) - 1
                            rest = text[close + 1:b].strip()
                            if not rest or set(rest) <= {')', ' '}:
                                edits = [(span[0], span[1] + 1, ''), (close, close + 1, '')]
                        out.append(dict(kind='strip', line=line, function=func, arg=i, cast=canon(cast),
                                        edits=edits))
                    continue
                old = base_params[i] if base_params and i < len(base_params) else None
                if old and canon(old) in WIDTH and WIDTH[canon(old)] < WIDTH.get(canon(self.params[i]), 4) \
                        and not (cast and WIDTH.get(canon(cast), 4) <= WIDTH[canon(old)]):
                    simple = re.fullmatch(r'(?:[\w\s\.\[\]]|->)*', arg) or (arg.startswith('(') and C.balanced(arg, 0) == len(arg))
                    edits = [(a, a, f'({canon(old)})')] if simple else [(a, a, f'({canon(old)})('), (b, b, ')')]
                    out.append(dict(kind='add', line=line, function=func, arg=i, cast=canon(old), edits=edits))
        return out

    @staticmethod
    def render(text, toggles, on):
        edits = sorted((e for t, flag in zip(toggles, on) if flag for e in t['edits']), key=lambda e: -e[0])
        for s, e, new in edits:
            text = text[:s] + new + text[e:]
        return text

    def base_prototypes(self, units):
        out = {}
        for u in units:
            seen = C.seen_declarations(C.preprocess(self.root, u, self.compiler), self.name, self.root)
            proto = [s for s in seen if s[2]]
            out[u] = dict(effective=C.effective(seen),
                          params=[p for p in proto[-1][2].split(',')] if proto else None,
                          ret=(proto[-1][1] if proto else seen[-1][1]) if seen else 's32',
                          sources=[x[0] for x in seen])
        return out

    def run(self, keep_definition=False, strip=True, fallback=False, apply=False, patch=None, final_patch=None,
            keep_needed=False):
        self.kept_declarations = []
        self.keep_definition = keep_definition
        units = self.units()
        self.log(f'{len(units)} units name {self.name}')
        base_keys = self.keys(units)
        base = self.compile(units, base_keys)
        errors = [u for u in units if '__error__' in base[u]]
        if errors:
            raise ValueError(f'baseline compile failed: {errors[:5]}')
        self.base_proto = self.base_prototypes(units)
        originals = {}
        texts = {}
        removed = []
        for rel in self.declaring_files():
            originals[rel] = (self.root / rel).read_text(errors='replace')
            for line, ret, params, src in C.declarations(originals[rel], self.name):
                removed.append((rel, line, src))
        texts[self.header] = self.header_text(originals.get(self.header) or (self.root / self.header).read_text())
        originals.setdefault(self.header, (self.root / self.header).read_text())
        for rel in self.declaring_files():
            if rel != self.header and not rel.endswith('.c'):
                texts[rel], _ = delete_declarations(originals[rel], self.name)
        state = {}
        for u in units:
            originals.setdefault(u, (self.root / u).read_text(errors='replace'))
            start = self.unit_start(originals[u])
            tg = self.toggles(start, self.base_proto[u]['params'], self.base_proto[u]['ret']) if strip else []
            on = [t['kind'] == 'strip' for t in tg]
            state[u] = dict(start=start, toggles=tg, on=on, include=False)
            texts[u] = self.render(start, tg, on)
        if patch:
            write_patch(self.root, originals, texts, patch)
        result = dict(function=self.name, proto=self.proto, header=self.header, units=len(units),
                      declarations_before=len(removed), declarations=removed, per_unit={})
        with Edits(self.root) as ed:
            for rel, text in texts.items():
                if text != originals[rel]:
                    ed.write(rel, text)
            for u in units:   # units that see no declaration get the header
                if not C.seen_declarations(C.preprocess(self.root, u, self.compiler), self.name, self.root):
                    state[u]['start'] = add_include(state[u]['start'], self.header, self.name)
                    state[u]['toggles'] = self.toggles(state[u]['start'], self.base_proto[u]['params'], self.base_proto[u]['ret']) if strip else []
                    state[u]['on'] = [t['kind'] == 'strip' for t in state[u]['toggles']]
                    state[u]['include'] = True
                    ed.write(u, self.render(state[u]['start'], state[u]['toggles'], state[u]['on']))
            keys = self.keys(units)
            after = self.compile(units, keys)
            status = {u: self.verdict(base[u], after[u], keys[u] == base_keys[u]) for u in units}
            if fallback:
                for u in units:
                    if status[u]['status'] not in ('identical', 'same_text'):
                        status[u] = self.repair(ed, u, state[u], originals[u], base[u])
            if fallback and keep_needed:
                self.keep_needed(ed, units, status, state, originals, base, base_keys)
            for u in units:
                st = state[u]
                status[u].update(base_prototype=self.base_proto[u]['effective'], include_added=st['include'],
                                 definition=bool(definition_span(originals[u], self.name)),
                                 casts_removed=[(t['line'], t['function'], t['arg'], t['cast'])
                                                for t, f in zip(st['toggles'], st['on']) if f and t['kind'] == 'strip'],
                                 casts_kept=[(t['line'], t['function'], t['arg'], t['cast'])
                                             for t, f in zip(st['toggles'], st['on']) if not f and t['kind'] == 'strip'],
                                 casts_added=[(t['line'], t['function'], t['arg'], t['cast'])
                                              for t, f in zip(st['toggles'], st['on']) if f and t['kind'] == 'add'])
            result['per_unit'] = status
            counts = {}
            for s in status.values():
                counts[s['status']] = counts.get(s['status'], 0) + 1
            result['counts'] = counts
            result['casts_removed'] = sum(len(s['casts_removed']) for s in status.values())
            result['casts_kept'] = sum(len(s['casts_kept']) for s in status.values())
            result['casts_added'] = sum(len(s['casts_added']) for s in status.values())
            result['local_views'] = sorted(u for u, s in status.items() if s['status'] == 'local_view')
            result['own_views'] = sorted(u for u, s in status.items() if s['status'] == 'own_view')
            result['kept_declarations'] = self.kept_declarations
            result['includes_added'] = sorted(u for u in units if state[u]['include'])
            ok = all(s['status'] in GOOD for s in status.values())
            result['all_identical'] = ok
            if final_patch:     # the rewrite as it stands after fallback, before the tree is restored
                write_patch(self.root, originals, {rel: (self.root / rel).read_text(errors='replace')
                                                   for rel in set(texts) | set(units)}, final_patch)
            if apply and ok:
                ed.saved.clear()      # keep the rewrite
                result['applied'] = True
        return result

    @staticmethod
    def verdict(before, after, same_text):
        if same_text:
            return dict(status='same_text')
        if '__error__' in after:
            return dict(status='error', error=after['__error__'][0])
        diff = diff_functions(before, after)
        if not diff:
            return dict(status='identical')
        return dict(status='changed', functions=[d[0] for d in diff], first=[d[1] for d in diff][:2])

    def repair(self, ed, unit, st, original, base):
        """Make one unit identical: its casts back (and casts to its old parameter types added), then prune
        per argument; else its own original declaration back (a second view, no header include)."""
        first = None
        tg = st['toggles']
        for on in ([False] * len(tg), [t['kind'] == 'add' for t in tg]):
            ed.write(unit, self.render(st['start'], tg, on))
            v = self.check(unit, base)
            first = first or v
            if v['status'] in GOOD:
                break
        else:
            on = None
        if on is not None:
            for k, t in enumerate(tg):        # strip casts one argument at a time; drop added casts
                trial = list(on)
                trial[k] = not trial[k]
                if (t['kind'] == 'strip') != trial[k]:
                    continue
                ed.write(unit, self.render(st['start'], tg, trial))
                if self.check(unit, base)['status'] in GOOD:
                    on = trial
            ed.write(unit, self.render(st['start'], tg, on))
            st['on'] = on
            return dict(status='repaired', first=first)
        local = [l[3] for l in C.declarations(original, self.name)]
        text = original
        if not self.keep_definition and definition_span(text, self.name):
            text = respell_definition(text, self.name, self.ret, self.params)
        if not local:      # the view came from another header: spell it in the unit
            bp = self.base_proto[unit]
            params = ', '.join(bp['params']) if bp['params'] else ''
            local = [f'extern {bp["ret"]} {self.name}({params});']
            text = add_line_after_includes(text, local[0], self.name)
        ed.write(unit, text)
        v = self.check(unit, base)
        if v['status'] in GOOD:
            st['on'] = [False] * len(tg)
            st['include'] = False
            st['local_text'] = text
            return dict(status='local_view', local=local, first=first)
        ed.write(unit, self.render(st['start'], tg, [t['kind'] == 'strip' for t in tg]))
        return dict(status='unresolved', first=first, local_view_tried=local, local_view_verdict=v)

    def keep_needed(self, ed, units, status, state, originals, base, base_keys):
        """Units that need their own view keep it where it was (no declaration moves into a .c file): the files
        their view came from and the units themselves go back to their original text; every unit is then
        compiled again, and a unit that now differs or fails (it sees a kept view and the owner header) also
        goes back to its original text."""
        own = [u for u in units if status[u]['status'] in ('local_view', 'unresolved')]
        keep = sorted({src.rsplit(':', 1)[0] for u in own for src in self.base_proto[u]['sources']}
                      - {self.header})
        for rel in keep + own:
            if rel in originals:
                ed.write(rel, originals[rel])
        for u in own:
            state[u]['on'] = [False] * len(state[u]['toggles'])
            state[u]['include'] = False
            status[u] = dict(status='own_view', first=status[u].get('first'),
                             view=self.base_proto[u]['effective'], sources=self.base_proto[u]['sources'])
        keys = self.keys(units)
        after = self.compile(units, keys)
        for u in units:
            if u in own:
                continue
            v = self.verdict(base[u], after[u], keys[u] == base_keys[u])
            if v['status'] not in GOOD:
                ed.write(u, originals[u])
                state[u]['on'] = [False] * len(state[u]['toggles'])
                state[u]['include'] = False
                status[u] = dict(status='own_view', reason='sees a kept view', first=v,
                                 view=self.base_proto[u]['effective'], sources=self.base_proto[u]['sources'])
        self.kept_declarations = keep

    def strip_only(self, apply=False):
        """No declaration changes: in every unit whose effective prototype is --proto, remove the value casts
        on call arguments and results that the prototype makes redundant; a unit keeps a removal only when it
        compiles identical (all removals at once, else one at a time, greedy).  Returns the result dict."""
        self.keep_definition = True
        units = self.units()
        base_keys = self.keys(units)
        base = self.compile(units, base_keys)
        seen = self.base_prototypes(units)
        want = f'{canon(self.ret)} ({",".join(canon(p) for p in self.params)})'
        result = dict(function=self.name, proto=self.proto, mode='strip_only', units=len(units), per_unit={})
        with Edits(self.root) as ed:
            for u in units:
                eff = seen[u]['effective']
                ret, _, params = eff.partition(' (')
                got = f'{canon(ret)} ({",".join(canon(p) for p in params.rstrip(")").split(",") if p)})'
                if '__error__' in base[u] or got != want:
                    result['per_unit'][u] = dict(status='skipped', view=eff)
                    continue
                text = (self.root / u).read_text(errors='replace')
                tg = [t for t in self.toggles(text, seen[u]['params'], seen[u]['ret']) if t['kind'] == 'strip']
                if not tg:
                    result['per_unit'][u] = dict(status='no_cast')
                    continue
                on = [True] * len(tg)
                ed.write(u, self.render(text, tg, on))
                if self.check(u, base[u])['status'] not in GOOD:
                    on = [False] * len(tg)
                    for k in range(len(tg)):
                        trial = list(on)
                        trial[k] = True
                        ed.write(u, self.render(text, tg, trial))
                        if self.check(u, base[u])['status'] in GOOD:
                            on = trial
                ed.write(u, self.render(text, tg, on))
                result['per_unit'][u] = dict(
                    status='stripped' if any(on) else 'kept',
                    casts_removed=[(t['line'], t['function'], t['arg'], t['cast']) for t, f in zip(tg, on) if f],
                    casts_kept=[(t['line'], t['function'], t['arg'], t['cast']) for t, f in zip(tg, on) if not f])
                if not any(on):
                    ed.write(u, text)
            result['casts_removed'] = sum(len(s.get('casts_removed', ())) for s in result['per_unit'].values())
            result['casts_kept'] = sum(len(s.get('casts_kept', ())) for s in result['per_unit'].values())
            if apply:
                ed.saved.clear()
                result['applied'] = True
        return result

    def check(self, unit, base):
        key = self.key(unit)
        out = self.compile([unit], {unit: key})[unit]
        return self.verdict(base, out, False)


GOOD = ('identical', 'same_text', 'repaired', 'local_view', 'own_view')


def write_patch(root, originals, texts, path):
    import difflib
    with open(path, 'w') as fh:
        for rel in sorted(texts):
            if texts[rel] == originals[rel]:
                continue
            fh.writelines(difflib.unified_diff(originals[rel].splitlines(True), texts[rel].splitlines(True),
                                               'a/' + rel, 'b/' + rel))


def write_tsv(path, result):
    with open(path, 'w') as fh:
        fh.write('unit\tstatus\tdetail\n')
        for u, s in sorted(result['per_unit'].items()):
            detail = {k: v for k, v in s.items() if k != 'status'}
            fh.write(f'{u}\t{s["status"]}\t{json.dumps(detail)}\n')


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('name')
    ap.add_argument('--header', required=True)
    ap.add_argument('--proto', required=True)
    ap.add_argument('--root', default='.')
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--cache')
    ap.add_argument('--keep-definition', action='store_true')
    ap.add_argument('--no-strip', action='store_true')
    ap.add_argument('--fallback', action='store_true')
    ap.add_argument('--apply', action='store_true')
    ap.add_argument('--json')
    ap.add_argument('--tsv')
    ap.add_argument('--patch', help='write the planned rewrite (before fallback) here before compiling')
    ap.add_argument('--keep-needed', action='store_true',
                    help='with --fallback: units needing their own view keep it where it was (see keep_needed)')
    ap.add_argument('--final-patch', help='write the rewrite after fallback here (apply it with git apply)')
    ap.add_argument('--strip-only', action='store_true',
                    help='no declaration change: remove the argument/result casts --proto makes redundant in the '
                         'units that already see it, kept per unit only when identical (see Trial.strip_only)')
    args = ap.parse_args(argv)
    trial = Trial(args.root, args.name, args.header, args.proto, args.jobs, args.cache,
                  log=lambda m: print(m, file=sys.stderr))
    if args.strip_only:
        result = trial.strip_only(args.apply)
        if args.json:
            Path(args.json).write_text(json.dumps(result, indent=1))
        print(json.dumps({k: result.get(k) for k in ('proto', 'units', 'casts_removed', 'casts_kept', 'applied')}))
        return 0
    result = trial.run(args.keep_definition, not args.no_strip, args.fallback, args.apply, args.patch,
                       args.final_patch, args.keep_needed)
    if args.json:
        Path(args.json).write_text(json.dumps(result, indent=1))
    if args.tsv:
        write_tsv(args.tsv, result)
    print(json.dumps({k: result.get(k) for k in ('proto', 'units', 'counts', 'declarations_before', 'casts_removed',
                                                 'casts_kept', 'casts_added', 'local_views', 'own_views', 'kept_declarations',
                                                 'includes_added',
                                                 'all_identical', 'applied')}))
    return 0


if __name__ == '__main__':
    sys.exit(main())
