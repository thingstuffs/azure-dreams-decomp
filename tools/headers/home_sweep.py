#!/usr/bin/env python3
"""Cross-folder declaration homing sweep (decision 74), re-runnable on any master.

One owning header per source folder holds the one declaration of each routine and data name.  This driver
takes the open homing rows of a finish-line census (classes in HOMING), re-plans every one of them from the
live tree with the existing planner (tools/typing/declaration_worklist.py, declaration_homes.Sweep), and

  worklist  writes out/worklist.tsv (one row per name: owning folder, home header, every declaration to delete,
            every file to edit, in-folder or cross-folder, plan or hold with the reason), out/disagree.tsv (rows
            whose declarations disagree in type: not homing, never touched), out/sweep_claims.tsv (file, name,
            class) and out/skipped_code_addresses.tsv (names that are code addresses or interior aliases: left to
            the code-address sweep).
  apply     commits the planned names of the window, ONE COMMIT PER NAME, cumulatively rendered from the planned
            tree (a later name that relies on an include an earlier name added is recorded as its dependant in
            out/commits.tsv).  Refuses to start unless HEAD is --expect-head and src/ include/ are clean.
  prove     runs the worker roundtrip (`S/remote/rcompare roundtrip --base B --proof tu`), maps every differing TU
            to the names whose commits touched the TU or a header in its closure, `git revert`s them (dependants
            too), writes out/refused.tsv with the diff class, and repeats until the roundtrip is clean.  Then
            `S/remote/rcheck` (placement copies and SLUS partitions that the TU proof does not see).
  fold      folds headers that have one includer and only routine/data declarations into the folder header of
            their definitions (one header per commit); see fold_candidates for what is left alone.

Windows: --only-folders <globs> (matched against the owning folder, e.g. 'src/dungeon/effect*' or
'src/engine/*') and --exclude-files <file> (paths or layout row ids, one per line; a path that no longer exists
is resolved through the layout table, so lists written before the address-named renames still apply).

Never: create a header for one routine or object; delete a declaration under include/modules, include/sdk,
include/shared or include/records; touch a recorded prototype floor or a commented/conditional anchor; add a
second, differently typed declaration (rows whose spellings differ go to disagree.tsv).  Every move is kept only
if every TU is byte-identical.  Drift (a census anchor that moved, HEAD not the planned commit) stops the run.
"""
from __future__ import annotations

import argparse
import collections
import csv
import fnmatch
import gzip
import json
import os
import re
import sqlite3
import subprocess
import sys
import time
from pathlib import Path

TOOLS = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(TOOLS / 'typing'), str(TOOLS / 'headers'), str(TOOLS / 'lint'), str(TOOLS)]

HOMING = ('local_redeclaration', 'declared_in_several_headers', 'definition_does_not_see_prototype',
          'unprototyped_declaration', 'no_header_prototype', 'declared_outside_header')
DISAGREE = ('several_signatures', 'declared_with_several_types')
FROZEN_DIRS = ('include/modules/', 'include/sdk/', 'include/shared/', 'include/records/')
CODE_ADDRESS_REASONS = ('address binds a C routine', 'import has a separate C entry')
ADDRESS_FILE = re.compile(r'(^|/)(func|D)_[0-9A-Fa-f]{8}[^/]*\.[ch]$')
# the worker wrappers (rcompare, rcheck) live outside the tree: --remote DIR or $AZURE_REMOTE_HELPERS
REMOTE_ENV = 'AZURE_REMOTE_HELPERS'
MOVES_TABLE = 'ledger/file_moves.tsv'
GIT_ID = ['-c', 'user.name=r', '-c', 'user.email=r@invalid']


# ----------------------------------------------------------------------------------------------- rows and windows

def read_tsv_gz(path):
    opener = gzip.open if str(path).endswith('.gz') else open
    with opener(path, 'rt', newline='') as fh:
        return list(csv.DictReader(fh, delimiter='\t'))


def write_tsv(path, header, rows):
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, 'w', newline='') as fh:
        w = csv.writer(fh, delimiter='\t', lineterminator='\n')
        w.writerow(header)
        for r in rows:
            w.writerow([r.get(h, '') for h in header] if isinstance(r, dict) else list(r))


class Layout:
    """Resolve a path (or a layout row id) that may predate a rename to the current editable path: the tree's
    reviewed move table (ledger/file_moves.tsv, followed through chains), then an optional table of old paths and
    their layout row ids (columns file, source_layout_id), then the path itself read as a layout row id."""

    def __init__(self, root, table=None):
        self.root = Path(root)
        self.old, self.moves = {}, {}
        moves = self.root / MOVES_TABLE
        if moves.is_file():
            for row in read_tsv_gz(moves):
                if row.get('old_path') and row.get('new_path'):
                    self.moves[row['old_path']] = row['new_path']
        if table and Path(table).is_file():
            for row in read_tsv_gz(table):
                self.old[row['file']] = row.get('source_layout_id', '')

    def resolve(self, path):
        if not path or (self.root / path).exists():
            return path
        seen, now = {path}, path
        while now in self.moves and self.moves[now] not in seen:
            now = self.moves[now]
            seen.add(now)
            if (self.root / now).exists():
                return now
        rid = self.old.get(path) or (path if '/' in path and not path.endswith(('.c', '.h')) else '')
        if not rid:
            return path
        try:
            import gate.source_layout as SL  # noqa: E402
            return str(SL.row_path(rid, self.root).relative_to(Path(self.root).absolute()))
        except Exception:
            return path


