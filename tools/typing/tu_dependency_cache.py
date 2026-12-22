"""Cached preprocessor dependency lists for the unit compare (tu_identity).

A `clang -M` run per unit answers "which files does this unit read".  The answer is kept under a digest of everything
that can change it, so after an edit only the units whose own reading changed are scanned again:

  unit      its path (a quoted include starts in the includer's directory);
  scanner   the command line, `clang --version`, the binary's size and time, and the include-path environment;
  files     for every file the unit read: its path and its digest (below);
  names     for every one of those files: all paths under src/ and include/ that have the same base name.  A search
            that failed on the way to a file, or one that would now be answered by a new file, always looks for that
            base name, so a header added, deleted, renamed or shadowed changes this set.

By induction over the include directives a unit with an equal digest is read identically: the first file is the same,
so its first directive is the same, its lookups have the same candidates, so it opens the same file, and so on.

File digest.  Only directives steer the preprocessor, so a file counts by its directive lines (comments removed,
spliced lines joined) and not by its declarations: a field retyped in a header read by every unit changes no answer.
Where that reading of the text is not certain (`directives` returns None) the whole content counts, and a unit that
reaches a file using a position- or text-dependent feature (POSITIONAL) counts every file by its whole content.
AZURE_TU_DEPS_KEY=content makes that the rule for every unit.

Never cached, always scanned: partition units (their input is generated from configuration and ledgers), units that
read a file outside src/ and include/, units that reach `__has_include` or a path of the form `name/../`, and every
unit of a tree with a linked directory under src/ or include/.  A failed scan is never stored, and nothing is stored
when a file changed between its digest and the end of the scan.

Every run scans some of its hits again (AZURE_TU_DEPS_AUDIT, default 8).  A difference empties the cache, is reported
on stderr and the run falls back to scanning every unit.

Location: AZURE_TU_DEPS_CACHE (a directory; `0` turns the cache off), else tu_deps beside AZURE_OBJECT_CACHE_DIR, else
no cache.  Entries hold no absolute path: checkouts share them.
"""
from __future__ import annotations

import hashlib
import json
import os
from pathlib import Path
import random
import re
import shutil
import sqlite3
import subprocess
import sys
import time

SCHEMA = 'tu-deps-1'
TOP = ('src', 'include')
COMMAND = ('clang', '--target=mipsel-unknown-none', '-w', '-M', '-I', 'include')
ENVIRONMENT = ('CPATH', 'C_INCLUDE_PATH', 'CCC_OVERRIDE_OPTIONS', 'CPLUS_INCLUDE_PATH', 'COMPILER_PATH')
KEEP_DAYS = 14
KEEP_ROWS = 1_000_000

UNCACHEABLE = re.compile(rb'__has_include|__has_embed|\w/\.\./')
POSITIONAL = re.compile(rb'__LINE__|__COUNTER__|__INCLUDE_LEVEL__|__(?:BASE_)?FILE|__TIME|__DATE__|_Pragma')
SPLICE = re.compile(rb'\\[ \t\f\v]*\n')
TOKENS = re.compile(rb'"(?:\\.|[^"\\\n])*(?:"|(?=\n)|\Z)|\'(?:\\.|[^\'\\\n])*(?:\'|(?=\n)|\Z)'
                    rb'|/\*.*?(?:\*/|\Z)|//[^\n]*', re.S)
DIRECTIVE = re.compile(rb'(?m)^[ \t\f\v]*#[^\n]*')
ODD = re.compile(rb'[\r\0]|%:|\?\?|\A\xef\xbb\xbf|include[^\n]*<[^>\n]*(?:/[/*]|[\'"])')


def directives(text):
    """The directive lines of a file, comments out and splices joined; None when the reading is not certain."""
    if ODD.search(text):
        return None
    text = SPLICE.sub(b'', text)
    if ODD.search(text):
        return None
    certain = True

    def strip(match):
        nonlocal certain
        token = match[0]
        if token[:2] == b'/*':
            if len(token) < 4 or token[-2:] != b'*/':
                certain = False
            return b' '
        return b' ' if token[:2] == b'//' else token
    clean = TOKENS.sub(strip, text)
    return b'\n'.join(line.strip() for line in DIRECTIVE.findall(clean)) if certain else None


def location():
    """The cache directory, or None."""
    given = os.environ.get('AZURE_TU_DEPS_CACHE')
    if given:
        return None if given == '0' else Path(given)
    objects = os.environ.get('AZURE_OBJECT_CACHE_DIR')
    return Path(objects).parent / 'tu_deps' if objects else None


def scanner_identity():
    binary = os.path.realpath(shutil.which(COMMAND[0]) or '')
    st = os.stat(binary)
    version = subprocess.run([COMMAND[0], '--version'], capture_output=True, check=True).stdout.decode()
    return json.dumps([SCHEMA, COMMAND, version, st.st_size, st.st_mtime_ns,
                       [os.environ.get(name) for name in ENVIRONMENT]])


