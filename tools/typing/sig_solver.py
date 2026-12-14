#!/usr/bin/env python3
"""Signature-consensus solver: one canonical prototype per function, decided by object bytes.

    sig_solver.py solve --header include/dungeon/item.h --out DIR [--names N...] [--all-names] [--workers 8]
    sig_solver.py apply --decisions DIR/decisions.json --out DIR [--prove] [--workers 8]   (tools/typing/sig_txn.py)

`solve` (read-only for tracked files):
  1. census (sig_census.py): the names the header owns with two or more signature spellings across src/
     and include/ (or every owned name with --all-names), their definitions, declaration sites and users;
  2. ABI facts (abi_facts.py) of each callee and its call sites from the built objects;
  3. probes (sig_probe.py): every TU that defines or uses a name is compiled at its production recipe with
     the hide construction - a control (today's spelling, which must equal the production object), the
     definition's prototype 'D', the width-rule prototype 'W' (ABI-wide return, narrowing moved into the
     definition body), and per-axis variants (return only / parameters only) to explain a refusal;
  4. consensus (sig_consensus.py) -> DIR/decisions.json (unified names with their prototype) and
     DIR/floors.jsonl (refusals in ledger/prototype_floors.jsonl form).
Names already in ledger/prototype_floors.jsonl are skipped (never re-tried) unless --retry-floors.
Bytes alone never make agreement: a site whose own declaration differs in kind from the definition (a pointer
where the definition has an integer, two record pointer types) refuses with `pointer_kind` even when its probe
is neutral; a site no recipe compiles is left out only when it declares the definition's own text; a definition
linked into images of several containers is several routines (name hold `defined_in_several_images`).

`floors` never drops or replaces a row that carries reviewed evidence (REVIEWED_FIELDS: per-call arity evidence
and route, arity decision, settlements, chosen/candidate spellings, callback contract; or the evidence of another
tool, or a reason text) unless --replace-reviewed names it; it prints the disagreement and keeps the row.  --output writes the
result elsewhere (a dry run that leaves the tree's ledger alone).

`floors --reword-reviewed NAME --reason-file FILE` replaces the reason text of one reviewed floor row (ruling 24: a
reviewed row is changed only by its tool) and keeps the review mark and every other field byte-equal.  It refuses
(the row kept, exit 2) an empty text, a row the solver alone wrote, and a text that names a src/ or include/ path
that does not exist or is not among the row's blocking entries' paths or its definition, owner or header path.  It prints the
old and the new text, and notes (without refusing) a word that names the innermost folder or the file of a file
declaring the name that is not a blocking entry (`Golem` for include/dungeon/monster/golem/...).

`apply` (sig_txn.py) writes one owning-header transaction from decisions.json and proves it with the
build-graph proof (tools/build/affected.py when present, else the recipe-closure fallback).
"""
from __future__ import annotations

import argparse
from collections import defaultdict
import hashlib
import json
import os
import re
from pathlib import Path
import subprocess
import sys
import time

HERE = Path(__file__).resolve()
TOOLS = HERE.parents[1]
for p in (str(HERE.parent), str(TOOLS), str(TOOLS / 'headers')):
    if p not in sys.path:
        sys.path.insert(0, p)
import atomic_io  # noqa: E402

import abi_facts as A  # noqa: E402
import sig_census as C  # noqa: E402
import sig_consensus as K  # noqa: E402
import sig_probe as S  # noqa: E402

FLOORS = 'ledger/prototype_floors.jsonl'
NATIVE = set()          # recipe ids built by the native (genuine ASPSX) module builder: probed in place


def recipe_index(root, containers=None):
    """({source: [overlay recipe ids compiled from it]}, {file: [recipes listing it as a dependency]}).
    With `containers` (a dict), it also receives {source: {container of every image that links code compiled
    from it, a placed copy (projection) included}}."""
    by_source, by_dep = defaultdict(list), defaultdict(list)
    # Only recipes some registered image links carry bytes worth keeping; unlinked facades are left to
    # natcheck (their build/obj objects need not reproduce, and the build-graph proof does not select them).
    linked = defaultdict(set)
    for p in sorted((Path(root) / 'build/.state/images').glob('*.json')):
        image = json.loads(p.read_bytes())
        for u in image.get('units', ()):
            linked[u['recipe']].add(Path(image.get('container') or p.stem).stem)   # e.g. TOWN_TOWN
    for p in sorted((Path(root) / 'build/.state/recipes').glob('*.json')):
        spec = json.loads(p.read_bytes())
        if containers is not None and p.stem in linked:
            owner = (spec.get('projection') or {}).get('owner') or spec.get('source')
            containers.setdefault(owner, set()).update(linked[p.stem])
        if spec.get('projection') or not spec.get('wrapper', '').endswith('cc.sh') or p.stem not in linked:
            continue
        by_source[spec.get('source')].append(p.stem)
        if spec.get('assembler') == 'genuine_aspsx_verified':
            NATIVE.add(p.stem)
        for d in spec.get('dependencies', ()):
            if d.endswith('.c'):
                by_dep[d].append(p.stem)
    return by_source, by_dep


def normalise_decl(text, name):
    """(ret, params) of a single declaration/definition text."""
    prefix, params = S.split_proto(text, name)
    return S.ret_text(prefix), ' '.join(params.split())