def census_rows(census):
    """{name: row} of the open homing and disagreeing units (prototype and type:data clauses)."""
    census = Path(census)
    units = read_tsv_gz(census / 'units.tsv.gz')
    out = {}
    for u in units:
        if u['state'] != 'NOT' or u['clause'] not in ('prototype', 'type:data'):
            continue
        classes = (u.get('all_classes') or u['class']).split('+')
        base = [c.split(':')[0] for c in classes]
        if not set(base) & set(HOMING):
            continue
        key = (u['clause'], u['name'])
        if key in out:      # several definitions: keep the first, note the others
            out[key]['files'].append(u['file'])
            continue
        out[key] = dict(clause=u['clause'], name=u['name'], file=u['file'], files=[u['file']], cls=u['class'],
                        all=u.get('all_classes') or u['class'], classes=classes)
    return out


def homing_class(row):
    for c in row['classes']:
        if c.split(':')[0] in HOMING:
            return c.split(':')[0]
    return ''


def window_match(globs, folder):
    if not globs:
        return True
    return any(fnmatch.fnmatch(folder, g) or fnmatch.fnmatch(folder + '/', g) or folder == g.rstrip('/')
               for g in globs)


def read_exclude(path, layout):
    if not path:
        return set()
    out = set()
    for line in Path(path).read_text().splitlines():
        line = line.split('\t')[0].strip()
        if line and not line.startswith('#'):
            out.add(layout.resolve(line))
            out.add(line)
    return out


# ------------------------------------------------------------------------------------------------- the planner

def owning_folder(path):
    """src/a/b/c.c -> src/a/b ; include/a/b.h -> src/a/b ; include/a/b/c.h -> src/a/b/c."""
    if path.startswith('src/'):
        return os.path.dirname(path)
    if path.startswith('include/'):
        return 'src/' + path[len('include/'):-2]
    return os.path.dirname(path)


def in_folder(folder, path):
    """A file belongs to folder src/a/b when it is under src/a/b/, is include/a/b.h, or under include/a/b/."""
    sub = folder[len('src/'):] if folder.startswith('src/') else folder
    return (path.startswith(folder + '/') or path == 'include/%s.h' % sub or path.startswith('include/%s/' % sub))


def codemap_spellings(db, name, clause):
    """{canonical spelling: [file:line,...]} of every declaration and definition (census criterion)."""
    out = collections.defaultdict(list)
    if db is None:
        return out
    kinds = ('proto', 'def') if clause == 'prototype' else ('data',)
    q = 'SELECT DISTINCT file, line, canon_norm, has_proto, storage FROM decl WHERE name=? AND kind IN (%s)' % \
        ','.join('?' * len(kinds))
    for f, line, canon, has_proto, storage in db.execute(q, (name,) + kinds):
        if clause == 'prototype' and not has_proto:
            continue
        out[canon or ''].append('%s:%s' % (f, line))
    return out


def tag_blind_signature(spec, decl, aliases):
    """declaration_homes.signature with `struct X *` and `X *` one key (the census's canonical spelling resolves
    typedefs too).  A tag typedef'd to another record would not compile, and the byte proof decides the rest."""
    import declaration_homes as DH
    import decl_agreement
    import model
    params = model.proto_params(decl.params)
    if params is None:
        return None
    args = []
    for tokens in params:
        if '[' in tokens or '(' in tokens or '*' in tokens and {'const', 'volatile'}.intersection(tokens):
            args.append(tuple(t for t in tokens if t not in ('struct', 'union', 'enum')))
            continue
        plain = [t for t in tokens if t not in ('struct', 'union', 'enum')]
        args.append(((), decl_agreement.normalize_type(' '.join(plain), aliases)))
    plain = [t for t in spec if t not in ('struct', 'union', 'enum')]
    return (), decl_agreement.normalize_type(' '.join(plain), aliases), DH.declarator_prefix(decl), tuple(args)


def explain_connect(self, name, origin, target):
    """Why declaration_homes.Sweep.can_connect refused: the first symbol that the new include would bind
    differently in a consumer (usually a name whose declarations disagree: settle that one first)."""
    if origin in self.connected_files(target):
        return 'the header already reaches the file'
    if self.depth(target) != 1:
        return 'home header is not guarded'
    introduced = self.connected_files(target)
    for consumer in self.consumers(origin):
        present = self.connected_files(consumer)
        exposed = collections.defaultdict(set)
        for path in introduced - present:
            for symbol, entries in self.surface(path).items():
                exposed[symbol].update(entries)
        for symbol in self.calls(consumer) & exposed.keys():
            if any(e[0] == 'function' for e in exposed[symbol]) and not any(
                    symbol in self.surface(p) for p in present):
                return 'would newly prototype %s, called in %s' % (symbol, consumer)
        for path in present:
            surface = self.surface(path)
            for symbol in surface.keys() & exposed.keys():
                if path == origin and symbol == name:
                    continue
                if surface[symbol] != exposed[symbol]:
                    return 'blocked by %s: %s declares it differently from %s' % (symbol, path, target)
    return 'legacy m2c_compat header or other'


class _HomeSite:
    def __init__(self, path):
        self.path = path


