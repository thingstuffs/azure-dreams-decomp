#!/usr/bin/env python3
"""Does a source name a routine or an object of ANOTHER program that only shares the address?

    python3 tools/lint/wrong_program_refs.py [--root R] SOURCE.c ... | --base REV | --all   [--known FILE] [--tsv FILE]

The town scenes, the dungeon and the monster banks run at the same addresses at different times.  A readable name lowers
to `func_<address>`, so a name of the wrong program gives equal bytes and no compare sees it.  This compares places on the
disc instead of names or addresses:

  used   where the reference leads: the routine that holds it -> each image it is linked in, with that place's bindings and
         copy links -> file offset of the address in that image (or in the engine of the same container) -> home of the copy
  named  the sources that define the name (a routine), or the scope of its config/names.tsv row (data; without one, the
         container of its evidence file)

  sure     what lies there is not the named routine, or no program of the same container holds the named owner
  likely   (--all and --tsv only) a load that no record proves, data named by evidence of another place, or a call into the
           middle of a routine (code linked against the named program): read it
  copy     (--tsv only) one text is linked in many places: the name is right at the home, and this copy reaches its own routine
  twin     (--tsv only) the bytes of the town engine that the dungeon file holds a second time, under the other copy's name
Not reported: names of resident code, places of a foreign program (`foreign-program:` headers), and what cannot be judged
(Checker.open): an address in another load of the same container, a data name used in every scene, a unit without an image.
--base also takes the users of a changed name row or macro, and the units whose copy link or module record changed.
Places that were read and stay are in config/lint/wrong_program_known.tsv (source, symbol, reason); --known names another table.  A row whose
source or name is gone, or whose place is no finding any more, is reported: take it out.  With --base only what the change itself made so.
Exit 0 nothing sure and no such row, 1 something of it, 2 could not look."""
from __future__ import annotations

import argparse
import collections
import csv
import json
import re
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve()
sys.path[:0] = [str(HERE.parents[1]), str(HERE.parents[1] / 'headers')]

import cscan                                                     # noqa: E402
from gate import linklist                                        # noqa: E402
from name_scope import Geometry, Location, NameTable, Sources, symbol_address     # noqa: E402

RESIDENT = (0x8002D000, 0x80088760)      # the executable with its uninitialised data; the engines start after it
OVERLAY = 0x80016000
KNOWN = 'config/lint/wrong_program_known.tsv'
INCLUDE = re.compile(r'"([^"]+)"')
WORD = re.compile(r'\b[A-Za-z_]\w*\b')
FOREIGN = re.compile(r'\b(main|town|dungeon|ovmovie) (0x[0-9A-Fa-f]+)-(0x[0-9A-Fa-f]+)')
NOT_JUDGED = ('other load', 'object of each scene', 'no owner known', 'same container by evidence')
LINK_INPUTS = ('config/link/copy_links.json', 'config/overlays/modules.json', 'config/overlays/module_placements.json')
COLUMNS = ('source', 'line', 'image', 'symbol', 'address', 'named_owner', 'right_owner', 'kind', 'grade', 'place', 'routine', 'why')