class Solver:
    def __init__(self, root, workers=8, log=print, census=None, facts=None, abi_cache=None, sdk_owners=False,
                 slus_compare=False):
        self.root = Path(root).resolve()
        self.log = log
        self.workers = workers
        # slus_compare: a name declared in a header the SLUS partition recipes read is solved instead of held;
        # its decision lists those headers (`slus_compare`) and the object compare of the applied batch
        # (tools/build/affected.py prove, which compiles the SLUS recipes) accepts or drops it
        self.slus_compare = slus_compare
        self.census = census or C.Census(self.root, log=log, sdk_owners=sdk_owners)
        if facts is None:
            scan = A.scan(self.root, abi_cache or self.root / 'build/abi_facts.json.gz', workers, log=log)
            facts = A.Facts(self.root, scan)
        self.facts = facts
        self.containers = {}
        self.by_source, self.by_dep = recipe_index(self.root, self.containers)
        self.sdk = {}
        # headers the SLUS partition recipes read (through build_slus/include): the prober does not compile
        # SLUS recipes, so an overlay name declared in one of them is held instead of failing the proof
        self.slus_headers = set()
        for p in (self.root / 'build/.state/slus-recipes').glob('*.json'):
            for d in json.loads(p.read_bytes()).get('dependencies', ()):
                if d.startswith('build_slus/include/'):
                    self.slus_headers.add(d[len('build_slus/'):])

    def definition_containers(self, info):
        """Containers of the images that link the name's (non-static) definition, placed copies included."""
        out = set()
        for d in info.definitions:
            if not d.static:
                out |= getattr(self, 'containers', {}).get(d.path, set())
        return out

    def recipe_source(self, rid):
        return json.loads((self.root / 'build/.state/recipes' / (rid + '.json')).read_bytes())['source']

    def text(self, rel):
        return (self.root / rel).read_bytes().decode('utf-8', 'surrogateescape')

    # ---- planning
    def site_keys(self, info, path, is_def, header_sites):
        """Signature keys of the declarations a TU sees of the name: its own, else (a user) the first header
        declaration in its include closure; [] for a definition's own file or a TU that sees none."""
        own = [s.key for s in getattr(info, 'sites', ()) if s.path == path and not s.in_header
               and getattr(s, 'key', None)]
        if own or is_def or not header_sites:
            return own
        closure = self.census.corpus.closure(path)
        seen = sorted(((closure.index(s.path), s.start, s) for s in header_sites if s.path in closure),
                      key=lambda x: x[:2])
        return [seen[0][2].key] if seen and getattr(seen[0][2], 'key', None) else []

    def plan_name(self, info):
        """(definition dict, [site plans with tasks]) for one name; a site plan lists its probe tasks."""
        name = info.name
        row = info.row
        dproto = row.proto
        d_ret, d_params = normalise_decl(dproto, name)
        d_arity = len([p for p in d_params.split(',') if p.strip() and p.strip() != 'void'])
        definition = dict(path=row.definition.path, proto=dproto, ret=d_ret, params=d_params, arity=d_arity,
                          key=info.def_keys[0] if len(set(getattr(info, 'def_keys', ()))) == 1 else None)
        # an SDK name's prototype is its stand-in header's: no width-rule variant (there is no body to narrow)
        w_ret = None if getattr(row, 'kind', '') == 'sdk' else K.wide_return(d_ret)
        cands = {'D': S.proto(d_ret, name, d_params)}
        if w_ret:
            cands['W'] = S.proto(w_ret, name, d_params)
        def_paths = {d.path for d in info.definitions if not d.static}
        import plan as P
        types = dict(type_headers=[P.include_token(t) for t in row.type_headers], tags=list(row.tags))
        header_sites = [s for s in info.sites if s.in_header]
        plans = []
        for path in sorted(set(info.users) | def_paths):
            is_def = path in def_paths
            site = dict(path=path, is_def=is_def, tasks=[], results={}, detail={},
                        keys=self.site_keys(info, path, is_def, header_sites))
            plans.append(site)
            rids = self.by_source.get(path, [])
            if not rids:
                base = Path(path).name
                # (a recipe whose source is a placement copy not written in this checkout includes nothing here)
                includers = [r for r in self.by_dep.get(path, ())
                             if (self.root / self.recipe_source(r)).is_file()
                             and base in self.text(self.recipe_source(r))]
                if includers:
                    site['blocked'] = 'unprobeable:included_fragment'
                else:
                    site['unbuilt'] = True     # no recipe compiles it: no bytes to keep (natcheck still does)
                continue
            text = self.text(path)
            local = S.local_decls(text, name)
            if any(n > 1 for _, _, n, _ in local):
                site['blocked'] = 'unprobeable:multi_declarator'
                continue
            spans = [(a, b) for a, b, _, _ in local]
            spelling, ctrl_decl = None, None
            if local:
                spelling = normalise_decl(local[0][3], name)
            elif not is_def:
                closure = self.census.corpus.closure(path)
                # (a header can declare the name twice: order by position, never by SiteInfo)
                hs = sorted(((closure.index(s.path), s.start, s) for s in header_sites if s.path in closure),
                            key=lambda x: x[:2])
                if hs:
                    s0 = hs[0][2]
                    if s0.ndecl > 1:
                        site['blocked'] = 'unprobeable:multi_declarator_header'
                        continue
                    spelling = normalise_decl(s0.text, name)
                    ctrl_decl = S.proto(spelling[0], name, spelling[1]) if spelling[1] else \
                        S.proto(spelling[0], name, '')
            site['spelling'] = None if spelling is None else S.proto(spelling[0], name, spelling[1])
            if spelling is not None:
                params = spelling[1]
                site['arity'] = None if params == '' else \
                    len([p for p in params.split(',') if p.strip() and p.strip() not in ('void', '...')])
            variants = {'control': S.hide_variant(text, name, decl=ctrl_decl)}
            try:
                variants['D'] = S.hide_variant(text, name, spans, cands['D'], **types)
                if 'W' in cands:
                    variants['W'] = S.hide_variant(text, name, spans, cands['W'],
                                                   def_rewrite=(w_ret, d_ret) if is_def else None, **types)
                if spelling is not None and not is_def:
                    s_ret, s_params = spelling
                    if s_params != d_params:
                        variants['par_D'] = S.hide_variant(text, name, spans, S.proto(s_ret, name, d_params),
                                                           **types)
                    if s_ret != d_ret:
                        variants['ret_D'] = S.hide_variant(text, name, spans, S.proto(d_ret, name, s_params))
                    if w_ret and s_ret != w_ret:
                        variants['ret_W'] = S.hide_variant(text, name, spans, S.proto(w_ret, name, s_params))
            except ValueError as exc:
                site['blocked'] = 'unprobeable:' + str(exc)[:80]
                continue
            for rid in rids:
                for key, vtext in variants.items():
                    site['tasks'].append(dict(key='%s|%s|%s|%s' % (name, path, rid, key), recipe=rid,
                                              text=vtext))
                if rid in NATIVE:      # proxy calibration: the unmodified text through the same pipeline
                    site['tasks'].append(dict(key='%s|%s|%s|%s' % (name, path, rid, 'production'), recipe=rid,
                                              text=None))
            site['recipes'] = rids
        return definition, plans

    # ---- solving
    def solve(self, names, out=None):
        infos = [self.census.info(n) for n in names]
        work = []
        decisions = []
        for info in infos:
            hold = None
            if info.owner is None:
                hold = info.row.reason if info.row is not None else 'no_definition'
            elif len({d.path for d in info.definitions if not d.static}) > 1:
                hold = 'multiple_definitions'
            elif len(self.definition_containers(info)) > 1:
                # one source linked into images of several containers: one routine per image, each image keeps
                # its own declarations (they are never one owning prototype)
                hold = 'defined_in_several_images:' + ','.join(sorted(self.definition_containers(info)))
            elif info.header_users:
                hold = 'header_reference:' + info.header_users[0]
            elif not self.slus_compare and info.owner not in self.slus_headers and any(
                    s.in_header and s.path in self.slus_headers for s in info.sites):
                hold = 'slus_consumer_unprobed:' + next(s.path for s in info.sites
                                                         if s.in_header and s.path in self.slus_headers)
            if hold:
                decisions.append(K.decide(info.name, info.owner, dict(path=None, proto=None, ret='', arity=None),
                                          [], self.facts.summary(info.name), hold=hold))
                continue
            definition, plans = self.plan_name(info)
            work.append((info, definition, plans))
        tasks = [t for _, _, plans in work for s in plans for t in s['tasks']]
        self.log('probing %d names: %d compiles over %d TU sites' % (
            len(work), len(tasks), sum(len(p) for _, _, p in work)))
        results = {}
        if tasks:
            t0 = time.monotonic()
            pool = S.Workers(self.root, min(self.workers, max(1, len(tasks))))
            try:
                for t, r in zip(tasks, pool.map(tasks)):
                    results[t['key']] = r
            finally:
                pool.close()
            self.log('probes: %d compiles, %.0f s wall, %.0f s compile' % (
                len(tasks), time.monotonic() - t0, pool.seconds))
        for info, definition, plans in work:
            sites = []
            for s in plans:
                if s.get('blocked') or s.get('unbuilt'):
                    sites.append(s)
                    continue
                calibrated, res, detail = True, {}, {}
                for rid in s['recipes']:
                    get = lambda k: results['%s|%s|%s|%s' % (info.name, s['path'], rid, k)]
                    ctrl = get('control')
                    if rid in NATIVE:
                        prod = get('production')
                        if 'error' in prod:
                            calibrated = False
                            detail['control'] = prod['error'][-300:]
                            continue
                    else:
                        prod = dict(blob=(self.root / 'build/obj' / (rid + '.o')).read_bytes())
                    if 'error' in ctrl or A.object_difference(prod['blob'], ctrl['blob']) is not None:
                        calibrated = False
                        detail['control'] = ctrl.get('error', '')[-300:] or \
                            A.object_difference(prod['blob'], ctrl['blob'])
                        continue
                    for t in s['tasks']:
                        k = t['key'].rsplit('|', 1)[1]
                        if k in ('control', 'production') or not t['key'].startswith('%s|%s|%s|' % (info.name, s['path'], rid)):
                            continue
                        diff = S.compare(ctrl, get(k))
                        verdict = 'neutral' if diff is None else 'error' if diff.get('kind') == 'error' else 'changed'
                        if res.get(k) in (None, 'neutral'):
                            res[k] = verdict
                        if diff is not None:
                            detail[k] = diff
                site = {k: v for k, v in s.items() if k != 'tasks'}
                site.update(calibrated=calibrated, results=res, detail=detail)
                sites.append(site)
            sdk = getattr(info.row, 'kind', '') == 'sdk'
            dec = K.decide(info.name, info.owner, definition, sites, self.facts.summary(info.name),
                           candidates=('D',) if sdk else ('D', 'W'))
            slus = sorted({s.path for s in info.sites if s.in_header and s.path in self.slus_headers
                           and s.path != info.owner})
            if self.slus_compare and slus:
                dec['slus_compare'] = slus
            if self.sdk and info.name in self.sdk and (info.owner or '').startswith('include/sdk/'):
                dec['sdk_prototype'] = self.sdk[info.name]       # ranking evidence only; bytes decide
            dec['site_results'] = [dict(path=s['path'], is_def=s.get('is_def'), spelling=s.get('spelling'),
                                        blocked=s.get('blocked'), calibrated=s.get('calibrated'),
                                        unbuilt=s.get('unbuilt'), kind_clash=K.kind_clash(
                                            next(iter(s.get('keys') or ()), None), definition.get('key')),
                                        results=s.get('results'),
                                        detail={k: (v if not isinstance(v, dict) or v.get('kind') != 'error'
                                                    else dict(v, detail=v['detail'][-240:]))
                                                for k, v in (s.get('detail') or {}).items()})
                                   for s in sites]
            decisions.append(dec)
        return decisions