def home_worklist(W):
    """declaration_worklist.Worklist that also connects callers: a name declared only in foreign headers whose
    uses do not all reach the definition's folder header gets that header included where it is used (the same
    include safety screen as the planner's own copy removal), instead of the hold 'caller lacks the defining
    folder header'."""
    from plan import header_for

    class HomeWorklist(W.Worklist):
        def routine(self, name, kind, sites, defs):
            why = super().routine(name, kind, sites, defs)
            if why != 'caller lacks the defining folder header':
                return why
            f = self.functions
            definition = defs[0]
            home = header_for(definition.path)
            prototype = f.prototype_text(definition)
            at = f.corpus.scan(home).directives[-1].start
            types = W.missing_declaration_types(prototype, set())
            if (W.has_volatile(prototype) or any(W.GENERATED.fullmatch(t) for t in W.cscan.IDENT.findall(prototype))
                    or any(t in W.cscan.tokens(prototype) for t in ('struct', 'enum', 'union', '...'))
                    or any(not self.type_visible(t, sites + defs, home, at) for t in types)):
                return 'definition types unavailable in owning header'
            uncovered = {}
            for path, use in self.refs[name]:
                if not f.reaches(path, home, use):
                    key = path, f.inline_member(path, use)
                    uncovered[key] = min(use, uncovered.get(key, use))
            if not f.connect_prototype_users(name, _HomeSite(home), sites, uncovered):
                return f.open[-1][2] + ' (connecting callers)'
            f.additions[home].append((at, name, home, prototype))
            f.edits.extend(W.Edit(name, site, home, '') for site in sites)
            return ''
    return HomeWorklist


class Planner:
    """The existing Worklist planner, run once over every selected row, with its edits kept per name so that a
    window can be rendered (and committed) one name at a time."""

    def __init__(self, root, rows, tag_blind=True):
        import declaration_homes as DH
        import declaration_worklist as W
        self.W = W
        if tag_blind:
            DH.signature = tag_blind_signature
        why = self.why = {}
        original = DH.Sweep.can_connect

        def can_connect(sweep, name, origin, target):
            ok = original(sweep, name, origin, target)
            if not ok:
                why.setdefault(name, explain_connect(sweep, name, origin, target))
            return ok
        DH.Sweep.can_connect = can_connect
        self.root = Path(root)
        lines = {}
        for i, r in enumerate(rows, start=2):
            lines[i] = dict(clause=r['clause'], **{'class': r['hclass']}, site=r['name'], file=r['anchor'])
        self.lines = lines
        self.wl = home_worklist(W)(self.root, lines)
        f, d = self.wl.functions, self.wl.objects
        # Keep every edit before the include pruning so that any prefix of names renders on its own.
        pruned, rendered = d.prune_includes, d.render
        d.prune_includes = lambda: None
        d.render = lambda: {}
        try:
            _, self.report = self.wl.collect(set(lines), set())
        finally:
            d.prune_includes, d.render = pruned, rendered
        self.raw_edits = list(d.edits)
        self.raw_additions = {p: list(v) for p, v in d.additions.items()}
        DH.Sweep.can_connect = original
        self.by_name = {}
        for line, name, cls, before, status, reason, home in self.report:
            if reason in ('owning header cannot be introduced safely', 'header would introduce a conflicting binding') \
                    and name in why:
                reason = '%s (%s)' % (reason, why[name])
            self.by_name.setdefault(name, dict(status=status, reason=reason, home=home, before=before))

    def sites(self, name, clause):
        sweep = self.wl.functions if clause == 'prototype' else self.wl.objects
        return sweep.declarations.get(name, []), sweep.definitions.get(name, [])

    def protected_detail(self, name, clause):
        """Split 'protected, conditional or private anchor': a recorded floor stays by rule; the rest name why."""
        sweep = self.wl.functions if clause == 'prototype' else self.wl.objects
        out = []
        for s in sweep.declarations.get(name, []):
            where = '%s:%d' % (s.path, self.line_of(s.path, s.start))
            if (name, s.path) in self.wl.floors:
                out.append('floor ' + where)
            elif (name, s.path) in self.wl.functions.static_sites:
                out.append('static ' + where)
            elif s.depth != sweep.depth(s.path):
                out.append('conditional ' + where)
            elif not sweep.editable(s):
                out.append('commented ' + where)
        return out

    def line_of(self, path, offset):
        return self.wl.functions.corpus.text(path).count('\n', 0, offset) + 1

    def edits_of(self, name):
        """(deleted sites, files with an added include, files touched) of one name's plan."""
        deletes, adds, touched = [], set(), set()
        for e in self.raw_edits:
            if e.symbol != name:
                continue
            touched.add(e.site.path)
            if e.replacement.startswith('#include'):
                adds.add(e.site.path)
            else:
                deletes.append('%s:%d' % (e.site.path, self.line_of(e.site.path, e.site.start)))
        for path, entries in self.raw_additions.items():
            for _, n, home, text in entries:
                if n == name:
                    touched.add(path)
                    if text.startswith('#include'):
                        adds.add(path)
        return deletes, sorted(adds), sorted(touched)

    def include_keys(self, name):
        keys = set()
        for e in self.raw_edits:
            if e.symbol == name and e.replacement.startswith('#include'):
                keys.add((e.site.path, e.home))
        for path, entries in self.raw_additions.items():
            for _, n, home, text in entries:
                if n == name and text.startswith('#include'):
                    keys.add((path, home))
        return keys

    def render(self, names):
        """Full new texts of every file the given names' plans touch, rendered from the planned tree."""
        d = self.wl.objects
        names = set(names)
        d.edits = [e for e in self.raw_edits if e.symbol in names]
        d.additions = collections.defaultdict(list)
        for path, entries in self.raw_additions.items():
            kept = [x for x in entries if x[1] in names]
            if kept:
                d.additions[path] = kept
        self.wl.functions.edits, self.wl.functions.additions = d.edits, d.additions
        d.prune_includes()
        texts = d.render()
        # the renderer ends an inserted include block with an extra blank line: drop it (layout only)
        for path, entries in d.additions.items():
            for line in {text for _, _, _, text in entries if text.startswith('#include')}:
                texts[path] = texts[path].replace(line + '\n\n', line + '\n', 1)
        return texts