class Checker:
    def __init__(self, root):
        self.root = Path(root)
        self.geometry = Geometry(self.root)
        self.sources = Sources(self.root, self.geometry.rows)
        self.links = linklist.load(self.root)
        self.views, _, self.entries, _ = self.links
        self.names = NameTable.read(self.root)
        self.symbol = {}
        for row in self.names.rows:
            if not row.evidence.startswith('copy_of='):
                self.symbol.setdefault(row.new, row)
        self.copy_links = linklist.copy_links(self.root)
        self.rows_by_file = collections.defaultdict(list)
        self.rows_by_symbol = collections.defaultdict(set)
        for rid, row in self.geometry.rows.items():
            if row.get('foff') is None:
                continue
            for path in self.sources.paths_of(self.geometry.home(rid)['id']):
                self.rows_by_file[path].append(row)
            if not row.get('source_row'):
                for name in {row.get('true_name'), row.get('func')} | set(row.get('defs') or ()):
                    self.rows_by_symbol[name].add(rid)
        self.foreign = []
        for path in sorted((self.root / 'include').rglob('*imports.h')):
            for line in path.read_text(errors='replace').splitlines():
                if 'foreign-program:' in line:
                    self.foreign += [(c, int(a, 16), int(b, 16)) for c, a, b in FOREIGN.findall(line)]
        self._scan, self._defs = {}, {}
        self._macros, self.path, self.open = {}, '', set()       # open: (source, name, reason, image or row) of what was not judged
        self._evidence = {}
        self.copies = collections.defaultdict(list)
        for entry in self.entries.values():
            self.copies[entry['home']].append(entry)
        # a native module's unit is linked by its import list, not by the address in the symbol
        self.imports = {}
        read = lambda name, key: json.loads((self.root / 'config/overlays' / name).read_text())[key]
        for unit in read('modules.json', 'modules') + read('module_placements.json', 'placements'):
            bound = {i['symbol']: i['vma'] for i in unit['imports'] if i.get('vma')}
            for member in unit['members']:
                self.imports[member.get('row') or member['id']] = bound
        self.engines = {c: next((im for im in self.geometry.images.real if im.name == c + '/engine'), None) for c in ('town', 'dungeon')}
        self.names.rows_at = collections.defaultdict(list)
        for row in self.names.rows:
            for location in row.scope:
                self.names.rows_at[self.geometry.normalise(location)].append(row)

    # -- text
    def scan(self, path):
        if path not in self._scan:
            try:
                self._scan[path] = cscan.scan((self.root / path).read_text(errors='replace'))
            except OSError:
                self._scan[path] = None
        return self._scan[path]

    def defines(self, path):
        """Names of the routines and objects a source defines."""
        if path not in self._defs:
            out, scan = set(), self.scan(path) if path.endswith('.c') else None
            for item in scan.items if scan else ():
                if item.kind == 'def' or (item.kind == 'decl' and not {'extern', 'typedef'} & set(item.storage)):
                    out |= {d.name for d in item.decls if item.kind == 'def' or not d.is_function}
            self._defs[path] = out
        return self._defs[path]

    # -- places
    def is_foreign(self, container, foff):
        return any(c == container and lo <= foff < hi for c, lo, hi in self.foreign)

    def image_of(self, row):
        """The largest real image that runs the row's bytes at the row's address, or None."""
        base = self.geometry.base_of(row)
        if base is None:
            return None
        found = [im for im in self.geometry.images.with_foff(row['container'], row['foff']) if im.delta == base - row['foff']]
        return max(found, key=lambda im: (im.size, im.source == 'link', im.name), default=None)

    def places(self, rows, symbol, address):
        """(row, image, address there, Location or None) for each place that links one of the rows."""
        for row in rows:
            rid = row['id']
            if row['container'] == 'slus' or self.is_foreign(row['container'], row['foff']):
                continue
            image = self.image_of(row)
            if image is None:
                self.open.add((self.path, symbol, 'no image', rid))
                continue
            entry, target = self.entries.get(rid), address
            if entry is not None:
                try:
                    target = linklist._binding(self.links, entry, address)
                except ValueError:                       # two copies in one image: only the link itself can tell
                    self.open.add((self.path, symbol, 'ambiguous binding', rid))
                    continue
            if symbol in self.imports.get(rid, {}):
                target = self.imports[rid][symbol]
            elif symbol.startswith('func_') and address in self.copy_links.get(rid, {}):
                target = self.copy_links[rid][address][0]
            found = None
            views = [image, self.engines.get(row['container'])]
            for other in self.engines.values():          # bytes of the town engine that the dungeon file also holds, at the same offsets
                if other.container != row['container'] and other.delta == image.delta and other.has_foff(row['foff']):
                    views = [other]
            for view in views:
                if view and view.has_vma(target):
                    found = view.location(target)
                    break
            yield row, image, target, found

    # -- what a name stands for, what a place holds
    def routine_at(self, location):
        """(home row id, the sources that hold it, load address in the home, starts there) of the code at a place."""
        home = self.geometry.normalise(location)
        owner = self.geometry.owner(home)
        if owner is None:
            return None
        row = self.geometry.rows[owner[1]]
        base = self.geometry.base_of(row)
        return owner[1], self.sources.paths_of(owner[1]), None if base is None else base + home.offset - row['foff'], home.offset == row['foff']

    def right_name(self, location):
        """The name of the routine or object at a place, with its source; 'data' where no routine is registered."""
        found = self.routine_at(location)
        home = self.geometry.normalise(location)
        if found is None:
            names = [r.new for r in self.names.rows_at.get(home, ())]
            return 'data' + (' ' + names[0] if names else '')
        rid, paths, address, start = found
        for path in sorted(paths):
            defs = self.defines(path)
            for row in self.names.by_addr.get(address, ()):
                if row.new in defs:
                    return '%s (%s)' % (row.new, path)
        real = sorted(p for p in paths if p.startswith('src/'))
        return '%s%s (%s)' % (rid, '' if start else ' +0x%X' % (home.offset - self.geometry.rows[rid]['foff']), ', '.join(real) or 'no source')

    def owners(self, name):
        """[(home row id, source)] of the sources that define a routine's name."""
        row = self.symbol[name]
        out = set()
        for rid in self.rows_by_symbol.get(row.old, set()) | self.rows_by_symbol.get(name, set()):
            for path in self.sources.paths_of(rid):
                if name in self.defines(path):
                    out.add((rid, path))
        return sorted(out)

    # -- references of a source
    def included(self, path):
        """The headers a source reads, with those they include."""
        out, todo = [], [path]
        while todo:
            scan = self.scan(todo.pop())
            for d in scan.directives if scan else ():
                m = INCLUDE.search(d.arg) if d.kind == 'include' else None
                if m and 'include/' + m[1] not in out:
                    out.append('include/' + m[1])
                    todo.append(out[-1])
        return out

    def macros(self, path):
        """{macro or inline routine of the file or of a header: names in its body}."""
        if path not in self._macros:
            out, scan = {}, self.scan(path)
            for d in scan.directives if scan else ():
                if d.kind == 'define':
                    m = re.match(r'\s*(\w+)(.*)', cscan.mask(d.arg), re.S)
                    if m:
                        out[m[1]] = set(WORD.findall(m[2]))
            if path.endswith('.h'):
                for item in scan.items if scan else ():
                    if item.kind == 'def' and item.decls:
                        out[item.decls[0].name] = set(WORD.findall(scan.masked[slice(*item.body)]))
            self._macros[path] = out
        return self._macros[path]

    def references(self, path):
        """[(name, line, kind, routine that holds it or None, macro or None)] of overlay names in a source."""
        scan = self.scan(path)
        if scan is None:
            return
        macros = {}
        for header in self.included(path) + [path]:
            macros.update(self.macros(header))
        reach = {}

        def through(word, seen=()):
            if word not in reach:
                found = set()
                for w in macros.get(word, ()):
                    if w in macros and w not in seen and w != word:
                        found |= through(w, seen + (word,))
                    if self.is_overlay(w):
                        found.add(w)
                reach[word] = found
            return reach[word]
        code = scan.masked
        for d in scan.directives:
            code = code[:d.start] + re.sub(r'[^\n]', ' ', code[d.start:d.end]) + code[d.end:]
        spans = [(i.body[0], i.body[1], i.decls[0].name) for i in scan.items if i.kind == 'def' and i.body and i.decls]
        declared = [(i.start, i.end, 'extern' in i.storage or any(d.is_function for d in i.decls)) for i in scan.items if i.kind == 'decl']
        heads = [(i.start, i.body[0]) for i in scan.items if i.kind == 'def' and i.body]
        for m in WORD.finditer(code):
            word, at = m[0], m.start()
            direct, via = self.is_overlay(word), through(word) if word in macros else ()
            if not direct and not via:
                continue
            if code[:at].rstrip()[-1:] == '.' or code[:at].rstrip()[-2:] == '->' or any(a <= at < b for a, b in heads):
                continue
            routine = next((n for a, b, n in spans if a <= at < b), None)
            line = code.count('\n', 0, at) + 1
            if direct:
                before, after = code[:at].rstrip(), code[m.end():].lstrip()
                kind = 'call' if after[:1] == '(' else 'value'
                if routine is None and any(a <= at < b and e for a, b, e in declared):
                    kind = 'extern'
                yield word, line, kind, routine, None
            for name in via:
                yield name, line, 'value', routine, word

    def is_overlay(self, name):
        row = self.symbol.get(name)
        return row is not None and row.addr >= OVERLAY and not RESIDENT[0] <= row.addr < RESIDENT[1]

    def rows_of(self, path, routine):
        rows = list({r['id']: r for r in self.rows_by_file.get(path, ())}.values())
        old = {routine, self.symbol[routine].old if routine in self.symbol else routine}
        found = [r for r in rows if old & ({(h := self.geometry.home(r['id'])).get('func'), h.get('true_name')} | set(h.get('defs') or ()))]
        return found or rows

    def twin(self, location):
        """The town engine's place of bytes that the dungeon file holds a second time; any other place as it is."""
        if location.container == 'dungeon' and self.engines['town'] and any(
                im.delta == self.engines['town'].delta for im in self.geometry.images.with_foff(*location)):
            return Location('town', location.offset)
        return location

    def start_of(self, rid, address):
        """The place of a routine: the address within its home row, else the start of the row."""
        row = self.geometry.rows[rid]
        if row.get('foff') is None:
            return None
        return self.geometry.location_of(rid, address) or Location(row['container'], row['foff'])

    def evidence_places(self, name, files):
        if name not in self._evidence:
            row = self.symbol[name]
            self._evidence[name] = {self.geometry.normalise(l) for f in files for *_, l in
                                    self.places(self.rows_of(f, None), row.old, row.addr) if l}
        return self._evidence[name]

    def programs_of(self, rid, address):
        """Containers with a home or a copy of a home row."""
        return {self.geometry.rows[rid]['container']} | {e['container'] for e in self.copies.get(rid, ())}

    def judge(self, name, row, image, target, found):
        """(grade or None, why, named owner) of one place."""
        entry = self.symbol[name]
        owners = self.owners(name)
        if owners:
            named = ' | '.join(sorted({p for _, p in owners}))
            if found is None:
                if any(row['container'] in self.programs_of(rid, target) for rid, _ in owners):
                    return None, 'other load', named
                if row['container'] == 'main':               # no record says over which engine the card screens run
                    return 'likely', 'load not proven', named
                return 'sure', 'container', named
            here = self.routine_at(found)
            if here and here[1] & {p for _, p in owners} and (not here[3] or any(here[0] == rid for rid, _ in owners) or name in self.defines(next(iter(here[1] & {p for _, p in owners})))):
                return None, 'owner', named
            mine = {self.twin(l) for rid, _ in owners if (l := self.start_of(rid, entry.addr))}
            if self.twin(found) in mine:
                return 'twin', 'the same bytes in both files', named
            if entry.old.startswith('D_') and any(row['container'] in self.programs_of(rid, target) for rid, _ in owners):
                return None, 'object of each scene', named
            return 'sure', 'place', named
        if entry.scope:
            scope = {self.geometry.normalise(l) for l in entry.scope}
            named = ','.join(map(str, entry.scope))
            if found is None:
                return (None, 'other load', named) if row['container'] in {l.container for l in scope} else ('sure', 'container', named)
            if self.geometry.normalise(found) in scope:
                return None, 'owner', named
            return ('sure' if row['container'] not in {l.container for l in scope} else 'likely'), 'scope', named
        if entry.old.startswith('func_') and found and self.right_name(found).split(' (')[0] == name:
            return None, 'owner', ''
        files = re.findall(r'\bsrc/[\w./-]+\.c\b', entry.evidence)
        homes = {r['container'] for f in files for r in self.rows_by_file.get(f, ()) if r['container'] != 'slus'}
        if not homes:
            return None, 'no owner known', ''
        there = self.evidence_places(name, files)
        if found and self.geometry.normalise(found) in there:
            return None, 'owner', files[0]
        if row['container'] not in homes:
            return 'likely', 'evidence container', files[0]
        if found and there:                                  # an import bound to another address was bound on purpose
            return 'likely' if target == entry.addr else 'copy', 'evidence place', files[0]
        return None, 'same container by evidence', ''

    def check(self, path):
        """The findings of one source, and the count of every verdict."""
        out, own, seen = [], self.defines(path), {}
        self.path = path
        for name, line, kind, routine, macro in self.references(path):
            if name in own:
                continue
            key = name, routine
            if key not in seen:
                seen[key], verdicts = [], {}
                symbol = self.symbol[name]
                for row, image, target, found in self.places(self.rows_of(path, routine), symbol.old, symbol.addr):
                    grade, why, named = self.judge(name, row, image, target, found)
                    if why in NOT_JUDGED:
                        self.open.add((path, name, why, image.name))
                    if grade == 'sure' and kind == 'call' and found and (at := self.routine_at(found)) and not at[3] and '+0x' in self.right_name(found):
                        grade, why = 'likely', 'call into the middle of a routine: linked against the named program'
                    verdicts[row['id']] = image.name, target, found, grade, why, named
                group = collections.defaultdict(list)
                for rid, verdict in verdicts.items():
                    group[self.geometry.home(rid)['id']].append(verdict[3])
                for rid, (image, target, found, grade, why, named) in verdicts.items():
                    home = self.geometry.home(rid)['id']
                    right = verdicts[home][3] is None if home in verdicts else None in group[home]
                    if grade and right:                          # one text for many places: the name is that of the home
                        grade = 'copy'
                    if grade:
                        seen[key].append((image, target, found, grade, why, named))
            for image, target, found, grade, why, named in seen[key]:
                out.append(dict(source=path, line=line, image=image, symbol=name, address='0x%08X' % target, named_owner=named,
                                right_owner=self.right_name(found) if found else 'outside the image', kind=kind, grade=grade,
                                place=str(found or ''), routine=(routine or '') + (' via ' + macro if macro else ''), why=why))
        return out