def _stat(path):
    st = os.lstat(path)
    return st.st_ino, st.st_size, st.st_mtime_ns, st.st_ctime_ns


def _walk(root):
    """(sorted relative paths, True when a directory under TOP is a link)."""
    paths, linked = [], False

    def failed(error):
        raise error
    for top in TOP:
        linked |= os.path.islink(os.path.join(root, top))
        for folder, dirs, files in os.walk(os.path.join(root, top), onerror=failed):
            linked |= any(os.path.islink(os.path.join(folder, d)) for d in dirs)
            rel = os.path.relpath(folder, root)
            paths.extend(rel + '/' + name for name in files)
    return sorted(paths), linked


class Tree:
    """Digests of every file under src/ and include/, read once."""

    def __init__(self, root, skeletons=None, whole=False):
        self.root = str(root)
        self.whole = whole or os.environ.get('AZURE_TU_DEPS_KEY') == 'content'
        self.paths, self.linked = _walk(self.root)
        self.stat, self.content, self.short = {}, {}, {}
        self.refused, self.positional, self.new_skeletons = set(), set(), {}
        skeletons = skeletons or {}
        names = {}
        for path in self.paths:
            full = os.path.join(self.root, path)
            self.stat[path] = _stat(full)
            if os.path.islink(full) or not os.path.isfile(full):
                self.refused.add(path)
                text = b''
            else:
                with open(full, 'rb') as fh:
                    text = fh.read()
            digest = self.content[path] = hashlib.sha256(text).hexdigest()
            known = skeletons.get(digest)
            if known is None:
                lines = directives(text)
                known = ('c' + digest if lines is None else 'd' + hashlib.sha256(lines).hexdigest(),
                         bool(UNCACHEABLE.search(text)), bool(POSITIONAL.search(text)))
                # a splice can hide either name
                joined = SPLICE.sub(b'', text)
                if joined != text:
                    known = (known[0], known[1] or bool(UNCACHEABLE.search(joined)),
                             known[2] or bool(POSITIONAL.search(joined)))
                self.new_skeletons[digest] = known
            self.short[path] = known[0]
            if known[1]:
                self.refused.add(path)
            if known[2]:
                self.positional.add(path)
            names.setdefault(path.rsplit('/', 1)[1], []).append(path)
        self.names = {name: hashlib.sha256('\0'.join(paths).encode()).hexdigest() for name, paths in names.items()}

    def digest(self, scanner, unit, deps):
        """The digest of the unit read through deps (its own path first), or None when it may not be cached."""
        if self.linked or any(p in self.refused or p not in self.content for p in deps):
            return None
        whole = self.whole or any(p in self.positional for p in deps)
        table = self.content if whole else self.short
        parts = [scanner, unit, 'whole' if whole else 'directives']
        for path in deps:
            parts += [path, table[path], self.names[path.rsplit('/', 1)[1]]]
        return hashlib.sha256('\0'.join(parts).encode()).hexdigest()

    def unchanged(self):
        """(the set of paths is as it was, the paths whose file is not what was read)."""
        paths, linked = _walk(self.root)
        if paths != self.paths or linked != self.linked:
            return False, set()
        return True, {p for p in paths if _stat(os.path.join(self.root, p)) != self.stat[p]}