def build_worklist(root, census, globs, exclude, codemap, layout, tag_blind=True, in_folder_too=False):
    rows = census_rows(census)
    db = sqlite3.connect('file:%s?mode=ro&immutable=1' % codemap, uri=True) if codemap and Path(codemap).is_file() else None
    out, disagree, plannable = [], [], []
    for (clause, name), r in sorted(rows.items()):
        r['anchor'] = layout.resolve(r['file'])
        r['hclass'] = homing_class(r)
        spell = codemap_spellings(db, name, clause)
        base = {c.split(':')[0] for c in r['classes']}
        r['spellings'] = spell
        # array extents alone ([] beside [4]) do not disagree: the planner keeps the complete extent
        kinds = {re.sub(r'\[[0-9xXa-fA-F]*\]', '[]', s) for s in spell if s}
        if base & set(DISAGREE) or len(kinds) > 1:
            disagree.append(r)
            continue
        if r['hclass'] == '':
            continue
        if r['hclass'] == 'declared_outside_header' and re.match(r'^D_[0-9A-Fa-f]{8}', name):
            r.update(folder=owning_folder(r['anchor']), touched=[], deletes=[], adds=[])
            r['status'], r['reason'] = 'skip_name_first', 'address-named data: name first'
            out.append(r)
            continue
        plannable.append(r)
    t0 = time.time()
    planner = Planner(root, plannable, tag_blind)
    print('planner: %d rows in %.0fs' % (len(plannable), time.time() - t0), file=sys.stderr)
    for r in plannable:
        name, clause = r['name'], r['clause']
        verdict = planner.by_name.get(name, dict(status='hold', reason='not planned', home=''))
        sites, defs = planner.sites(name, clause)
        def_paths = sorted({s.path for s in defs})
        r['def_file'] = def_paths[0] if def_paths else ''
        r['folder'] = owning_folder(r['def_file'] or r['anchor'])
        from plan import header_for
        r['home'] = verdict['home'] or (header_for(r['def_file']) if r['def_file'] else '')
        r['status'], r['reason'] = verdict['status'], verdict['reason']
        if verdict['reason'] == 'protected, conditional or private anchor':
            detail = planner.protected_detail(name, clause)
            kind = sorted({d.split()[0] for d in detail}) or ['other']
            r['reason'] = 'protected anchor: %s (%s)' % ('+'.join(kind), ' '.join(detail[:4]))
        if r['status'] == 'hold' and verdict['reason'] in CODE_ADDRESS_REASONS:
            r['status'] = 'skip_code_address'
        if r['status'] == 'plan':
            deletes, adds, touched = planner.edits_of(name)
        else:
            deletes = ['%s:%d' % (s.path, planner.line_of(s.path, s.start)) for s in sites
                       if s.path != r['home']]
            adds, touched = [], sorted({s.path for s in sites if s.path != r['home']}
                                       | ({r['def_file']} if r['hclass'] == 'definition_does_not_see_prototype'
                                          and r['def_file'] else set()))
        r['deletes'], r['adds'], r['touched'] = deletes, adds, touched
        r['scope'] = ('in-folder' if touched and all(in_folder(r['folder'], p) for p in touched)
                      else 'cross-folder' if touched else 'none')
        frozen = [p for p in touched if p.startswith(FROZEN_DIRS)]
        if r['status'] == 'plan' and any(x.split(':')[0].startswith(FROZEN_DIRS) for x in deletes):
            r['status'], r['reason'] = 'hold', 'would delete a declaration under a frozen header dir'
        r['frozen'] = frozen
        r['address_files'] = [p for p in touched if ADDRESS_FILE.search(p)]
        if r['status'] == 'plan' and set(touched) & exclude:
            r['status'], r['reason'] = 'excluded', 'touches an excluded file'
        if r['status'] == 'plan' and not window_match(globs, r['folder']):
            r['status'] = 'outside_window'
        if r['status'] == 'plan' and r['scope'] == 'in-folder' and not in_folder_too:
            r['status'], r['reason'] = 'plan_in_folder', "left to the folder's owner (--in-folder-too to apply)"
        out.append(r)
    return out, disagree, planner


WL_HEADER = ('name', 'clause', 'class', 'all_classes', 'def_file', 'owning_folder', 'home_header', 'scope',
             'status', 'reason', 'deletes', 'include_adds', 'touched', 'address_named_files')


def wl_rows(rows):
    for r in rows:
        yield dict(name=r['name'], clause=r['clause'], **{'class': r.get('hclass', '')}, all_classes=r['all'],
                   def_file=r.get('def_file', ''), owning_folder=r.get('folder', ''), home_header=r.get('home', ''),
                   scope=r.get('scope', ''), status=r.get('status', ''), reason=r.get('reason', ''),
                   deletes=' '.join(r.get('deletes', ())), include_adds=' '.join(r.get('adds', ())),
                   touched=' '.join(r.get('touched', ())), address_named_files=' '.join(r.get('address_files', ())))