def macros(text):
    """{name: text} of the macros a header defines, continued lines included."""
    return {m[1]: m[0] for m in re.finditer(r'^[ \t]*#[ \t]*define[ \t]+(\w+)(?:\\\n|.)*', text, re.M)}


def link_records(texts):
    """{(file, key): (what the record says, rows it speaks for, sources it names)} of the link inputs that decide where a reference leads."""
    out = {}
    for path, text in texts.items():
        data = json.loads(text or '{}')
        for row, links in data.get('units', {}).items():
            out[path, row] = links, [row], []
        for m in data.get('modules', []) + data.get('placements', []):
            rows = [r for x in m.get('members', []) for r in (x.get('id'), x.get('home'), x.get('row')) if r]
            out[path, m['key']] = [m.get(k) for k in ('imports', 'bindings', 'members')], rows, [m['source']] if m.get('source') else []
    return out


def changed_sources(root, base, checker):
    """Sources a change since a revision can touch: the changed ones, those that use a name whose row in config/names.tsv changed or a
    macro whose text changed, and those whose copy link, module or placement record changed.  A changed prototype or type moves no name."""
    def git(*a, ok=(0,)):
        done = subprocess.run(['git', '-C', str(root), *a], capture_output=True, text=True, errors='replace')
        if done.returncode not in ok:
            raise OSError(done.stderr.strip())
        return done.stdout
    old = lambda path: git('show', '%s:%s' % (base, path)) if git('ls-tree', '--name-only', base, '--', path) else ''     # noqa: E731
    new = lambda path: (Path(root) / path).read_text(errors='replace') if (Path(root) / path).is_file() else ''            # noqa: E731
    out = {p for p in git('diff', '--name-only', '--diff-filter=d', base, '--', 'src').splitlines() if p.endswith('.c')}
    words = {c[2] for l in git('diff', '-U0', base, '--', 'config/names.tsv').splitlines() if l.startswith('+0x') and len(c := l.split('\t')) > 2}
    for path in git('diff', '--name-only', base, '--', 'include', 'src/*.h').splitlines():
        before, now = macros(old(path)), macros(new(path))
        words |= {name for name, text in now.items() if before.get(name) != text}
    if words:
        done = subprocess.run(['git', '-C', str(root), 'grep', '-lwFf', '-', '--', 'src/*.c'], input='\n'.join(sorted(words)), capture_output=True, text=True)
        out |= set(done.stdout.split())
    paths = git('diff', '--name-only', base, '--', *LINK_INPUTS).splitlines()
    before, now = link_records({p: old(p) for p in paths}), link_records({p: new(p) for p in paths})
    for key in before.keys() | now.keys():
        if before.get(key, (None,))[0] != now.get(key, (None,))[0]:
            for _, rows, sources in filter(None, (before.get(key), now.get(key))):
                out |= set(sources)
                for row in rows:
                    if row in checker.geometry.rows:
                        out |= set(checker.sources.paths_of(checker.geometry.home(row)['id']))
    return sorted(p for p in out if (Path(root) / p).is_file())