class Store:
    """answers(unit, digest) -> dependency list; skeletons(content digest) -> directive digest and flags."""

    def __init__(self, directory):
        directory = Path(directory)
        directory.mkdir(parents=True, exist_ok=True)
        self.db = sqlite3.connect(directory / 'deps.sqlite', timeout=60, isolation_level=None)
        self.db.execute('PRAGMA journal_mode=WAL')
        self.db.execute('PRAGMA synchronous=NORMAL')
        self.db.execute('CREATE TABLE IF NOT EXISTS lists(id TEXT PRIMARY KEY, body TEXT NOT NULL) WITHOUT ROWID')
        self.db.execute('CREATE TABLE IF NOT EXISTS answers(scanner TEXT, unit TEXT, digest TEXT, list TEXT NOT NULL,'
                        ' used INTEGER NOT NULL, PRIMARY KEY(scanner, unit, digest)) WITHOUT ROWID')
        self.db.execute('CREATE TABLE IF NOT EXISTS skeletons(digest TEXT PRIMARY KEY, body TEXT NOT NULL,'
                        ' used INTEGER NOT NULL) WITHOUT ROWID')

    def skeletons(self, schema):
        return {d: tuple(json.loads(b)[1:]) for d, b in self.db.execute('SELECT digest, body FROM skeletons')
                if json.loads(b)[0] == schema}

    def answers(self, scanner):
        """unit -> {list id: set of digests}, and list id -> dependency list."""
        result = {}
        for unit, digest, name in self.db.execute('SELECT unit, digest, list FROM answers WHERE scanner=?', (scanner,)):
            result.setdefault(unit, {}).setdefault(name, set()).add(digest)
        lists = {}
        for name, body in self.db.execute('SELECT id, body FROM lists'):
            if hashlib.sha256(body.encode()).hexdigest() == name:       # a damaged row is a miss
                lists[name] = json.loads(body)
        return result, lists

    def save(self, scanner, schema, fresh, touched, skeletons):
        """fresh: [(unit, digest, deps)]; touched: [(unit, digest)] answered from the cache."""
        now = int(time.time())
        self.db.execute('BEGIN IMMEDIATE')
        try:
            for unit, digest, deps in fresh:
                body = json.dumps(deps, separators=(',', ':'))
                name = hashlib.sha256(body.encode()).hexdigest()
                self.db.execute('INSERT OR REPLACE INTO lists VALUES(?,?)', (name, body))
                self.db.execute('INSERT OR REPLACE INTO answers VALUES(?,?,?,?,?)', (scanner, unit, digest, name, now))
            self.db.executemany('UPDATE answers SET used=? WHERE scanner=? AND unit=? AND digest=? AND used<?',
                                [(now, scanner, u, d, now - 86400) for u, d in touched])
            self.db.executemany('INSERT OR REPLACE INTO skeletons VALUES(?,?,?)',
                                [(d, json.dumps([schema, *known]), now) for d, known in skeletons.items()])
            if fresh:
                old = now - KEEP_DAYS * 86400
                self.db.execute('DELETE FROM answers WHERE used<?', (old,))
                self.db.execute('DELETE FROM skeletons WHERE used<?', (old,))
                count = self.db.execute('SELECT count(*) FROM answers').fetchone()[0]
                if count > KEEP_ROWS:
                    self.clear()
                self.db.execute('DELETE FROM lists WHERE id NOT IN (SELECT list FROM answers)')
            self.db.execute('COMMIT')
        except BaseException:
            self.db.execute('ROLLBACK')
            raise

    def clear(self):
        for table in ('answers', 'lists', 'skeletons'):
            self.db.execute('DELETE FROM ' + table)


def dependencies(root, units, scan, *, never=(), log=None):
    """unit -> sorted dependency list (without the unit) for every unit.

    scan(units) -> iterable of (unit, dependency list or None-safe list, cacheable): the real scanner; cacheable is
    False when the unit read something this module does not digest.  never: units that are always scanned."""
    units, never = list(units), set(never)
    note = log or (lambda message: print('tu_identity: ' + message, file=sys.stderr))
    directory = location()
    if directory is None:
        return {u: deps for u, deps, _ in scan(units)}
    started = time.time()
    try:
        store = Store(directory)
        tree = Tree(root, store.skeletons(SCHEMA))
        scanner = hashlib.sha256(scanner_identity().encode()).hexdigest()
        known, lists = store.answers(scanner)
    except (sqlite3.Error, OSError, ValueError, subprocess.SubprocessError) as exc:
        note('dependency cache unusable (%s): scanning every unit' % exc)
        return {u: deps for u, deps, _ in scan(units)}
    result, touched = {}, []
    for unit in units:
        if unit in never:
            continue
        for name, digests in known.get(unit, {}).items():
            deps = lists.get(name)
            if not deps or deps[0] != unit:
                continue
            digest = tree.digest(scanner, unit, deps)
            if digest is not None and digest in digests:
                result[unit] = sorted(deps[1:])
                touched.append((unit, digest))
                break
    found = time.time()
    misses = [u for u in units if u not in result]
    count = max(0, int(os.environ.get('AZURE_TU_DEPS_AUDIT') or 8))
    audit = set(random.sample(sorted(result), min(count, len(result))))
    fresh, wrong = [], []
    for unit, deps, cacheable in scan([u for u in units if u in audit or u not in result]):
        if unit in audit:
            if deps != result[unit]:
                wrong.append(unit)
            continue
        result[unit] = deps
        if cacheable and unit not in never:
            digest = tree.digest(scanner, unit, [unit, *deps])
            if digest is not None:
                fresh.append((unit, digest, [unit, *deps]))
    try:
        if wrong:
            note('DEPENDENCY CACHE WRONG for %s: emptied, scanning every unit' % ', '.join(wrong[:5]))
            store.clear()
            return {u: deps for u, deps, _ in scan(units)}
        same, changed = tree.unchanged() if fresh else (True, set())
        fresh = [f for f in fresh if same and not changed.intersection(f[2])]
        store.save(scanner, SCHEMA, fresh, touched, tree.new_skeletons)
    except (sqlite3.Error, OSError) as exc:
        if wrong:
            return {u: deps for u, deps, _ in scan(units)}
        note('dependency cache not written (%s)' % exc)
    finally:
        store.db.close()
    note('dependency lists: %d cached, %d scanned, %d scanned again as a check; lookup %.1fs, scan %.1fs'
         % (len(units) - len(misses), len(misses), len(audit), found - started, time.time() - found))
    return result