def write_outputs(out_dir, rows, disagree):
    out_dir = Path(out_dir)
    write_tsv(out_dir / 'worklist.tsv', WL_HEADER, list(wl_rows(rows)))
    dis = []
    for r in disagree:
        spell = r['spellings']
        dis.append(dict(name=r['name'], clause=r['clause'], file=r['anchor'], all_classes=r['all'],
                        spellings=len(spell),
                        **{'spelling_%d' % i: '%s @ %s' % (s, ' '.join(sorted(v)[:6]))
                           for i, (s, v) in enumerate(sorted(spell.items(), key=lambda kv: -len(kv[1]))[:3], 1)}))
    write_tsv(out_dir / 'disagree.tsv', ('name', 'clause', 'file', 'all_classes', 'spellings',
                                         'spelling_1', 'spelling_2', 'spelling_3'), dis)
    claims = []
    for r in rows:
        if r.get('status') in ('plan', 'applied'):
            for p in r['touched']:
                claims.append(dict(file=p, name=r['name'], **{'class': r['hclass']}))
    write_tsv(out_dir / 'sweep_claims.tsv', ('file', 'name', 'class'), claims)
    write_tsv(out_dir / 'skipped_code_addresses.tsv', ('name', 'clause', 'class', 'reason', 'touched'),
              [dict(name=r['name'], clause=r['clause'], **{'class': r['hclass']}, reason=r['reason'],
                    touched=' '.join(r['touched'])) for r in rows if r.get('status') == 'skip_code_address'])
    counts = collections.Counter((r.get('status'), r.get('scope', '')) for r in rows)
    return counts, len(dis)


# --------------------------------------------------------------------------------------------------- git helpers

def git(root, *args, check=True):
    p = subprocess.run(['git', *GIT_ID, *args], cwd=root, capture_output=True, text=True)
    if check and p.returncode:
        raise SystemExit('git %s failed: %s' % (' '.join(args), p.stderr.strip()))
    return p.stdout.strip()


def require_clean(root, expect_head):
    head = git(root, 'rev-parse', 'HEAD')
    if expect_head and not head.startswith(expect_head):
        raise SystemExit('drift: HEAD is %s, expected %s (re-plan on the current tree)' % (head[:10], expect_head))
    dirty = git(root, 'status', '--porcelain', '--untracked-files=no', '--', 'src', 'include')
    if dirty:
        raise SystemExit('src/ or include/ has uncommitted changes:\n' + dirty)
    return head


# ------------------------------------------------------------------------------------------------- subcommands

def cmd_worklist(args, apply=False):
    root = Path(args.root).resolve()
    layout = Layout(root, args.renamed_table)
    exclude = read_exclude(args.exclude_files, layout)
    refused = set()
    if args.refused and Path(args.refused).is_file():
        refused = {r['name'] for r in read_tsv_gz(args.refused)}
    if apply and not args.expect_head:
        raise SystemExit('apply needs --expect-head <the commit the window is planned on>')
    if not args.no_codemap and not (args.codemap and Path(args.codemap).is_file()):
        raise SystemExit('no code map at %r: refresh it (tools/codemap/codemap.py refresh) or pass --no-codemap'
                         % args.codemap)
    head = require_clean(root, args.expect_head) if apply else git(root, 'rev-parse', 'HEAD', check=False)
    rows, disagree, planner = build_worklist(root, args.census, args.only_folders, exclude,
                                             None if args.no_codemap else args.codemap, layout,
                                             not args.strict_tags, args.in_folder_too)
    for r in rows:
        if r.get('status') == 'plan' and r['name'] in refused:
            r['status'], r['reason'] = 'refused_before', 'refused by an earlier proof (refused.tsv)'
    stale = [r for r in rows if r.get('reason') == 'original source anchor changed']
    if stale and not args.allow_drift:
        raise SystemExit('drift: %d census anchors no longer match the tree (first: %s %s); use a census of this '
                         'tree' % (len(stale), stale[0]['name'], stale[0]['anchor']))
    out = Path(args.out)
    if apply:
        commits = apply_names(root, planner, [r for r in rows if r.get('status') == 'plan'
                                              and (not args.names or r['name'] in args.names)], out, args.max_names)
        for r in rows:
            if r['name'] in commits:
                r['status'] = 'applied'
    counts, ndis = write_outputs(out, rows, disagree)
    summary = dict(head=head, census=str(args.census), window=args.only_folders or ['*'],
                   rows=len(rows), disagree=ndis, counts={'%s/%s' % k: v for k, v in sorted(counts.items())})
    (out / ('apply_summary.json' if apply else 'worklist_summary.json')).write_text(json.dumps(summary, indent=1) + '\n')
    print(json.dumps(summary))
    return 0


def apply_names(root, planner, rows, out, max_names=None):
    """One commit per name, cumulatively rendered.  Returns {name: commit}."""
    rows = sorted(rows, key=lambda r: (r['folder'], r['name']))
    if max_names:
        rows = rows[:max_names]
    done, commits, first_key = [], {}, {}
    base = git(root, 'rev-parse', 'HEAD')
    log = []
    for r in rows:
        name = r['name']
        texts = planner.render(done + [name])
        changed = []
        for path, text in texts.items():
            p = root / path
            old = p.read_bytes().decode('utf-8', 'surrogateescape') if p.is_file() else None
            if old != text:
                p.write_bytes(text.encode('utf-8', 'surrogateescape'))
                changed.append(path)
        if not changed:
            log.append(dict(name=name, commit='', files='', depends='', note='no change'))
            continue
        # a name relies on an earlier name's include when that include brings its own home into a file it edits
        # (the planner adds each (file, home) include once, to the first name that needs it)
        wanted = {(p, r['home']) for p in r['touched']} | planner.include_keys(name)
        deps = sorted({first_key[k] for k in wanted if k in first_key and first_key[k] != name})
        for k in planner.include_keys(name):
            first_key.setdefault(k, name)
        git(root, 'add', '--', *changed)
        msg = 'home %s: %s (%s)\n\nOne declaration in %s; %d file(s).' % (
            name, r['hclass'], r['scope'], r['home'] or '-', len(changed))
        git(root, 'commit', '-q', '-m', msg)
        sha = git(root, 'rev-parse', 'HEAD')
        commits[name] = sha
        done.append(name)
        log.append(dict(name=name, commit=sha, files=' '.join(sorted(changed)), depends=' '.join(deps), note=''))
    if done and refresh_inline(root, base):     # merged (LL7) TUs: member extents moved with the edited lines
        git(root, 'add', '--', INLINE_LEDGER)
        git(root, 'commit', '-q', '-m', 'home sweep: refresh layout_inline after %d names' % len(done))
    prev = read_tsv_gz(out / 'commits.tsv') if (out / 'commits.tsv').is_file() else []
    write_tsv(out / 'commits.tsv', ('name', 'commit', 'files', 'depends', 'note'), prev + log)
    return commits