def read_known(path):
    """{(source, symbol)} of the rows accepted before, each with a reason."""
    with open(path, newline='') as fh:
        return {(r['source'], r['symbol']) for r in csv.DictReader(fh, delimiter='\t') if r.get('reason')}


def gone(known, read):
    """{row: why} of the accepted rows whose source, or whose name in it, does not exist; read gives the text of a path, '' without one."""
    out = {}
    for path, symbol in known:
        text = read(path)
        if symbol not in WORD.findall(cscan.mask(text)):
            out[path, symbol] = 'the source does not use the name' if text else 'there is no such source'
    return out


def text_at(root, base, path):
    if base is None:
        return (Path(root) / path).read_text(errors='replace') if (Path(root) / path).is_file() else ''
    return subprocess.run(['git', '-C', str(root), 'show', '%s:%s' % (base, path)], capture_output=True, text=True, errors='replace').stdout


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('sources', nargs='*')
    ap.add_argument('--root', default=str(HERE.parents[2]))
    ap.add_argument('--base', help='look at what changed since this revision')
    ap.add_argument('--all', action='store_true', help='every source (about two minutes)')
    ap.add_argument('--known', help='accepted rows: source, symbol, reason (default %s)' % KNOWN)
    ap.add_argument('--tsv', help='write every row here, the grades copy and twin too')
    a = ap.parse_args(argv)
    try:
        paths = list(a.sources)
        for path in paths:
            (Path(a.root) / path).stat()
        if a.all:
            paths = sorted(str(p.relative_to(a.root)) for p in (Path(a.root) / 'src').rglob('*.c'))
        table = a.known or (KNOWN if (Path(a.root) / KNOWN).is_file() else None)
        known = read_known(Path(a.root) / table) if table else set()
        old = gone(known, lambda p: text_at(a.root, None, p))
        if a.base:                                               # an item answers for what it changes, not for a row that was gone before
            old = {row: why for row, why in old.items() if row not in gone([row], lambda p: text_at(a.root, a.base, p))}
        if not paths and not a.base:
            return 0
        checker = Checker(a.root)
        if a.base and not a.all:
            paths += [p for p in changed_sources(a.root, a.base, checker) if p not in paths]
        rows = [r for p in paths for r in checker.check(p)]
    except (OSError, ValueError, KeyError) as error:
        print('wrong_program_refs: could not look: %s' % error, file=sys.stderr)
        return 2
    if a.tsv:
        with open(a.tsv, 'w', newline='') as fh:
            w = csv.DictWriter(fh, COLUMNS, delimiter='\t', lineterminator='\n')
            w.writeheader()
            w.writerows(rows)
    found = {(r['source'], r['symbol']) for r in rows if r['grade'] in ('sure', 'likely')}
    old.update({row: 'the place is no finding any more' for row in known - found if row[0] in paths and row not in old})
    for (path, symbol), why in sorted(old.items()):              # the first words are those the callers look for
        print('WRONG PROGRAM list: %s has a row for %s in %s, but %s: take the row out' % (table, symbol, path, why))
    shown, fault, wanted = set(), bool(old), ('sure', 'likely') if a.all or a.tsv else ('sure',)
    for r in rows:
        key = r['source'], r['symbol']
        if r['grade'] not in wanted or key in shown or key in known:
            continue
        shown.add(key)
        fault |= r['grade'] == 'sure'
        print('%s %s:%s: %s means %s; at %s %s holds %s' % ('WRONG PROGRAM' if r['grade'] == 'sure' else 'look at',
              r['source'], r['line'], r['symbol'], r['named_owner'] or '?', r['address'], r['image'], r['right_owner']))
    print('wrong_program_refs: %d sources, %d names to repair or to accept' % (len(paths), len(shown)), file=sys.stderr)
    return 1 if fault else 0


if __name__ == '__main__':
    sys.exit(main())