# A floor row carries REVIEWED evidence when a review (not the solver's own probe) wrote part of it: per-call arity
# evidence and its route (tools/typing/floor_arity.py; the SD_Call row's town settlements), an arity decision,
# settlements, chosen/candidate spellings or a callback contract, a reason text (the solver writes none on a floor it
# records), or an evidence block of another tool (a per-TU compile, a source review).  The solver never drops or replaces such a row on its own verdict: it keeps the row
# and reports the disagreement, unless the row's name is given with --replace-reviewed.
REVIEWED_FIELDS = ('arity_evidence', 'arity_route', 'arity_decision', 'settlements', 'chosen', 'candidates',
                   'callback_contract')
SOLVER_TOOLS = ('tools/typing/sig_solver.py', 'tools/typing/sig_probe.py')


def reviewed(row):
    """The fields that mark a floor row as reviewed (empty when the solver alone wrote it)."""
    if not row:
        return []
    marks = [k for k in REVIEWED_FIELDS if row.get(k)]
    if row.get('reason'):
        marks.append('reason')        # the solver writes a reason only for name holds, which are never recorded
    tool = (row.get('evidence') or {}).get('tool')
    if tool and tool not in SOLVER_TOOLS:
        marks.append('evidence.tool')
    return marks


def keeps_review(prev, rec):
    """True when `rec` keeps every reviewed field of `prev` and its status, class and reason (a refresh)."""
    return all(rec.get(k) == prev.get(k) for k in REVIEWED_FIELDS + ('status', 'floor_class', 'reason')
               if k in prev) and rec.get('evidence', {}).get('tool') == (prev.get('evidence') or {}).get('tool')


_INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*([<"])([^>"\n]+)[>"]', re.M)


def include_closure(root, rel):
    """The file and the files it includes, transitively, in include order (quoted names from its own folder first,
    then include/); names that resolve to no file are left out."""
    root, seen, todo = Path(root), [], [rel]
    while todo:
        cur = todo.pop(0)
        if cur in seen or not (root / cur).is_file():
            continue
        seen.append(cur)
        for kind, inc in _INCLUDE.findall((root / cur).read_text(errors='replace')):
            here = os.path.dirname(cur)
            for cand in ([os.path.normpath(os.path.join(here, inc))] if kind == '"' else []) + \
                    [os.path.normpath(os.path.join('include', inc))]:
                if (root / cand).is_file():
                    todo.append(cand)
                    break
    return seen


class DeclarationFinder:
    """The file that holds a blocking spelling, as the ledger's integrity check reads it: a blocking entry is checked
    at its `declaration` cell (else its `path`), and the spelling must parse as a declaration of the name there
    (tools/lint/decl_agreement normalisation: parameter names, spacing, struct keywords and scalar aliases aside)."""

    def __init__(self, root):
        sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'lint'))
        import decl_agreement as D
        self.D, self.root = D, Path(root)
        self.aliases = D.scalar_aliases(self.root)
        self.cache = {}

    @staticmethod
    def _sig(found):
        return found[3], None if found[4] is None else tuple(found[4])

    def signature(self, spelling, name):
        found = self.D.declarations(spelling.rstrip().rstrip(';') + ';', {name}, self.aliases)
        return self._sig(found[0]) if found else None

    def declares(self, rel, name):
        key = (rel, name)
        if key not in self.cache:
            text = (self.root / rel).read_text(errors='replace')
            self.cache[key] = {self._sig(d) for d in self.D.declarations(text, {name}, self.aliases)} \
                if name in text else set()
        return self.cache[key]

    def locate(self, path, spelling, name):
        """The first file of `path`'s include closure (the file itself first) that declares `spelling`, or None."""
        want = self.signature(spelling, name) if spelling else None
        if want is None:
            return None
        return next((rel for rel in include_closure(self.root, path) if want in self.declares(rel, name)), None)


def with_declarations(rec, finder):
    """The record's blocking entries with a `declaration` cell (the file that holds the spelling) where the solver
    left none; an entry whose spelling no file of its closure declares keeps none (and is reported by the caller)."""
    missing = []
    for b in rec.get('blocking') or []:
        if b.get('declaration') or not b.get('spelling') or not b.get('path'):
            continue
        found = finder.locate(b['path'], b['spelling'], rec['name'])
        if found:
            b['declaration'] = found
        else:
            missing.append(b['path'])
    return missing


def kinds(row):
    """The disagreement kinds a floor row describes: its class and its blocking entries' reasons."""
    out = {(b.get('reason') or '').split(':')[0] for b in row.get('blocking') or []} | {row.get('floor_class')}
    return {k for k in out if k}


def refresh_reviewed_row(prev, d, evidence, finder):
    """(row, None) for a reviewed floor row whose name still disagrees: every field the review wrote (reason, ABI
    facts, class, arity evidence, settlements, ...) byte-equal, only the blocking entries re-derived from the
    decision, each with its declaration cell.  (None, why) when the refresh must not be done: the decision is not
    a refusal (a drop needs its own proof), it is a refusal of a kind the row does not describe, or a re-derived
    entry cannot be found in the tree."""
    if d.get('status') != 'refused' or d.get('floor_class') == 'name_hold':
        return None, 'the solver says %s%s: a drop needs its own proof' % (
            d.get('status'), (' (%s)' % d.get('reason')) if d.get('floor_class') == 'name_hold' else '')
    fresh = K.floor_record(d, evidence)
    new_kinds, old_kinds = kinds(fresh), kinds(prev)
    if new_kinds - old_kinds:
        return None, 'the re-derived disagreement is %s; the row describes %s (a human decides)' % (
            ', '.join(sorted(new_kinds)), ', '.join(sorted(old_kinds)))
    missing = with_declarations(fresh, finder)
    if missing:
        return None, 'no file declares the re-derived spelling for %s' % ', '.join(missing)
    row = json.loads(json.dumps(prev))
    row['blocking'] = fresh['blocking']
    return row, None


def static_unified_proof(root, name):
    """(proof text, None) when the declaration check (tools/lint/decl_agreement.py) finds exactly one definition of
    `name` under src/ and include/, every other declaration of it equal to that definition's prototype after the
    check's normalisation, and no disagreeing and no unprototyped site; else (None, the reason).  For a name the
    probe could compile at no site (no_probed_site): the floor's disagreement is then gone by the text alone."""
    lint = str(TOOLS / 'lint')
    if lint not in sys.path:
        sys.path.insert(0, lint)
    import decl_agreement as D
    root = Path(root)
    aliases = D.scalar_aliases(root)
    needle = re.compile(r'\b' + re.escape(name) + r'\s*\(')
    entries = []
    for top in ('src', 'include'):
        if not (root / top).is_dir():
            continue
        for p in sorted((root / top).rglob('*')):
            if p.suffix not in ('.c', '.h') or not p.is_file():
                continue
            text = p.read_text(errors='replace')
            if needle.search(text):
                rel = p.relative_to(root).as_posix()
                entries += [(rel, e) for e in D.declarations(text, {name}, aliases) if e[0] == name]
    defs = [(f, e) for f, e in entries if e[2] == 'def']
    decls = sorted(((f, e) for f, e in entries if e[2] == 'decl'), key=lambda fe: (fe[0], fe[1][1]))
    if len(defs) != 1:
        return None, '%d definitions (%s): a static proof needs exactly one' % (
            len(defs), ', '.join(sorted({D.show_signature(e) for _, e in defs})) or 'none')
    def_file, definition = defs[0]
    text = D.show_signature(definition)
    if getattr(definition, 'narrowed', None):
        # a K&R definition whose formals are narrower than their promotions: a prototype can agree with it by
        # convention (promoted types) or by the GNU override (declared types), never by text; it keeps its hold
        return None, '%s:%d is a K&R definition %s with formals narrower than their promotion (positions %s): ' \
            'a static proof needs a prototyped definition' % (def_file, definition[1], text,
                                                             ','.join(map(str, definition.narrowed)))
    for f, e in decls:
        kinds = D.site_kinds(e, definition)
        if kinds:
            return None, '%s:%d declares %s (%s) against the definition %s' % (
                f, e[1], D.show_signature(e), ', '.join(sorted(kinds)), text)
        if D.show_signature(e) != text:
            return None, "%s:%d declares %s, not the definition's text %s" % (f, e[1], D.show_signature(e), text)
    problems, _, sites = D.scan_sites(root, {name})
    unproto = [s for found in sites.values() for s in found if 'unprototyped' in s['kinds']]
    if problems or unproto:
        return None, 'the declaration check finds %d disagreeing and %d unprototyped sites' % (
            len(problems), len(unproto))
    return ("%d declaration sites (%s) equal the one definition %s (%s:%d) after the declaration check's "
            "normalisation; 0 disagreeing, 0 unprototyped; the probe compiled no site (no_probed_site)"
            % (len(decls), ', '.join('%s:%d' % (f, e[1]) for f, e in decls), text, def_file, definition[1])), None