INLINE_LEDGER = 'ledger/layout_inline.jsonl'


def refresh_inline(root, base):
    """tools/typing/refresh_layout_inline.py against `base`; True when the ledger changed."""
    if not (root / INLINE_LEDGER).is_file():
        return False
    before = (root / INLINE_LEDGER).read_bytes()
    p = subprocess.run([sys.executable, str(TOOLS / 'typing/refresh_layout_inline.py'), '--root', str(root),
                        '--base', base], cwd=root, capture_output=True, text=True)
    if p.returncode:
        raise SystemExit('refresh_layout_inline failed: ' + (p.stdout + p.stderr)[-2000:])
    return before is not None and (root / INLINE_LEDGER).read_bytes() != before


def tu_closure(root, tu):
    import model
    corpus = model.Corpus(root)
    return set(corpus.closure(tu)) | {tu}


def diff_class(rec):
    if 'error' in rec:
        e = rec['error'] or ''
        return 'compile_error' if 'error' in e.lower() or 'rc=' in e else 'capture_error'
    if not rec.get('canonical_assembly_equal'):
        return 'assembly_differs' + ('(raw_and_object_equal)' if rec.get('raw_equal') and
                                     rec.get('canonical_object_equal') else '')
    if not rec.get('canonical_object_equal'):
        return 'object_differs'
    return 'raw_differs'


def cmd_prove(args):
    root = Path(args.root).resolve()
    out = Path(args.out)
    proof = out / 'proof'
    proof.mkdir(parents=True, exist_ok=True)
    in_range = set(git(root, 'rev-list', '--abbrev-commit', '--abbrev=10', args.base + '..HEAD').split())
    commits = [c for c in read_tsv_gz(out / 'commits.tsv') if c['commit'] and not c.get('note')
               and any(r.startswith(c['commit'][:10]) or c['commit'].startswith(r) for r in in_range)]
    refused_rows = read_tsv_gz(out / 'refused.tsv') if (out / 'refused.tsv').is_file() else []
    retry_rows = read_tsv_gz(out / 'retry.tsv') if (out / 'retry.tsv').is_file() else []
    gone = {r['commit'] for r in refused_rows + retry_rows}      # by commit: a retried name re-applied is live again
    remote = remote_dir(args)
    preflight(root)
    for it in range(1, args.max_rounds + 1):
        tag = time.strftime('%H%M%S')
        rec, res = proof / ('rt_%s.jsonl' % tag), proof / ('rt_%s_results.jsonl' % tag)   # xlane reads <stem>_results
        t0 = time.time()
        rc = run_remote(root, ['roundtrip', '--base', args.base, '--proof', 'tu', '--receipt', str(rec),
                               '--results', str(res)], proof / ('rt_%s.log' % tag), remote=remote)
        print('round %d: rcompare rc=%d in %.0fs' % (it, rc, time.time() - t0), file=sys.stderr)
        if rc == 0:
            write_outside(root, out, args.base, rec)
            break
        if rc != 1 or not res.is_file():
            raise SystemExit('rcompare exit %d (75: worker unreachable, retry later; 76: run again); see %s'
                             % (rc, proof / ('rt_%s.log' % tag)))
        bad = [json.loads(l) for l in res.read_text().splitlines() if l.strip()]
        bad = [b for b in bad if b.get('source') != '<build-graph>' and (
            'error' in b or not (b.get('raw_equal') and b.get('canonical_object_equal')
                                 and b.get('canonical_assembly_equal')))]
        live = [c for c in commits if c['commit'] not in gone]
        blame = collections.defaultdict(set)
        for b in bad:
            clos = tu_closure(root, b['source'])
            for c in live:
                if clos & set(c['files'].split()):
                    blame[c['name']].add((b['source'], diff_class(b)))
        if not blame:
            raise SystemExit('round %d: %d units differ but no commit touches their closure: stop and inspect %s'
                             % (it, len(bad), res))
        # Collateral, reverted with them and re-planned by the next apply (out/retry.tsv): dependants (they rely on
        # an include a dropped name added) and every later commit that shares a file with a dropped one (its
        # revert would conflict).  Only the blamed names are refused.
        drop = set(blame)
        order = {c['name']: i for i, c in enumerate(live)}
        files = {c['name']: set(c['files'].split()) - {INLINE_LEDGER} for c in live}
        changed = True
        while changed:
            changed = False
            for c in live:
                n = c['name']
                if n in drop:
                    continue
                if set(c['depends'].split()) & drop or any(order[n] > order[d] and files[n] & files[d]
                                                           for d in drop):
                    drop.add(n)
                    changed = True
        pre_revert = git(root, 'rev-parse', 'HEAD')
        for c in reversed(live):
            if c['name'] in drop:
                p = subprocess.run(['git', *GIT_ID, 'revert', '--no-edit', c['commit']], cwd=root,
                                   capture_output=True, text=True)
                if p.returncode:
                    write_tsv(out / 'refused.tsv', ('name', 'commit', 'revert', 'diff_class', 'units', 'round'),
                              refused_rows)
                    raise SystemExit('git revert %s (%s) conflicts: a later commit touched the same lines. Resolve '
                                     'to the pre-commit text, `git revert --continue`, add the row to refused.tsv, '
                                     'and run prove again.\n%s' % (c['commit'][:10], c['name'], p.stdout + p.stderr))
                units = sorted(blame.get(c['name'], ()))
                row = dict(name=c['name'], commit=c['commit'], revert=git(root, 'rev-parse', 'HEAD'),
                           diff_class=','.join(sorted({u[1] for u in units})),
                           units=' '.join(u[0] for u in units[:8]), round=it)
                if units:
                    refused_rows.append(row)
                else:
                    retry_rows.append(dict(row, diff_class='collateral (dependant or shared file)'))
                gone.add(c['commit'])
        write_tsv(out / 'refused.tsv', ('name', 'commit', 'revert', 'diff_class', 'units', 'round'), refused_rows)
        write_tsv(out / 'retry.tsv', ('name', 'commit', 'revert', 'diff_class', 'units', 'round'), retry_rows)
        if refresh_inline(root, pre_revert):
            git(root, 'add', '--', INLINE_LEDGER)
            git(root, 'commit', '-q', '-m', 'home sweep: refresh layout_inline after round %d reverts' % it)
    else:
        raise SystemExit('not clean after %d rounds' % args.max_rounds)
    if args.rcheck:
        rc = run_remote(root, None, proof / ('rcheck_%s.log' % time.strftime('%H%M%S')), check=True, remote=remote)
        print('rcheck rc=%d' % rc, file=sys.stderr)
        return rc
    return 0


def cmd_refuse(args):
    """Refuse names on evidence other than the roundtrip (a gate: lint, debt, exit checks): revert their commits
    (newest first, with the collateral rule of prove) and record them in refused.tsv / retry.tsv."""
    root = Path(args.root).resolve()
    out = Path(args.out)
    require_clean(root, None)
    commits = [c for c in read_tsv_gz(out / 'commits.tsv') if c['commit'] and not c.get('note')]
    refused_rows = read_tsv_gz(out / 'refused.tsv') if (out / 'refused.tsv').is_file() else []
    retry_rows = read_tsv_gz(out / 'retry.tsv') if (out / 'retry.tsv').is_file() else []
    gone = {r['commit'] for r in refused_rows + retry_rows}
    live = [c for c in commits if c['commit'] not in gone]
    unknown = set(args.name) - {c['name'] for c in live}
    if unknown:
        raise SystemExit('not a live applied name: %s' % ' '.join(sorted(unknown)))
    drop = set(args.name)
    order = {c['name']: i for i, c in enumerate(live)}
    files = {c['name']: set(c['files'].split()) - {INLINE_LEDGER} for c in live}
    changed = True
    while changed:
        changed = False
        for c in live:
            n = c['name']
            if n not in drop and (set(c['depends'].split()) & drop or
                                  any(order[n] > order[d] and files[n] & files[d] for d in drop)):
                drop.add(n)
                changed = True
    pre = git(root, 'rev-parse', 'HEAD')
    for c in reversed(live):
        if c['name'] not in drop:
            continue
        git(root, 'revert', '--no-edit', c['commit'])
        row = dict(name=c['name'], commit=c['commit'], revert=git(root, 'rev-parse', 'HEAD'),
                   diff_class=args.reason if c['name'] in args.name else 'collateral (dependant or shared file)',
                   units=args.units or '', round='gate')
        (refused_rows if c['name'] in args.name else retry_rows).append(row)
    write_tsv(out / 'refused.tsv', ('name', 'commit', 'revert', 'diff_class', 'units', 'round'), refused_rows)
    write_tsv(out / 'retry.tsv', ('name', 'commit', 'revert', 'diff_class', 'units', 'round'), retry_rows)
    if refresh_inline(root, pre):
        git(root, 'add', '--', INLINE_LEDGER)
        git(root, 'commit', '-q', '-m', 'home sweep: refresh layout_inline after gate refusals')
    print(json.dumps(dict(refused=sorted(args.name), collateral=sorted(drop - set(args.name)))))
    return 0


def preflight(root):
    """Seconds-cheap checks the worker would otherwise fail on minutes later."""
    head = git(root, 'rev-parse', 'HEAD')
    dirty = git(root, 'status', '--porcelain', '--untracked-files=no', '--', 'src', 'include', 'ledger')
    if dirty:
        raise SystemExit('preflight: uncommitted changes under src/ include/ ledger/:\n' + dirty)
    if not (root / INLINE_LEDGER).is_file():
        return
    for cmd in ([sys.executable, str(root / 'tools/typing/refresh_layout_inline.py'), '--root', str(root), '--base',
                 head, '--check'], [sys.executable, str(root / 'tools/source_layout.py'), 'check']):
        if not Path(cmd[1]).is_file():
            continue
        p = subprocess.run(cmd, cwd=root, capture_output=True, text=True)
        if p.returncode:
            raise SystemExit('preflight: %s failed:\n%s' % (Path(cmd[1]).name, (p.stdout + p.stderr)[-1500:]))


def remote_dir(args):
    """The directory of the worker wrappers (rcompare, rcheck): --remote, else $AZURE_REMOTE_HELPERS."""
    remote = getattr(args, 'remote', None) or os.environ.get(REMOTE_ENV)
    if not remote or not (Path(remote) / 'rcompare').is_file():
        raise SystemExit('prove needs the worker wrappers: --remote DIR (or $%s) naming the directory that holds '
                         'rcompare and rcheck' % REMOTE_ENV)
    return Path(remote)