def record_floors(root, decisions_path, txn_path=None, drop_unified=False, replace_reviewed=(), output=None,
                  refresh_reviewed=()):
    """Upsert ledger/prototype_floors.jsonl: refused names not applied, and the per-site floors of names
    applied partially (one record per name; a later solve replaces it).  With drop_unified, a recorded
    floor whose re-solve on the current tree is `unified` (no declaration disagrees any more, e.g. a
    transaction outside the solver removed the blocking spelling) is dropped instead of left citing a
    declaration that no longer exists; a name the probe could compile at no site (name_hold, no_probed_site) is
    dropped only by static_unified_proof, which the drop prints with the removed row.  A row with reviewed evidence (reviewed()) is never dropped or
    replaced unless its name is in replace_reviewed: the disagreement is printed and the row kept.  A name in
    refresh_reviewed keeps its reviewed row with only the blocking entries re-derived (refresh_reviewed_row), or is
    refused and kept as it is.  Every blocking entry written carries the declaration cell the integrity check reads.
    `output` writes the result there instead of the tree's ledger."""
    data = json.loads(decisions_path.read_text())
    txn = json.loads(txn_path.read_text()) if txn_path else dict(names={})
    applied = txn.get('names', {}) if txn.get('verdict') == 'PASS' else {}
    ledger = root / FLOORS
    old = K.load_floors(ledger)
    evidence = dict(tree=data.get('tree'), tool='tools/typing/sig_solver.py', header=data.get('header'))
    n_new = 0
    kept = []
    finder = DeclarationFinder(root)

    def guarded(name, verdict, rec=None):
        """True when the reviewed row of `name` must stay (printed)."""
        marks = reviewed(old.get(name))
        if not marks or name in replace_reviewed or (rec is not None and keeps_review(old[name], rec)):
            return False
        kept.append(name)
        print('kept reviewed floor %s (%s): the solver says %s; pass --replace-reviewed %s to take it'
              % (name, ', '.join(marks), verdict, name))
        return True

    for d in data['decisions']:
        name = d['name']
        if name in refresh_reviewed:
            if name not in old:
                print('refresh refused %s: no recorded floor row' % name)
                continue
            row, why = refresh_reviewed_row(old[name], d, evidence, finder)
            if why:
                print('refresh refused %s: %s; the row is kept as it is' % (name, why))
                continue
            print('refreshed reviewed floor %s: %d blocking entries re-derived, every other field kept'
                  % (name, len(row['blocking'])))
            old[name] = row
            n_new += 1
            continue
        if drop_unified and d.get('status') == 'unified' and name not in applied:
            if name in old and guarded(name, 'unified'):
                continue
            if old.pop(name, None) is not None:
                print('dropped floor %s: unified on the current tree' % name)
            continue
        if drop_unified and name in old and name not in applied and d.get('status') == 'refused' \
                and d.get('floor_class') == 'name_hold' and d.get('reason') == 'no_probed_site':
            # the probe could compile no site (sources no recipe builds for it): a static proof instead
            proof, why = static_unified_proof(root, name)
            if why:
                print('static drop refused %s: %s; the row is kept as it is' % (name, why))
                continue
            if guarded(name, 'unified by static proof (%s)' % proof):
                continue
            print('dropped floor %s: unified on the current tree by static proof: %s; the row removed: %s'
                  % (name, proof, json.dumps(old.pop(name), sort_keys=True, default=str)))
            continue
        if name in applied:
            if applied[name]['status'] != 'partial':
                if name in old and guarded(name, 'applied (%s)' % applied[name]['status']):
                    continue
                old.pop(name, None)
                continue
            sites = [f for f in txn.get('floor_sites', []) if f['name'] == name]
            reasons = {f['reason'] for f in sites}
            floor = next((c for c in K.FLOOR_ORDER + ('pointer_kind',) if c in reasons), 'return_width')
            rec = K.floor_record(dict(d, status='partial', floor_class=floor,
                                      blocking=[dict(path=f['path'], is_def=False, spelling=f.get('spelling'),
                                                     reason=f['reason'], declaration=f.get('declaration'))
                                                for f in sites]), evidence)
        elif d['status'] == 'refused' and d.get('floor_class') != 'name_hold':
            # name holds (no owner, header references, unprobed SLUS consumers...) are tool limits, not
            # floors: they stay re-triable
            rec = keep_classified(old.get(name), K.floor_record(d, evidence))
        else:
            continue
        if name in old and guarded(name, '%s %s' % (rec.get('status'), rec.get('floor_class')), rec):
            continue
        for path in with_declarations(rec, finder):
            print('floor %s: no file of %s declares its blocking spelling (entry without a declaration cell)'
                  % (name, path))
        old[name] = rec
        n_new += 1
    target = Path(output) if output else ledger
    target.parent.mkdir(parents=True, exist_ok=True)
    atomic_io.write_text(target, ''.join(json.dumps(old[k], sort_keys=True, default=str) + '\n' for k in sorted(old)))
    print('%s: %d records (%d written from %s; %d reviewed rows kept)' % (
        target if output else FLOORS, len(old), n_new, decisions_path, len(kept)))
    return 0


def declaring_files(root, name, finder):
    """src/ and include/ files that declare `name` (any spelling), as the integrity check parses declarations."""
    out = []
    for top in ('src', 'include'):
        for path in sorted((Path(root) / top).rglob('*')):
            if path.suffix not in ('.c', '.h', '.inc') or not path.is_file():
                continue
            rel = path.relative_to(root).as_posix()
            if finder.declares(rel, name):
                out.append(rel)
    return out


def path_words(rel):
    """Lower-case folder and file-stem words of a path, outermost first: include/dungeon/monster/golem/x_g00034.h
    gives [dungeon, monster, golem, x_g00034] (the top folder and the suffix left out)."""
    parts = rel.split('/')[1:]
    return [w.lower() for w in parts[:-1] + [os.path.splitext(parts[-1])[0]] if w] if parts else []


def reword_problems(root, row, text, finder):
    """(problems, notes) of `text` as the reason of `row`.  problems (refuse): a src/ or include/ path the text names
    that does not exist, or that is not one the row cites (its blocking entries' declaration and path cells, the
    definition, owner and header; not partition sites, which may accept the definition).  notes (printed only): a word that names the innermost
    folder or the file of a file declaring the name that the row's blocking entries, definition, owner and header
    do not cite (`Golem` for include/dungeon/monster/golem/x.h): prose is not parsed, the reader decides."""
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'lint'))
    import ledger_integrity as I
    name = row['name']
    definition = row.get('definition') if isinstance(row.get('definition'), dict) else {}
    own = {definition.get('path'), row.get('owner'), (row.get('evidence') or {}).get('header')}
    for b in row.get('blocking') or []:
        own |= {b.get('declaration'), b.get('path')}
    own.discard(None)
    cited = set(own)                    # partition sites are not cited: a site there may accept the definition
    problems, notes = [], []
    for rel in sorted(set(I.CITED_PATH.findall(text))):
        if not (Path(root) / rel).is_file():
            problems.append('%s does not exist' % rel)
        elif rel not in cited:
            problems.append('%s is not a declaration site the row cites (blocking entries, definition, owner)'
                            % rel)
    allowed = {w for c in own for w in path_words(c)}
    foreign = {}
    for rel in declaring_files(root, name, finder):
        if rel not in own:
            for w in path_words(rel)[-2:]:
                if w not in allowed:
                    foreign.setdefault(w, rel)
    for word in sorted({w.lower() for w in re.findall(r'[A-Za-z][A-Za-z0-9_]{3,}', text)} & set(foreign)):
        notes.append('"%s" may name %s, which declares %s and is not a blocking entry of the row' % (
            word, foreign[word], name))
    return problems, notes


def reword_reviewed(root, name, reason_file, output=None):
    """Replace the reason text of the reviewed floor row `name` with the text of reason_file (whitespace runs
    become one space); every other field kept.  Returns 2 and keeps the row when reword_problems finds any."""
    ledger = root / FLOORS
    lines = ledger.read_text().splitlines()
    hits = [i for i, line in enumerate(lines) if line.strip() and json.loads(line).get('name') == name]
    if len(hits) != 1:
        print('reword refused %s: %s' % (name, 'no recorded floor row' if not hits else 'several rows of that name'))
        return 2
    row = json.loads(lines[hits[0]])
    marks = reviewed(row)
    text = ' '.join(Path(reason_file).read_text().split())
    problems = []
    if not marks:
        problems.append('the solver alone wrote this row; a reason text would mark it reviewed')
    if not text:
        problems.append('the new text is empty (a reason text is what marks a reviewed row)')
    notes = []
    if text:
        found, notes = reword_problems(root, row, text, DeclarationFinder(root))
        problems += found
    print('old reason: %s' % (row.get('reason') or ''))
    print('new reason: %s' % text)
    for note in notes:
        print('note %s: %s' % (name, note))
    if problems:
        for why in problems:
            print('reword refused %s: %s' % (name, why))
        print('the row is kept as it is')
        return 2
    if text == row.get('reason'):
        print('reason of %s unchanged' % name)
        return 0
    row['reason'] = text
    lines[hits[0]] = json.dumps(row, sort_keys=True, default=str)
    target = Path(output) if output else ledger
    target.parent.mkdir(parents=True, exist_ok=True)
    atomic_io.write_text(target, ''.join(line + '\n' for line in lines))
    print('reworded reviewed floor %s (%s): reason replaced, every other field kept; %s' % (
        name, ', '.join(marks), target if output else FLOORS))
    return 0


# A K&R-call floor (audit rule R10) is a phantom-argument refusal that a later review classified with the
# per-call arity evidence (tools/typing/floor_arity.py) and a reason.  A re-solve that refuses the name for the
# same phantom arguments at the same sites refreshes the solver's facts and keeps that classification.
CLASSIFIED = ('status', 'floor_class', 'owner', 'reason', 'arity_evidence', 'arity_route', 'blocking')


def keep_classified(prev, rec):
    if not prev or prev.get('floor_class') != 'knr_call' or rec.get('floor_class') != 'phantom_arguments':
        return rec
    if {b.get('path') for b in prev.get('blocking', [])} != {b.get('path') for b in rec.get('blocking', [])}:
        return rec
    out = dict(rec)
    for key in CLASSIFIED:
        if key in prev:
            out[key] = prev[key]
    out['evidence'] = dict(rec.get('evidence') or {})
    if (prev.get('evidence') or {}).get('header') and not out['evidence'].get('header'):
        out['evidence']['header'] = prev['evidence']['header']
    return out


def tree_sha(root, public_base=None):
    """The root's HEAD when it is in public history (an ancestor of `public_base`, e.g. master), else None.

    Lane and batch roots solve on private commits that never reach the public history, so recording their
    HEAD would cite a hash nobody can resolve (audit rule R12); without a public base nothing is recorded."""
    if not public_base:
        return None
    res = subprocess.run(['git', '-C', str(root), 'rev-parse', 'HEAD'], capture_output=True, text=True)
    head = res.stdout.strip()
    if res.returncode or not head:
        return None
    reach = subprocess.run(['git', '-C', str(root), 'merge-base', '--is-ancestor', head, public_base],
                           capture_output=True, text=True)
    return head if reach.returncode == 0 else None


def slug(header):
    return header[len('include/'):-2].replace('/', '__') if header.startswith('include/') else header


def owning_headers(census, prefix='include/'):
    """[(header, conflicting names, declaration sites)] for owning headers under a prefix, most names first."""
    rows = defaultdict(lambda: [0, 0])
    owned = list(census.plan.functions.items()) + [(n, r) for n, (r, _) in census.sdk_rows().items()]
    for n, r in owned:
        if '@' in n or r.status != 'header' or not r.header.startswith(prefix):
            continue
        info = census.info(n)
        if info.conflict:
            rows[r.header][0] += 1
            rows[r.header][1] += len(info.sites)
    return sorted(((h, a, b) for h, (a, b) in rows.items()), key=lambda x: (-x[1], x[0]))