def run_remote(root, rt_args, log, check=False, remote=None):
    cmd = ['bash', str(Path(remote) / ('rcheck' if check else 'rcompare'))] + ([] if check else rt_args)
    for attempt in range(4):
        with open(log, 'a') as fh:
            fh.write('$ %s\n' % ' '.join(cmd))
            fh.flush()
            rc = subprocess.run(cmd, cwd=root, stdout=fh, stderr=subprocess.STDOUT).returncode
        if rc == 76 or (rc == 75 and attempt < 3):
            time.sleep(60 if rc == 75 else 5)
            continue
        return rc
    return rc


def write_outside(root, out, base, receipt):
    """out/outside_files.tsv: every src/include file BASE..HEAD changes, with reason proof:<receipt> (xlane_hunks
    checks the receipt itself: every TU identical and the file's change blocks equal to <receipt>.patch's)."""
    receipt = Path(receipt).resolve()
    names = collections.defaultdict(set)
    shas = collections.defaultdict(set)
    for f in git(root, 'diff', '--name-only', '--no-renames', base, 'HEAD', '--', 'src', 'include').split():
        log = [l.partition(' ') for l in git(root, 'log', '--format=%h %s', base + '..HEAD', '--', f).splitlines()]
        reverted = {subj[len('Revert "'):-1] for _, _, subj in log if subj.startswith('Revert "')}
        for sha, _, subj in log:
            if subj.startswith('Revert ') or subj in reverted:
                continue
            m = re.match(r'(?:home|fold) (\S+?):? ', subj)
            names[f].add(m.group(1) if m else subj[:40])
            shas[f].add(sha)
        names.setdefault(f, set())
    with open(Path(out) / 'outside_files.tsv', 'w') as fh:
        fh.write('file\tline\troutine\treason\tcommit\n')
        for f in sorted(names):
            fh.write('%s\t-\t-\tproof:%s (home sweep %s)\t%s\n' % (
                f, receipt, ' '.join(sorted(names[f])), ' '.join(sorted(shas[f]))))
    return len(names)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd', required=True)
    for name in ('worklist', 'apply'):
        p = sub.add_parser(name)
        p.add_argument('--root', default='.')
        p.add_argument('--census', required=True, help='finish-line census dir (units.tsv.gz)')
        p.add_argument('--codemap', default='build/codemap.db', help='refreshed code map of this tree')
        p.add_argument('--out', required=True)
        p.add_argument('--only-folders', nargs='*', default=[])
        p.add_argument('--exclude-files')
        p.add_argument('--refused', help='refused.tsv of an earlier run: never re-apply these names')
        p.add_argument('--expect-head', help='apply: stop unless HEAD starts with this')
        p.add_argument('--allow-drift', action='store_true',
                       help='report (not stop on) census anchors that no longer match the tree')
        p.add_argument('--no-codemap', action='store_true',
                       help='plan without the census-criterion spelling check (tests only)')
        p.add_argument('--max-names', type=int)
        p.add_argument('--names', nargs='*', default=[], help='apply only these planned names (e.g. rows a settled '
                                                               'signature unblocked)')
        p.add_argument('--in-folder-too', action='store_true',
                       help='also apply rows whose every edit is inside the owning folder (default: left to the folder\'s owner)')
        p.add_argument('--strict-tags', action='store_true',
                       help="the planner's own key (`struct X *` differs from `X *`); default: tag-blind")
        p.add_argument('--renamed-table', help='extra table of old paths and layout row ids (columns file, '
                                               'source_layout_id) for exclude lists older than ledger/file_moves.tsv')
    p = sub.add_parser('prove')
    p.add_argument('--root', default='.')
    p.add_argument('--out', required=True)
    p.add_argument('--base', required=True, help='the commit the window was applied on')
    p.add_argument('--max-rounds', type=int, default=4)
    p.add_argument('--rcheck', action='store_true')
    p.add_argument('--remote', help='directory of the worker wrappers rcompare and rcheck (default $%s)' % REMOTE_ENV)
    p = sub.add_parser('refuse', help='revert applied names on gate evidence (lint, debt, exit checks)')
    p.add_argument('--root', default='.')
    p.add_argument('--out', required=True)
    p.add_argument('--name', nargs='+', required=True)
    p.add_argument('--reason', required=True, help='diff class, e.g. lint:-Wint-conversion')
    p.add_argument('--units', help='the files/sites that showed it')
    p = sub.add_parser('outside', help='write out/outside_files.tsv citing a clean roundtrip receipt (xlane gate)')
    p.add_argument('--root', default='.')
    p.add_argument('--out', required=True)
    p.add_argument('--base', required=True)
    p.add_argument('--receipt', required=True, help='rt_*.jsonl of a clean roundtrip of BASE..HEAD')
    p = sub.add_parser('fold')
    p.add_argument('--root', default='.')
    p.add_argument('--out', required=True)
    p.add_argument('--only-folders', nargs='*', default=[])
    p.add_argument('--exclude-files')
    p.add_argument('--apply', action='store_true')
    p.add_argument('--expect-head')
    p.add_argument('--max-headers', type=int)
    args = ap.parse_args(argv)
    if args.cmd == 'worklist':
        return cmd_worklist(args)
    if args.cmd == 'apply':
        return cmd_worklist(args, apply=True)
    if args.cmd == 'prove':
        return cmd_prove(args)
    if args.cmd == 'refuse':
        return cmd_refuse(args)
    if args.cmd == 'outside':
        print(write_outside(Path(args.root).resolve(), args.out, args.base, args.receipt), 'files')
        return 0
    if args.cmd == 'fold':
        import home_fold
        return home_fold.run(args)


if __name__ == '__main__':
    raise SystemExit(main())