def align_parameters(root, decisions, apply=False):
    """Stage definition-neutral parameter changes without moving existing declarations.

    The owner's other declarations may conflict with unrelated consumers. Keep
    each declaration in its original scope and recheck every signature against
    the live definition or SDK contract. The caller proves the edited files.
    """
    import param_retype as R
    import decl_agreement as D
    names = {d['name'] for d in decisions}
    floors = K.load_floors(root / FLOORS)
    aliases = D.scalar_aliases(root)
    _, _, sites = D.scan_sites(root, names)
    texts = {}

    def plan(d):
        name = d['name']
        if name in floors:
            return {}, 'recorded_floor'
        if d['status'] != 'unified' or d.get('choice') != 'D':
            return {}, 'no_definition_consensus'
        definition = d['definition']
        key = definition.get('key')
        if not key or key[1] is None or key[2]:
            return {}, 'complex_signature'
        reference = D.declarations(definition['proto'] + ';', {name}, aliases)
        if len(reference) != 1:
            return {}, 'unparsed_reference'
        signature = D.show_signature(reference[0])
        changes = {}
        groups = [(rel, group) for (rel, symbol), group in sites.items() if symbol == name]
        if not groups:
            return {}, 'absent'
        current = [s for _, group in groups for s in group]
        if any(s['reference'] or (s['expected_at'] or '').split(':')[0] != definition['path']
               for s in current):
            return {}, 'definition_changed'
        # A later edit can retype another formal across the entire family.
        # Never replay an older decision on that signature, even in part.
        expected = {s['expected'] for s in current}
        if len(expected) == 1 and all(s['declared'] == s['expected'] for s in current):
            return {}, 'already_agrees'
        if expected != {signature}:
            return {}, 'definition_changed'
        for rel, group in groups:
            if all(s['declared'] == signature for s in group):
                continue
            if (len({s['declared'] for s in group}) != 1 or any(s['scope'] for s in group)
                    or rel.startswith('include/sdk/')):
                return {}, 'ambiguous_site:' + rel
            old = texts.get(rel)
            if old is None:
                old = (root / rel).read_text()
            items = [it for it in C.cscan.scan(old).items if it.kind == 'decl' and
                     any(x.name == name and x.is_function for x in it.decls)]
            if (len(items) != len(group) or any(len(it.decls) != 1 or
                    it.cond_depth > int(rel.endswith('.h')) for it in items)):
                return {}, 'complex_declaration:' + rel
            text = old
            tags = set()
            for axis, (before, after) in group[0]['types'].items():
                if before == after:
                    continue
                if not axis.startswith('parameter '):
                    return {}, 'return_or_arity:' + rel
                index = int(axis.split()[1]) - 1
                if not 0 <= index < len(key[1]):
                    return {}, 'parameter_count:' + rel
                base, depth, kind = key[1][index]
                # Only narrow an untyped declaration. An opaque definition
                # does not justify erasing a caller's more specific type.
                if kind == 'ptr':
                    if before != 'void*' or not after.endswith('*') or '(' in after:
                        return {}, 'pointer_kind:' + rel
                elif kind != 'int' or '*' in before:
                    return {}, 'parameter_kind:' + rel
                if not re.fullmatch(r'(?:struct )?[a-zA-Z_]\w*', base):
                    return {}, 'complex_type:' + rel
                # The solver key omits pointee qualifiers. Restore a leading
                # const and check the entire result with declaration agreement.
                prefix = 'const ' if after.startswith('const ') else ''
                spelling = R.spelled(prefix + base + '*' * depth)
                text = R.respell_in_text(text, name, index, spelling)
                if not text:
                    return {}, 'uneditable:' + rel
                if base.startswith('struct ') and not re.search(
                        r'\b' + re.escape(base) + r'\s*[;{]', C.cscan.mask(old[:items[0].start])):
                    # A tag introduced inside a parameter list has prototype scope.
                    tags.add(base)
            if tags:
                at = items[0].start
                text = text[:at] + ''.join(t + ';\n' for t in sorted(tags)) + text[at:]
            entries = D.declarations(text, {name}, aliases)
            if len(entries) != len(group) or any(D.show_signature(e) != signature for e in entries):
                return {}, 'incomplete_alignment:' + rel
            changes[rel] = text
        return changes, ''

    report = []
    for d in decisions:
        changes, reason = plan(d)
        texts.update(changes)
        report.append(dict(name=d['name'], reason=reason, files=','.join(sorted(changes))))
    if apply:
        for rel, text in texts.items():
            atomic_io.write_text(root / rel, text)
    return report


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='mode', required=True)
    sp = sub.add_parser('solve')
    sp.add_argument('--root', type=Path, default=HERE.parents[2])
    sp.add_argument('--header', nargs='+', required=True,
                    help='one or more owning headers (one census for all; DIR/<slug>/ per header when several)')
    sp.add_argument('--names', nargs='*')
    sp.add_argument('--all-names', action='store_true', help='every owned name, not only conflicting ones')
    sp.add_argument('--retry-floors', action='store_true')
    sp.add_argument('--sdk-owners', action='store_true',
                    help='library names the tree declares once under include/sdk/ and never defines in C are owned '
                         'by that stand-in header; its declaration is candidate D (no W)')
    sp.add_argument('--slus-compare', action='store_true',
                    help='solve names declared in SLUS-consumed headers instead of holding them; the decision lists '
                         'those headers (slus_compare) for the batch object compare to accept or drop')
    sp.add_argument('--only-floors', action='store_true',
                    help='solve only the names recorded in the floors ledger (implies --retry-floors; '
                         'with --header ALL every owning header that has a recorded floor)')
    sp.add_argument('--out', type=Path, required=True)
    sp.add_argument('--workers', type=int, default=8)
    sp.add_argument('--abi-cache', type=Path)
    sp.add_argument('--sdk-evidence', type=Path,
                    help='Ghidra PsyQ-signature JSON lines: evidence rows for include/sdk names only')
    sp.add_argument('--public-base', metavar='REV',
                    help='record the root HEAD as the floors\' evidence tree only when it is an ancestor of REV '
                         '(public history); otherwise the tree is null')
    align = sub.add_parser('align', help='stage parameter agreement in place for neutral definition decisions')
    align.add_argument('--root', type=Path, default=HERE.parents[2])
    align.add_argument('--decisions', type=Path, required=True)
    align.add_argument('--names', nargs='+')
    align.add_argument('--out', type=Path, required=True, help='TSV of names, reasons and affected files')
    mode = align.add_mutually_exclusive_group(required=True)
    mode.add_argument('--dry-run', action='store_true')
    mode.add_argument('--apply', action='store_true', help='stage changes for external object and lint checks')
    hp = sub.add_parser('headers', help='owning headers with conflicting names under a prefix (batch planning)')
    hp.add_argument('--root', type=Path, default=HERE.parents[2])
    hp.add_argument('--prefix', default='include/')
    hp.add_argument('--sdk-owners', action='store_true')
    fp = sub.add_parser('floors', help='record refusals / applied per-site floors in the floors ledger')
    fp.add_argument('--root', type=Path, default=HERE.parents[2])
    fp.add_argument('--decisions', type=Path, help='decisions.json of the solve (every use but --reword-reviewed)')
    fp.add_argument('--txn', type=Path, help='txn.json of the applied transaction (partial names, applied set)')
    fp.add_argument('--drop-unified', action='store_true',
                    help='drop recorded floors whose re-solve (--only-floors) decided unified on this tree; for a '
                         'name the probe could compile at no site (name_hold, no_probed_site) only by a static proof: '
                         'one definition, every declaration its text after the declaration check\'s normalisation, '
                         'no disagreeing and no unprototyped site (else refused, with the reason)')
    fp.add_argument('--replace-reviewed', nargs='*', default=[], metavar='NAME',
                    help='names whose reviewed floor row (arity evidence, settlements, another tool\'s evidence) '
                         'the solver may drop or replace; without it such a row is kept and the disagreement printed')
    fp.add_argument('--refresh-reviewed', nargs='*', default=[], metavar='NAME',
                    help='names whose reviewed floor row is kept with only its blocking entries re-derived from the '
                         'decisions (reason, ABI facts and every reviewed field byte-equal); refused when the solver no '
                         'longer refuses the name, or refuses it for a kind the row does not describe')
    fp.add_argument('--reword-reviewed', metavar='NAME',
                    help='replace the reason text of this reviewed floor row with --reason-file\'s text (every other '
                         'field kept); refused when the text names a declaration the row\'s blocking entries do not '
                         'cite or that does not exist')
    fp.add_argument('--reason-file', type=Path, help='with --reword-reviewed: the new reason text')
    fp.add_argument('--output', type=Path, help='write the floors there instead of ledger/prototype_floors.jsonl')
    ap_apply = sub.add_parser('apply', help='see tools/typing/sig_txn.py')
    ap_apply.add_argument('rest', nargs=argparse.REMAINDER)
    args = ap.parse_args(argv)
    if args.mode == 'align':
        import param_retype as R
        decisions = json.loads(args.decisions.read_text())['decisions']
        if args.names:
            absent = set(args.names) - {d['name'] for d in decisions}
            if absent:
                ap.error('missing decisions: ' + ', '.join(sorted(absent)))
            decisions = [d for d in decisions if d['name'] in args.names]
        rows = align_parameters(args.root.resolve(), decisions, args.apply)
        R.write_tsv(args.out, rows, ['name', 'reason', 'files'])
        print('align: %d of %d names %s' % (sum(bool(r['files']) for r in rows), len(rows),
                                            'staged' if args.apply else 'planned'))
        return 0
    if args.mode == 'apply':
        import sig_txn
        return sig_txn.main(args.rest)
    if args.mode == 'floors':
        if args.reword_reviewed:
            if not args.reason_file or args.decisions or args.txn or args.drop_unified or args.replace_reviewed \
                    or args.refresh_reviewed:
                ap.error('--reword-reviewed NAME takes --reason-file FILE (and --output), nothing of a solve')
            return reword_reviewed(args.root.resolve(), args.reword_reviewed, args.reason_file, args.output)
        if not args.decisions:
            ap.error('floors needs --decisions')
        both = set(args.replace_reviewed) & set(args.refresh_reviewed)
        if both:
            ap.error('a name is either replaced or refreshed: %s' % ', '.join(sorted(both)))
        return record_floors(args.root.resolve(), args.decisions, args.txn, args.drop_unified,
                             set(args.replace_reviewed), args.output, set(args.refresh_reviewed))
    if args.mode == 'headers':
        census = C.Census(args.root.resolve(), log=lambda m: print(m, file=sys.stderr), sdk_owners=args.sdk_owners)
        for h, n, sites in owning_headers(census, args.prefix):
            print('%s\t%d\t%d\t%s' % (h, n, sites, slug(h)))
        return 0
    if not 1 <= args.workers <= 8:
        ap.error('between 1 and 8 workers on this host')
    root = args.root.resolve()
    args.out.mkdir(parents=True, exist_ok=True)
    logf = open(args.out / 'solve.log', 'a')

    def log(msg):
        line = time.strftime('%H:%M:%S ') + msg
        print(line, flush=True)
        logf.write(line + '\n')
        logf.flush()

    started = time.monotonic()
    solver = Solver(root, args.workers, log, abi_cache=args.abi_cache, sdk_owners=args.sdk_owners,
                    slus_compare=args.slus_compare)
    solver.sdk = C.sdk_evidence(args.sdk_evidence)
    floors = K.load_floors(root / FLOORS)
    sha = tree_sha(root, args.public_base)
    if args.only_floors:
        args.retry_floors = True
        if args.header == ['ALL']:
            args.header = sorted({solver.census.plan.functions[n].header for n in floors
                                  if n in solver.census.plan.functions
                                  and solver.census.plan.functions[n].status == 'header'})
    for header in args.header:
        out = args.out if len(args.header) == 1 else args.out / slug(header)
        out.mkdir(parents=True, exist_ok=True)
        owned = solver.census.names_owned_by(header)
        # --names with several headers: each header solves only the given names it owns
        names = ([n for n in args.names if n in set(owned)] if len(args.header) > 1 else args.names) \
            if args.names else owned
        chosen, skipped = [], []
        for n in names:
            info = solver.census.info(n)
            if args.only_floors and n not in floors:
                continue
            if not args.names and not args.all_names and not args.only_floors and not info.conflict:
                continue
            if n in floors and not args.retry_floors:
                skipped.append(n)
                continue
            chosen.append(n)
        log('%s: %d names to solve (%d recorded floors skipped)' % (header, len(chosen), len(skipped)))
        decisions = solver.solve(chosen)
        (out / 'decisions.json').write_text(json.dumps(dict(header=header, tree=sha, decisions=decisions),
                                                       indent=1, default=str) + '\n')
        with open(out / 'floors.jsonl', 'w') as fh:
            for d in decisions:
                if d['status'] == 'refused' and d.get('floor_class') != 'name_hold':
                    fh.write(json.dumps(K.floor_record(d, dict(tree=sha, tool='tools/typing/sig_solver.py')),
                                        sort_keys=True, default=str) + '\n')
        uni = [d for d in decisions if d['status'] == 'unified']
        log('%s: decided %d: unified %d (D %d, W %d), refused %d %s; %.0f s' % (
            header, len(decisions), len(uni), sum(d['choice'] == 'D' for d in uni),
            sum(d['choice'] == 'W' for d in uni), len(decisions) - len(uni),
            _count(d.get('floor_class') for d in decisions if d['status'] == 'refused'),
            time.monotonic() - started))
    return 0


def _count(xs):
    out = defaultdict(int)
    for x in xs:
        out[x] += 1
    return dict(out)


if __name__ == '__main__':
    sys.exit(main())
