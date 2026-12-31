#!/usr/bin/env python3
"""Lint a change's TU closure (or the full tree) on BASE and HEAD; fail on any new warning site.

    lint_closure.py BASE [HEAD] --port PORT [--plan] [--cap N]
    lint_closure.py BASE [HEAD] --port PORT --full --base-census DIR [--save-census DIR]

Closure mode: the TUs whose diagnostics a change can move are
  1. changed registered TUs (and registered TUs that #include a changed .c fragment);
  2. TUs that include, transitively, a changed header;
  3. TUs that reference (call, install, take the address of) a function whose
     declaration or definition text changed in any changed file.
Rule 2 is capped: a header whose include closure exceeds --cap TUs contributes only
the includers that reference an identifier its changed lines declare (function,
field, typedef, macro).  Capping is printed; --full covers what a cap leaves out.

The registered TUs are lint_build.units(): ledger and decoded rows, partition-only SLUS owners and overlay copies
(config/overlays/modules.json sources no row compiles).  A changed .c/.inc under src/ that no registered TU is or
includes cannot be linted: it is an ERROR (the gate fails, also with --plan and on an empty closure).

Both sides compile the same closure with lint_build's flags; BASE source comes from
`git archive BASE -- src include`.  HEAD is the checkout at --root (working tree
included) unless a HEAD revision that differs from it is given, which is archived too.
The TU list always comes from --root's registry.

Findings group by (file, function, warning) as in lint_build.  The gate compares the
number of distinct warning sites per group (a header warning seen through one more
including TU is not a new site).  Any group with more sites on HEAD fails (exit 1),
as do compiler failures on HEAD that BASE did not have.

Full mode runs the complete lint_build census on --root and compares it with a cached
BASE census directory (lint_findings.tsv + lint_summary.json from a previous run);
--save-census copies this run's census for the next landing.  Registered TUs the BASE census did not lint (its
lint_units.tsv; a census cut before they were registered) are linted on BASE's sources and added to the BASE
side: new coverage, not new sites.  Failed compiler jobs BASE also had do not stop the census from being saved.

Accepted sites (tools/lint/accepted_warning_sites.tsv): a change that adopts a stricter contract on purpose
(the typed Psy-Q SDK prototypes in include/sdk) records the warning groups it raises, one row per (class, file,
function) with the site count it accepts.  The file is a ratchet, not a mute:
  * Against BASE's copy a change may only lower or drop rows.  A row it adds, or a count it raises, fails the
    closure unless the file carries the stamp `--write-accepted` writes for this BASE (the sha256 of BASE's copy
    of the file, `none` when BASE has none).  Adding rows therefore takes a deliberate --write-accepted run whose
    diff a review sees; the stamp expires at the next landing, whose BASE copy is different.
  * A stamped added or raised row honours only rising sites whose every HEAD message is `passing argument N of
    'f' from incompatible pointer type` with f declared in include/sdk: the group is accepted only when its sites
    of any other message (assignment, initialization, return, a non-SDK callee) do not outnumber BASE's, so the
    honoured rise is at most its SDK sites.  Only the classes in ACCEPTABLE_CLASSES can be accepted.
  * Rows BASE already has, or that a change lowers, are the record of an earlier landing and honour nothing;
    later landings compare against a census that already has those sites.  A BASE row re-keyed to a renamed
    function (config/names.tsv records both names at one address; the file is the same, git records it
    renamed, or BASE no longer has the row's file; same class, count not higher) is that record under its new
    key: not added, honours nothing.
  * The same holds for a routine that keeps its name while its file is joined with others (joined_functions): its
    BASE row follows it.  Its BASE sites follow it too, so they are not new, as long as no message stands at more
    sites than on BASE (follow_joined).  The deleted files are linted on BASE for these routines alone.
  * One BASE row answers one HEAD row at most: when two ask for it, neither has it.
Hand-written rows (HAND_CLASSES, -Wreturn-type only): a routine whose original sets no result on one path has no spelling
in C without this warning.  Such a row is written by hand, with its reason in a sixth column (`callees` stays empty),
and stamped by a --write-accepted run, which never makes one itself.  It is honoured only when all of this holds:
  * the row accepts one site, and the group's only site says `control reaches end of non-void function` (a bare
    `return;` in a value routine is a slip, not a missing result);
  * the row has a reason;
  * the routine's own text says it: a `BUG:` comment between its first line and the site;
  * no C reads the result: each mention of the routine in src and include, comments apart, is a declaration, its definition
    or a call that stands as a statement of its own.  A mention in a #define, an address taken, a call inside an
    expression or behind `return` refuses the row.  Callers without C cannot be seen here: the reason names them.
--write-accepted writes (with the stamp) the rising groups that meet the SDK rule, drops rows this change wrote
earlier whose group no longer rises, and keeps BASE's rows.  Per-site messages come from lint_build's
`site_messages` column; a BASE census written before that column bounds BASE's other-message sites by its site
count less its SDK message kinds (a note says so).

m64-only pointer/integer casts: a rising group of -Wpointer-to-int-cast or -Wint-to-pointer-cast whose every
site was seen only in the m64 mode (the group's modes are exactly m64) is printed as reported but does not fail the
closure.  The native port builds -m32 only and refuses other widths, and there a pointer and an int are both 32 bits,
so the conversion is lossless.  The rule is narrow: such a group with any m32 site still fails, and every other
warning class (int-conversion included) is gated as before, in either mode.

After the warning gate, decl_agreement checks every declaration of each function whose
declaration or definition changed (block-scope externs and other headers included)
against the HEAD definition and fails on a newly disagreeing one; GCC's census cannot
see a stale local prototype whose call keeps the warning it already had.
--no-decl-check skips it.
"""
from __future__ import annotations

import argparse
import collections
from concurrent.futures import ThreadPoolExecutor
import csv
import hashlib
import io
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import time

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(HERE.parent))
import lint_build  # noqa: E402

INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*([<"])([^>"\n]+)[>"]', re.M)
IDENT = re.compile(r'[A-Za-z_]\w*')
COMMENT_OR_STRING = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
SOURCE_SUFFIXES = ('.c', '.h', '.inc')
STOP = frozenset('''
auto break case char const continue default do double else enum extern float for goto if inline
int long register restrict return short signed sizeof static struct switch typedef union unsigned
void volatile while __inline __inline__ __attribute__ __asm__ asm define include ifdef ifndef endif
undef elif pragma defined NULL s8 u8 s16 u16 s32 u32 s64 u64 f32 f64 bool true false
'''.split())
# The words of STOP that can stand before a declared name.
TYPE_WORDS = frozenset('''
char const double extern float inline int long register short signed static unsigned void volatile __inline __inline__
s8 u8 s16 u16 s32 u32 s64 u64 f32 f64 bool
'''.split())
DEFAULT_CAP = 300
ACCEPTED = 'tools/lint/accepted_warning_sites.tsv'
LAYOUT = 'ledger/layout.jsonl'
NAMES = 'config/names.tsv'
ACCEPTED_HEADER = 'warning\tfile\tfunction\tsites\tcallees'
ACCEPTABLE_CLASSES = frozenset({'-Wincompatible-pointer-types'})
# Classes accepted only by a hand-written row with a reason (column 6); see the docstring for the conditions.
HAND_CLASSES = frozenset({'-Wreturn-type'})
NO_RESULT = 'control reaches end of non-void function'
# Classes whose groups seen only at -m64 are reported, not failed: lossless on the -m32 port (see the docstring).
M64_ONLY_CLASSES = frozenset({'-Wpointer-to-int-cast', '-Wint-to-pointer-cast'})
CALLEE = re.compile(r"argument \d+ of .([A-Za-z_]\w*).")
SDK_PASSING = re.compile(r"^passing argument \d+ of '([A-Za-z_]\w*)' from incompatible pointer type$")
SDK_PROTOTYPE = re.compile(r'\b([A-Za-z_]\w*)\s*\([^;{}]*\)\s*;')
STAMP = '# BASE copy sha256: '
STAMP_LINE = re.compile(r'^# BASE copy sha256: ([0-9a-f]{64}|none)\b', re.M)


# ---------------------------------------------------------------- text helpers

def strip_comments(text):
    """Blank comments and string/char literals, keeping newlines (line numbers survive)."""
    def blank(match):
        s = match.group(0)
        if s.startswith(('"', "'")):
            return s[0] + s[-1] if len(s) > 1 else s
        return '\n' * s.count('\n') or ' '
    return COMMENT_OR_STRING.sub(blank, text)


def logical_lines(text):
    """Join backslash continuations."""
    return text.replace('\\\n', ' ').splitlines()


def top_level_statements(text):
    """Yield (statement text, terminator) for brace depth 0, ignoring preprocessor lines.

    A function definition yields its header with terminator '{'; struct bodies are
    skipped as a whole so `} Name;` yields the trailing declarator."""
    lines = [l for l in logical_lines(text) if not l.lstrip().startswith('#')]
    body = '\n'.join(lines)
    depth, start = 0, 0
    for i, ch in enumerate(body):
        if ch == '{':
            if depth == 0:
                yield body[start:i], '{'
            depth += 1
            start = i + 1
        elif ch == '}':
            depth = max(0, depth - 1)
            start = i + 1
        elif ch == ';' and depth == 0:
            yield body[start:i], ';'
            start = i + 1


FUNCTION_DECL = re.compile(r'^(?P<head>[\w\s\*]*?)\b(?P<name>[A-Za-z_]\w*)\s*\((?P<params>.*)\)\s*'
                           r'(?:__attribute__\s*\(\(.*\)\))?\s*$', re.S)


def function_signatures(text):
    """{name: {normalized declaration}} for top-level function prototypes and definitions."""
    result = collections.defaultdict(set)
    for chunk, _ in top_level_statements(strip_comments(text)):
        flat = ' '.join(chunk.split())
        if not flat or flat.startswith('typedef') or '=' in flat:
            continue
        match = FUNCTION_DECL.match(flat)
        if not match or match['name'] in STOP:
            continue
        head = match['head'].split()
        if not head:                    # a bare call or macro use, not a declaration
            continue
        head = [w for w in head if w not in ('extern', 'static', 'inline', '__inline', '__inline__')]
        params = re.sub(r'\s*([,*()])\s*', r'\1', match['params']).strip()
        result[match['name']].add(' '.join(head) + ' ' + match['name'] + '(' + params + ')')
    return dict(result)


def changed_signatures(old_text, new_text):
    """Function names whose declaration set differs between two versions of one file."""
    old = function_signatures(old_text or '')
    new = function_signatures(new_text or '')
    return {name for name in old.keys() | new.keys() if old.get(name) != new.get(name)}


DECLARATOR = re.compile(r'\b([A-Za-z_]\w*)\s*(?:\[[^\]]*\]\s*)*(?=[;=,:])')
DEFINE = re.compile(r'^\s*#\s*define\s+([A-Za-z_]\w*)')


def declared_identifiers(line):
    """Identifiers a changed header line declares: macro, function, field, typedef or variable."""
    line = strip_comments(line)
    match = DEFINE.match(line)
    if match:
        return {match[1]}
    if line.lstrip().startswith('#'):
        return set()
    function = re.search(r'\b([A-Za-z_]\w*)\s*\(', line)
    if function and function[1] not in STOP and not re.search(r'\(\s*\*', line):
        return {function[1]}
    pointer = re.search(r'\(\s*\*\s*(?:const\s+)?([A-Za-z_]\w*)\s*\)', line)  # function pointer slot
    if pointer:
        return {pointer[1]}
    return {name for name in DECLARATOR.findall(line) if name not in STOP}


# ---------------------------------------------------------------- tree scanning

class Tree:
    """One pass over src/ and include/: include edges and the wanted identifiers each file uses."""

    def __init__(self, root, wanted=frozenset()):
        self.root = Path(root)
        self.files = {}
        for top in ('src', 'include'):
            base = self.root / top
            if base.is_dir():
                for path in base.rglob('*'):
                    if path.suffix in SOURCE_SUFFIXES and path.is_file():
                        self.files[path.relative_to(self.root).as_posix()] = path
        self.includes = {}
        self.uses = collections.defaultdict(set)         # identifier -> files using it
        self.macro_uses = collections.defaultdict(set)   # identifier -> headers using it in a body
        wanted = frozenset(wanted)
        for rel, path in self.files.items():
            text = path.read_text(errors='replace')
            self.includes[rel] = self._resolve(rel, INCLUDE.findall(text))
            if not wanted:
                continue
            clean = strip_comments(text)
            for name in set(IDENT.findall(clean)) & wanted:
                self.uses[name].add(rel)
            if rel.endswith('.h'):
                for name in self._header_bodies(clean) & wanted:
                    self.macro_uses[name].add(rel)

    def _resolve(self, rel, found):
        resolved = []
        here = os.path.dirname(rel)
        for kind, name in found:
            candidates = ([os.path.normpath(os.path.join(here, name))] if kind == '"' else [])
            candidates.append(os.path.normpath(os.path.join('include', name)))
            for candidate in candidates:
                if candidate in self.files:
                    resolved.append(candidate)
                    break
        return resolved

    @staticmethod
    def _header_bodies(clean):
        """Identifiers a header uses (not merely declares): #define bodies and inline function bodies."""
        names = set()
        for line in logical_lines(clean):
            match = DEFINE.match(line)
            if match:
                names |= set(IDENT.findall(line[match.end():]))
        depth, head_start, inside = 0, 0, False
        for i, ch in enumerate(clean):
            if ch == '{':
                if depth == 0:
                    head = clean[head_start:i]
                    inside = '(' in head and not re.search(r'\b(struct|union|enum)\b', head) and '=' not in head
                    body_start = i
                depth += 1
            elif ch == '}':
                depth = max(0, depth - 1)
                if depth == 0:
                    if inside:
                        names |= set(IDENT.findall(clean[body_start:i]))
                    head_start = i + 1
            elif ch in ';' and depth == 0:
                head_start = i + 1
        return names

    def includers(self, seeds):
        """Files that include any seed, transitively (seeds excluded unless re-reached)."""
        reverse = collections.defaultdict(set)
        for src, targets in self.includes.items():
            for target in targets:
                reverse[target].add(src)
        seen, todo = set(), list(seeds)
        while todo:
            for parent in reverse.get(todo.pop(), ()):
                if parent not in seen:
                    seen.add(parent)
                    todo.append(parent)
        return seen


# ---------------------------------------------------------------- git helpers

def git(root, *args, check=True):
    result = subprocess.run(['git', *args], cwd=root, capture_output=True, text=True)
    if check and result.returncode:
        raise ValueError(f"git {' '.join(args)}: {result.stderr.strip()}")
    return result.stdout


def show(root, rev, path):
    """File text at rev (None: working tree); None when absent."""
    if rev is None:
        p = Path(root) / path
        return p.read_text(errors='replace') if p.is_file() else None
    result = subprocess.run(['git', 'show', f'{rev}:{path}'], cwd=root, capture_output=True)
    return result.stdout.decode(errors='replace') if result.returncode == 0 else None


def changes(root, base, head):
    """[(status, old path, new path)] under src/ and include/ (renames detected)."""
    args = ['diff', '--name-status', '-M', base] + ([head] if head else []) + ['--', 'src', 'include']
    rows = []
    for line in git(root, *args).splitlines():
        parts = line.split('\t')
        status = parts[0][0]
        if status == 'R':
            rows.append(('R', parts[1], parts[2]))
        elif status == 'D':
            rows.append(('D', parts[1], None))
        elif status == 'A':
            rows.append(('A', None, parts[1]))
        else:
            rows.append((status, parts[1], parts[1]))
    if head is None:
        for path in git(root, 'ls-files', '--others', '--exclude-standard', '--', 'src', 'include').splitlines():
            rows.append(('A', None, path))
    return pair_recorded_renames(root, base, head, rows)


DEFINED = re.compile(r'^[A-Za-z_][\w \t\*]*?\b([A-Za-z_]\w*)\s*\([^;{}]*\)\s*\{', re.M)


def defined_functions(text):
    """Names of the functions a C text defines at file scope (comments removed; a definition header may span
    lines up to its opening brace)."""
    text = re.sub(r'/\*.*?\*/', ' ', text or '', flags=re.S)
    return {m.group(1) for m in DEFINED.finditer(text)} - {'if', 'while', 'for', 'switch', 'return', 'sizeof'}


def may_define(text, function):
    """Whether a C text may define the function: its name, a parameter list and then a body or a word (old style
    parameters, an attribute), on one line or over several; or a definition that returns a function pointer.  Loose on
    purpose, unlike defined_functions: it looks for a competitor, and a false hit only means that nothing is followed."""
    text = re.sub(r'/\*.*?\*/|//[^\n]*', ' ', text or '', flags=re.S)
    for hit in re.finditer(r'(\(\s*\*\s*)?\b%s\s*\(' % re.escape(function), text):
        depth, end = 1, hit.end()
        while depth and end < len(text):
            depth += {'(': 1, ')': -1}.get(text[end], 0)
            end += 1
        if depth or re.match(r'\s*\)\s*\(' if hit.group(1) else r'\s*[{\w]', text[end:]):
            return True
    return False


def pair_recorded_renames(root, base, head, rows):
    """Rows with deleted + added .c files paired as renames when git's similarity misses them: a small file
    whose function an R6 rename gave a new name can change too much for -M.  A deleted BASE file and an added
    HEAD file pair when config/names.tsv records one of the deleted file's functions and one of the added
    file's functions, under different names, at one address (recorded_renames), and the pairing is unique in
    both directions.  Unpaired rows are kept as they are."""
    deleted = [old for status, old, _ in rows if status == 'D' and old.endswith('.c')]
    added = [new for status, _, new in rows if status == 'A' and new.endswith('.c')]
    if not deleted or not added:
        return rows
    names = recorded_renames(root, base)

    def addresses(text):
        return {(name, addr) for name in defined_functions(text) for addr in names.get(name, ())}

    old_sites = {path: addresses(show(root, base, path)) for path in deleted}
    new_sites = {path: addresses(show(root, head, path)) for path in added}
    matches = {}
    for old, a in old_sites.items():
        for new, b in new_sites.items():
            if any(x[1] == y[1] and x[0] != y[0] for x in a for y in b):
                matches.setdefault(old, []).append(new)
    targets = collections.Counter(new for news in matches.values() for new in news)
    pairs = {old: news[0] for old, news in matches.items() if len(news) == 1 and targets[news[0]] == 1}
    if not pairs:
        return rows
    paired_new = set(pairs.values())
    out = []
    for status, old, new in rows:
        if status == 'D' and old in pairs:
            out.append(('R', old, pairs[old]))
        elif status == 'A' and new in paired_new:
            continue
        else:
            out.append((status, old, new))
    return out


def diff_lines(old_text, new_text):
    """Changed lines (both sides) between two texts."""
    import difflib
    old, new = (old_text or '').splitlines(), (new_text or '').splitlines()
    out = []
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, old, new, autojunk=False).get_opcodes():
        if tag != 'equal':
            out += old[i1:i2] + new[j1:j2]
    return out


def materialize(root, rev, dest):
    """Extract sources and the routing inputs needed to render this revision's partitions."""
    if dest.exists():
        shutil.rmtree(dest)
    dest.mkdir(parents=True)
    routing = ('config/slus_modules.json', 'config/slus_partitions.json', 'config/names.tsv',
               'ledger/rows.jsonl', 'ledger/layout.jsonl', 'ledger/layout_inline.jsonl', 'ledger/tu_layout.jsonl')
    present = git(root, 'ls-tree', '--name-only', rev, '--', *routing).splitlines()
    data = subprocess.run(['git', 'archive', '--format=tar', rev, '--', 'src', 'include', *present],
                          cwd=root, capture_output=True, check=True).stdout
    with tarfile.open(fileobj=io.BytesIO(data)) as archive:
        archive.extractall(dest, filter='data') if hasattr(tarfile, 'data_filter') else archive.extractall(dest)
    (dest / '.ignore').write_text('*\n')
    return dest


# ---------------------------------------------------------------- closure

def compute_closure(root, base, head, registered, cap=DEFAULT_CAP, head_tree=None):
    """Plan dict: changed TUs, header includers (capped), callers, total, notes, renames."""
    head_tree = Path(head_tree or root)
    rows = changes(root, base, head)
    renames = {new: old for status, old, new in rows if status == 'R'}
    changed_new = [new for _, _, new in rows if new]
    texts = []
    for status, old, new in rows:
        texts.append(((old or new), show(root, base, old) if old else None,
                      show(root, head, new) if new else None))
    functions = set()
    declared = set()     # names whose declarations of any scope changed (block scope too): checked, not a closure input
    header_ids = {}
    import decl_agreement
    for path, old_text, new_text in texts:
        functions |= changed_signatures(old_text, new_text)
        before, after = decl_agreement.declaration_shapes(old_text), decl_agreement.declaration_shapes(new_text)
        declared |= {shape[0] for shape in (before - after) + (after - before)}
        if path.endswith('.h'):
            ids = set()
            for line in diff_lines(old_text, new_text):
                ids |= declared_identifiers(line)
            header_ids[path] = ids
    functions -= STOP
    wanted = functions | set().union(*header_ids.values()) if header_ids else set(functions)
    tree = Tree(head_tree, wanted)
    reg = set(registered)
    notes, errors = [], []

    changed_tus = {p for p in changed_new if p in reg}
    fragments = [p for p in changed_new if p.endswith(('.c', '.inc')) and p not in reg]
    for fragment in fragments:
        owners = tree.includers([fragment]) & reg
        changed_tus |= owners
        if not owners:
            # game source the lint cannot see: an error under src/ (the change goes unlinted), a note elsewhere
            (errors if fragment.startswith('src/') else notes).append(
                f'{fragment}: changed source that no registered TU compiles')

    header_tus, capped, header_sizes = set(), [], {}
    headers = [p for p in changed_new if p.endswith('.h')]
    for _, old, new in rows:
        if old and old.endswith('.h') and not new:
            headers.append(old)       # deleted header: its old includers changed anyway
    for header in headers:
        reach = tree.includers([header]) & reg
        header_sizes[header] = len(reach)
        if len(reach) > cap:
            ids = header_ids.get(renames.get(header, header), set()) | header_ids.get(header, set())
            users = set().union(*(tree.uses.get(i, set()) for i in ids)) if ids else set()
            kept = reach & users
            capped.append(dict(header=header, includers=len(reach), kept=len(kept),
                               identifiers=sorted(ids)))
            reach = kept
        header_tus |= reach

    caller_tus = set()
    macro_skipped = []
    for name in sorted(functions):
        caller_tus |= tree.uses.get(name, set()) & reg
        for header in tree.macro_uses.get(name, ()):
            reach = tree.includers([header]) & reg
            if len(reach) > cap:
                macro_skipped.append(f'{name} via {header} ({len(reach)} TUs)')
            else:
                caller_tus |= reach
    if macro_skipped:
        notes.append('macro/inline header users over the cap, not linted: ' + '; '.join(macro_skipped))
    # Generated includes do not appear in the canonical include graph.
    changed_tus.update(lint_build.partition_consumers(head_tree, changed_tus | header_tus | caller_tus))
    total = changed_tus | header_tus | caller_tus
    return dict(changed=sorted(changed_tus), header=sorted(header_tus - changed_tus),
                callers=sorted(caller_tus - changed_tus - header_tus), closure=sorted(total),
                functions=sorted(functions), declaration_names=sorted((declared - functions) - STOP),
                capped=capped, header_sizes=header_sizes, notes=notes, errors=errors,
                renames=renames, changed_files=len(rows))


# ---------------------------------------------------------------- linting

def lint_tree(tree_root, tus, port, cc='gcc', jobs=2, unlisted=None):
    """Compile tus under tree_root with lint_build's flags; (findings, failures).  Untagged warnings are
    findings of their own class; `unlisted` (a dict, when given) receives the report-only count of
    tagged warnings outside lint_build.WARNINGS."""
    tree_root, port = Path(tree_root).resolve(), Path(port).resolve()
    version = subprocess.check_output([cc, '--version'], text=True).splitlines()[0]
    flags = lint_build.native_flags(port, tree_root, version)
    environment = dict(os.environ, LC_ALL='C')
    tasks = [(s, m, p) for s in tus for m in lint_build.MODES for p in lint_build.PHASES]

    def compile_one(task):
        source, mode, phase = task
        command = ['nice', '-n', '10', cc, '-' + mode, *flags]
        command += ['-fsyntax-only'] if phase == 'syntax' else ['-S', '-o', os.devnull]
        result = subprocess.run([*command, inputs.get(source, source)], cwd=tree_root, env=environment,
                                capture_output=True, text=True)
        return task, result.returncode, result.stderr

    diagnostics, failures = [], []
    with tempfile.TemporaryDirectory() as tmp, ThreadPoolExecutor(max_workers=max(1, min(jobs, 4))) as pool:
        inputs = lint_build.partition_inputs(tree_root, tus, Path(tmp))
        for (source, mode, phase), code, log in pool.map(compile_one, tasks):
            rows = lint_build.parse_diagnostics(log, tree_root, port, source, mode, phase)
            diagnostics.extend(rows)
            if code:
                first = next((r['file'] + ':' + str(r['line']) + ': ' + r['message']
                              for r in rows if r['severity'] != 'warning'), '(no diagnostic)')
                failures.append(dict(tu=source, mode=mode, phase=phase, first_error=first))
    if unlisted is not None:
        unlisted.update(lint_build.unlisted_classes(diagnostics))
    return lint_build.group_findings(diagnostics), failures


def read_census(directory):
    """Findings from a lint_build output directory (lint_findings.tsv)."""
    with (Path(directory) / 'lint_findings.tsv').open(newline='') as stream:
        rows = list(csv.DictReader(stream, delimiter='\t'))
    for row in rows:
        row['count'] = int(row['count'])
    return rows


def ledger_records(root, rev, path):
    """The JSON records of a line ledger at a revision (None: the working tree)."""
    return [json.loads(line) for line in (show(root, rev, path) or '').splitlines() if line.strip().startswith('{')]


def row_symbols(root, rev, wanted):
    """{row id: {func_<address>}} for the wanted rows at a revision: the symbols under which config/names.tsv can name
    the routine of a row.  They come from the id, from ledger/rows.jsonl and from the row's member entry in
    config/overlays/modules.json (its address behind a data prefix that the row holds)."""
    out = {row: {row.rsplit('/', 1)[-1]} for row in wanted}
    for record in ledger_records(root, rev, 'ledger/rows.jsonl'):
        if record.get('id') in out:
            out[record['id']] |= {record[k] for k in ('func', 'true_name') if record.get(k)}
    for module in json.loads(show(root, rev, 'config/overlays/modules.json') or '{}').get('modules', ()):
        for member in module.get('members', ()):
            if member.get('id') in out:
                if member.get('function'):
                    out[member['id']].add(member['function'])
                if isinstance(member.get('vma'), int):
                    out[member['id']].add('func_%08X' % (member['vma'] + member.get('body_offset', 0)))
    return out


def symbol_names(root, rev):
    """{symbol: {name}} from config/names.tsv at a revision; many banks share one address, so many names can."""
    out = collections.defaultdict(set)
    for line in (show(root, rev, NAMES) or '').splitlines():
        cols = line.split('\t')
        if len(cols) >= 3 and cols[0].startswith('0x'):
            out[cols[1]].add(cols[2])
    return out


def joined_functions(root, base, head=None, rows=None):
    """{(HEAD file, function): BASE file} for routines whose file this change joined with others.  Git pairs one old
    file with one new one at most, so the other parts of a join show as deleted files.

    It is the ledger row of the routine that is followed, never a pair of files.  The row had the deleted file as
    its source on BASE and has the HEAD file now (ledger/layout.jsonl).  On BASE and now, exactly one of the names
    that config/names.tsv has for the row's symbols is defined in the row's file, and it is the same name.  The
    symbols of a row (row_symbols) are taken from both sides: where its bytes are loaded does not change with a
    revision, but often only the module entry that comes with the join says it.  A row takes a name through such an
    address only if no other row of its BASE file has that name by what BASE itself records.

    No other BASE file that went into the HEAD file may define that name (may_define): not one that a row left for
    it, not the one that git records as renamed to it, not its own BASE text, and not a deleted file whose rows do not
    say where it went.  A routine that two HEAD files claim is followed to neither.

    A one-to-one move that git shows as a deleted and an added file, because the text changed too much, is followed by
    the same rule."""
    try:
        rows = changes(root, base, head) if rows is None else rows
    except (OSError, subprocess.CalledProcessError):
        return {}
    deleted = {old for status, old, _ in rows if status == 'D' and old.endswith('.c')}
    if not deleted:
        return {}
    was = {r['id']: r.get('path') for r in ledger_records(root, base, LAYOUT) if r.get('id')}
    now = {r['id']: r.get('path') for r in ledger_records(root, head, LAYOUT) if r.get('id')}
    moved = {row: (old, now[row]) for row, old in was.items()
             if old in deleted and now.get(row) and now[row] not in deleted}
    if not moved:
        return {}
    texts = {}

    def defined(path, rev):
        if (path, rev) not in texts:
            texts[path, rev] = defined_functions(show(root, rev, path))
        return texts[path, rev]

    sources = collections.defaultdict(set)
    for row, old in was.items():
        if old and now.get(row):
            sources[now[row]].add(old)
    for status, old, new in rows:
        if status == 'R':
            sources[new].add(old)
    lost = deleted - {old for row, old in was.items() if now.get(row)}
    recorded = row_symbols(root, base, [row for row, old in was.items() if old in deleted])
    symbols = {row: recorded[row] | found for row, found in row_symbols(root, head, moved).items()}
    names = {rev: symbol_names(root, rev) for rev in (base, head)}

    def called(found, rev):
        return set().union(*({symbol} | names[rev].get(symbol, set()) for symbol in found))

    owners = collections.defaultdict(set)
    for row, found in recorded.items():
        for name in called(found, base):
            owners[was[row], name].add(row)

    def name_of(row, path, rev):
        found = called(symbols[row], rev) & defined(path, rev)
        return next(iter(found)) if len(found) == 1 else None

    claims = collections.defaultdict(set)
    for row, (old, new) in moved.items():
        function = name_of(row, old, base)
        if function is None or function != name_of(row, new, head):
            continue
        if owners[old, function] and row not in owners[old, function]:
            continue
        if any(may_define(show(root, base, path), function) for path in (sources[new] | lost | {new}) - {old}):
            continue
        claims[old, function].add(new)
    return {(next(iter(news)), function): old for (old, function), news in claims.items() if len(news) == 1}


def message_sites(finding):
    """Counter {message: sites that carry it} of a finding group; None when the group cannot say."""
    if finding.get('site_messages'):
        return collections.Counter(m for messages in json.loads(finding['site_messages']).values() for m in set(messages))
    kinds = [m for m in (finding.get('messages') or '').split(' | ') if m]
    sites = len([s for s in (finding.get('sites') or '').split(';') if s])
    return collections.Counter({kinds[0]: sites}) if len(kinds) == 1 else None


def follow_joined(base_findings, head_findings, joined, extra=()):
    """BASE findings with the groups of the followed routines (joined_functions) under their HEAD file.  A group moves only
    beside a HEAD group of its key that has no message at more sites than BASE; otherwise it stays, and the HEAD
    sites count as new.  `extra` are the findings of BASE files that were linted for these routines alone: whatever
    they say of a header or of another routine is left out."""
    if not joined:
        return base_findings
    said = {(f['file'], f['function'], f['warning']): f for f in head_findings}
    target = {(old, function): new for (new, function), old in joined.items()}
    out = []
    for number, row in enumerate([*base_findings, *extra]):
        new = target.get((row['file'], row['function']))
        group = said.get((new, row['function'], row['warning'])) if new else None
        if group is not None:
            before, after = message_sites(row), message_sites(group)
            if before is not None and after is not None and not after - before:
                out.append(dict(row, file=new))
                continue
        if number < len(base_findings):
            out.append(row)
    return out


def group_sites(findings, renames=None):
    """{(file, function, warning): (sites, count, row)} with BASE paths mapped to HEAD names."""
    back = {old: new for new, old in (renames or {}).items()}
    result = {}
    for row in findings:
        file = back.get(row['file'], row['file'])
        sites = len([s for s in row['sites'].split(';') if s]) if row.get('sites') else 0
        result[(file, row['function'], row['warning'])] = (sites, int(row['count']), row)
    return result


def increases(base_findings, head_findings, renames=None):
    """Groups whose distinct-site count rose (new groups included), sorted."""
    base = group_sites(base_findings, renames)
    head = group_sites(head_findings)
    out = []
    for key, (sites, count, row) in sorted(head.items()):
        was_sites, was_count = base.get(key, (0, 0, None))[:2]
        if sites > was_sites:
            base_row = base.get(key, (0, 0, None))[2]
            out.append(dict(file=key[0], function=key[1], warning=key[2], base_sites=was_sites,
                            head_sites=sites, base_count=was_count, head_count=count,
                            sites=row['sites'], messages=row['messages'],
                            site_messages=row.get('site_messages'), modes=row.get('modes', ''),
                            base_messages=base_row.get('messages') if base_row else None,
                            base_site_messages=base_row.get('site_messages') if base_row else None))
    return out


def m64_only(row):
    """A rising group the -m32 port cannot see: a pointer/integer cast class with every site in m64 only."""
    modes = {m for m in (row.get('modes') or '').split(',') if m}
    return row['warning'] in M64_ONLY_CLASSES and modes == {'m64'}


def format_increase(row):
    return (f"{row['warning']} {row['file']} {row['function']}: sites {row['base_sites']} -> "
            f"{row['head_sites']} (observations {row['base_count']} -> {row['head_count']})\n"
            f"    at {row['sites']}\n    {row['messages'][:400]}")


# ---------------------------------------------------------------- main

def print_plan(plan, out=None):
    out = out or sys.stdout
    print(f"changed files {plan['changed_files']}; closure {len(plan['closure'])} TUs = "
          f"changed {len(plan['changed'])} + header includers {len(plan['header'])} + "
          f"callers/installers {len(plan['callers'])}", file=out)
    if plan['functions']:
        shown = ', '.join(plan['functions'][:12]) + (' ...' if len(plan['functions']) > 12 else '')
        print(f"changed function declarations {len(plan['functions'])}: {shown}", file=out)
    if plan['header_sizes']:
        largest = sorted(plan['header_sizes'].items(), key=lambda kv: -kv[1])[:5]
        print(f"changed headers {len(plan['header_sizes'])}; largest include closures: "
              + ', '.join(f'{h} {n}' for h, n in largest), file=out)
    for cap in plan['capped']:
        print(f"capped {cap['header']}: {cap['includers']} including TUs -> {cap['kept']} that reference "
              f"its changed identifiers ({', '.join(cap['identifiers'][:8]) or 'none'}); "
              f"run --full for the rest", file=out)
    for note in plan['notes']:
        print('note: ' + note, file=out)
    for error in plan.get('errors', ()):
        print('ERROR: ' + error, file=out)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('base', help='base revision (the tree being landed onto)')
    parser.add_argument('head', nargs='?', help='head revision (default: the --root working tree)')
    parser.add_argument('--root', type=Path, default=HERE.parents[1])
    parser.add_argument('--port', type=Path, required=True, help='private port directory containing tools/build.py and include/')
    parser.add_argument('--out', type=Path, help='keep outputs here (default: a temporary directory, removed afterwards)')
    parser.add_argument('--cc', default='gcc')
    parser.add_argument('--jobs', type=int, default=int(os.environ.get('JOBS', '2')))
    parser.add_argument('--cap', type=int, default=DEFAULT_CAP, help='header closure size above which only identifier-referencing includers are kept')
    parser.add_argument('--plan', action='store_true', help='print the closure and exit')
    parser.add_argument('--list', action='store_true', help='with --plan, list the closure TUs')
    parser.add_argument('--full', action='store_true', help='full census on HEAD against --base-census')
    parser.add_argument('--base-census', type=Path, help='lint_build output directory of the BASE full census')
    parser.add_argument('--no-decl-check', action='store_true', help='skip the declaration agreement check')
    parser.add_argument('--fail-void', action='store_true',
                        help='fail on void_pointer_stale declarations (reported only by default)')
    parser.add_argument('--write-accepted', action='store_true',
                        help=f'record the rising groups of {sorted(ACCEPTABLE_CLASSES)} in {ACCEPTED} and accept them')
    parser.add_argument('--save-census', type=Path, help='with --full, copy this census here for the next landing')
    args = parser.parse_args(argv)
    if args.out is not None:
        return run(args, parser)
    with tempfile.TemporaryDirectory(prefix='lint_closure.') as temporary:
        args.out = Path(temporary)
        return run(args, parser)


def run(args, parser):
    root, out = args.root.resolve(), args.out.resolve()
    started = time.time()
    try:
        git(root, 'rev-parse', '--verify', args.base + '^{commit}')
        head = args.head
        if head:
            git(root, 'rev-parse', '--verify', head + '^{commit}')
            same = git(root, 'rev-parse', head).strip() == git(root, 'rev-parse', 'HEAD').strip()
            dirty = git(root, 'status', '--porcelain', '--', 'src', 'include').strip()
            if same and not dirty:
                head = None          # the checkout already is HEAD
        if args.full and not args.base_census:
            raise ValueError('--full needs --base-census DIR (a previous lint_build census of BASE)')
        if args.full and head:
            raise ValueError('--full lints the --root checkout; check out HEAD there instead of naming it')
        registered = lint_build.units(root)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.error(str(error))
    out.mkdir(parents=True, exist_ok=True)
    (out / '.ignore').write_text('*\n')
    if args.full:
        return run_full(args, root, out, started, registered)
    head_tree = materialize(root, head, out / 'head_tree') if head else root

    plan = compute_closure(root, args.base, head, registered, args.cap, head_tree)
    print_plan(plan)
    print(f'closure computed in {time.time() - started:.1f}s')
    unlinted = plan.get('errors', [])
    if args.plan:
        if args.list:
            for tu in plan['closure']:
                print(tu)
        return 1 if unlinted else 0
    if not plan['closure']:
        print('closure empty: nothing to lint')
        refused = accepted_rows(root, args.base)[1]
        for line in refused:
            print('ACCEPTED ROW REFUSED ' + line)
        if unlinted:
            print(f'lint closure FAIL: {len(unlinted)} changed sources under src/ that no registered TU compiles')
        code = 1 if refused or unlinted else 0
        return code if args.no_decl_check else code | decl_check(
            args, root, head_tree, plan['functions'] + plan.get('declaration_names', []), plan['renames'])
    base_tree = materialize(root, args.base, out / 'base_tree')
    head_tus = [tu for tu in plan['closure'] if (head_tree / tu).is_file()]
    joined = joined_functions(root, args.base, head)
    base_tus = sorted({plan['renames'].get(tu, tu) for tu in plan['closure']})
    base_tus = [tu for tu in base_tus if (base_tree / tu).is_file()]
    t = time.time()
    base_findings, base_failures = lint_tree(base_tree, base_tus, args.port, args.cc, args.jobs)
    print(f'BASE: {len(base_tus)} TUs linted in {time.time() - t:.1f}s, {len(base_findings)} finding groups, '
          f'{len(base_failures)} failed jobs')
    parts = sorted(set(joined.values()) - set(base_tus))
    extra = lint_tree(base_tree, parts, args.port, args.cc, args.jobs)[0] if parts else []
    if parts:
        print(f'BASE: {len(parts)} parts of joined files linted for the {len(joined)} routines that keep their name')
    t = time.time()
    unlisted = {}
    head_findings, head_failures = lint_tree(head_tree, head_tus, args.port, args.cc, args.jobs, unlisted)
    print(f'HEAD: {len(head_tus)} TUs linted in {time.time() - t:.1f}s, {len(head_findings)} finding groups, '
          f'{len(head_failures)} failed jobs')
    print(lint_build.format_unlisted(unlisted))
    base_findings = follow_joined(base_findings, head_findings, joined, extra)
    write_json(out / 'closure_result.json', dict(plan=plan, base_findings=base_findings,
               head_findings=head_findings, base_failures=base_failures, head_failures=head_failures))
    code = report(base_findings, head_findings, base_failures, head_failures, plan['renames'], started,
                  recorded_renames(root, args.base), diff_line_map(root, args.base, plan['renames']) if not head else None,
                  accepted=accepted_rows(root, args.base),
                  write_root=root if args.write_accepted else None, base=args.base,
                  sdk=sdk_functions(head_tree), unlinted=unlinted,
                  reasons=read_reasons(show(root, None, ACCEPTED)), tree=head_tree)
    if not args.no_decl_check:
        code |= decl_check(args, root, head_tree, plan['functions'] + plan.get('declaration_names', []),
                           plan['renames'], base_tree)
    return code


def decl_check(args, root, head_tree, names, renames, base_tree=None):
    import decl_agreement
    return decl_agreement.check_change(root, args.base, head_tree, names, renames, base_tree=base_tree,
                                       fail_void=getattr(args, 'fail_void', False), fail_knr=True)


def write_json(path, data):
    path.write_text(json.dumps(data, indent=1) + '\n')


def rename_hints(base_findings, head_findings, rising, renames=None):
    """{(file, function, warning): old function(s)} for new groups that look like a renamed function:
    a BASE group in the same file and class, with the same site count, whose function has no
    group of that class on HEAD (a string for one candidate, a sorted list when several functions of
    one file vanished with that class and count).  Hints only; the gate still fails."""
    base = group_sites(base_findings, renames)
    head = group_sites(head_findings)
    vanished = collections.defaultdict(list)
    for (file, function, warning), (sites, _, _) in base.items():
        if (file, function, warning) not in head:
            vanished[(file, warning, sites)].append(function)
    hints = {}
    for row in rising:
        if row['base_sites'] == 0:
            old = vanished.get((row['file'], row['warning'], row['head_sites']))
            if old:
                hints[(row['file'], row['function'], row['warning'])] = old[0] if len(old) == 1 else sorted(old)
    return hints


def recorded_renames(root, base=None):
    """{name: {address}} from config/names.tsv: a function renamed at its address keeps one row per name.

    With base, BASE's rows are read too, so a name whose row a rename replaced (both functions at an address
    renamed) still records its address."""
    out = collections.defaultdict(set)
    texts = []
    path = Path(root) / 'config/names.tsv'
    if path.is_file():
        texts.append(path.read_text(errors='replace'))
    if base:
        texts.append(git(root, 'show', f'{base}:config/names.tsv', check=False))
    for text in texts:
        for line in text.splitlines():
            cols = line.split('\t')
            if len(cols) >= 3 and cols[0].startswith('0x'):
                out[cols[2]].add(cols[0].lower())
    return out


def diff_line_map(root, base, renames=None):
    """line_map(path, base_line) -> HEAD line of an unchanged BASE line, or None when the line was edited, from
    `git diff -U0 BASE` of the working tree (edits above a function shift its lines without changing them).
    `path` is the HEAD path; a file renamed since BASE (renames: {HEAD path: BASE path}) is diffed against its
    BASE path with rename detection."""
    cache = {}
    renames = renames or {}

    def hunks(path):
        if path not in cache:
            paths = [renames[path], path] if renames.get(path, path) != path else [path]
            out = git(root, 'diff', '-U0', '-M', '--no-ext-diff', base, '--', *paths, check=False)
            cache[path] = [tuple(int(n) if n else 1 for n in m.groups())
                           for m in re.finditer(r'^@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@', out, re.M)]
        return cache[path]

    def line_map(path, line, inplace=False):
        shift = 0
        for old_start, old_len, new_start, new_len in hunks(path):
            # git names the line before the change for an empty side (pure insertion or deletion)
            old_first = old_start if old_len else old_start + 1
            new_first = new_start if new_len else new_start + 1
            if line < old_first:
                break
            if line < old_first + old_len:
                # an edited line is None, unless the hunk replaces lines one for one (inplace): a callee renamed
                # on the line rewrites it where it stands
                return line + new_first - old_first if inplace and old_len == new_len else None
            shift = (new_first + new_len) - (old_first + old_len)
        return line + shift
    line_map.inplace = lambda path, line: line_map(path, line, True)
    return line_map


def mapped_sites(sites, line_map):
    out = []
    for site in (sites or '').split(';'):
        if site:
            path, line, col = site.rsplit(':', 2)
            head = line_map(path, int(line))
            if head is None:
                return None
            out.append(f'{path}:{head}:{col}')
    return ';'.join(out)


def same_after_renames(base_message, head_message, names):
    """Two message texts of a group say the same when their messages pair off one to one and the two of a pair
    differ only in quoted identifiers that config/names.tsv records at one address (a callee renamed between BASE
    and HEAD).  The census sorts a group's messages, so new names can stand in another order: order is ignored."""
    quoted = re.compile(r"'([A-Za-z_]\w*)'")

    def same(a, b):
        return quoted.sub("''", a) == quoted.sub("''", b) and all(
            x == y or (names.get(x, set()) & names.get(y, set()))
            for x, y in zip(quoted.findall(a), quoted.findall(b)))

    left = (head_message or '').split(' | ')
    for message in (base_message or '').split(' | '):
        # the message itself first, so a kept name never takes the partner of a renamed one
        partner = message if message in left else next((m for m in left if same(message, m)), None)
        if partner is None:
            return False
        left.remove(partner)
    return not left


def proven_rename(base_findings, row, old, names, line_map=None, renames=None):
    """A hinted rename is the same warning site, not a new one, when the BASE group under the old name lists
    the same sites and config/names.tsv records both names at one address (an R6 rename). With line_map the BASE
    sites are first carried to their HEAD lines through unchanged lines, so an edit above the function that only
    shifts it does not make its sites new.  Columns are not compared: a rename of a callee on the warning's line
    (a shorter or longer name before the argument) moves only the column.  A file renamed since BASE (renames: {HEAD path: BASE path}) is
    compared under its HEAD path, as the closure compares renamed files."""
    if not names or not (names.get(old, set()) & names.get(row['function'], set())):
        return False
    base_file = (renames or {}).get(row['file'], row['file'])
    for b in base_findings:
        if b['file'] == base_file and b['function'] == old and b['warning'] == row['warning']:
            sites = ';'.join(row['file'] + site[len(base_file):] if site.startswith(base_file + ':') else site
                             for site in (b.get('sites') or '').split(';') if site)
            if sites == row['sites'] or site_lines(sites) == site_lines(row['sites']):
                return True
            mapped = mapped_sites(sites, line_map) if line_map else None
            if mapped is not None and (mapped == row['sites'] or site_lines(mapped) == site_lines(row['sites'])):
                return True
            # the rename also rewrote the warning's own line (a renamed callee): carry the sites through lines
            # edited in place, and then require the same count and the same messages after the callee renames
            inplace = getattr(line_map, 'inplace', None)
            mapped = mapped_sites(sites, inplace) if inplace else None
            return (mapped is not None and site_lines(mapped) == site_lines(row['sites'])
                    and str(b.get('count')) == str(row.get('head_count'))
                    and same_after_renames(b.get('messages'), row.get('messages'), names))
    return False


def site_lines(sites):
    """Sites without their columns: renaming a callee on a warning's line moves the warning's column only."""
    return ';'.join(site.rsplit(':', 1)[0] for site in (sites or '').split(';') if site)


def read_accepted(text):
    """{(file, function, warning): accepted sites} from an accepted_warning_sites.tsv text (None: no file)."""
    rows = {}
    for line in (text or '').splitlines():
        cols = line.split('\t')
        if not line.strip() or line.startswith('#') or cols[0] == 'warning' or len(cols) < 4:
            continue
        rows[(cols[1], cols[2], cols[0])] = int(cols[3])
    return rows


def read_reasons(text):
    """{(file, function, warning): reason} from the sixth column of an accepted_warning_sites.tsv text."""
    rows = {}
    for line in (text or '').splitlines():
        cols = line.split('\t')
        if not line.startswith('#') and cols[0] != 'warning' and len(cols) > 5 and cols[5].strip():
            rows[(cols[1], cols[2], cols[0])] = cols[5].strip()
    return rows


def result_reads(tree, name):
    """["path:line why"] for each mention of a routine under src and include of the tree that is not a declaration, its
    definition or a call that stands as a statement of its own."""
    word = re.compile(r'(?<![A-Za-z0-9_])' + re.escape(name) + r'(?![A-Za-z0-9_])')
    out = []
    for top in ('src', 'include'):
        for path in sorted((Path(tree) / top).rglob('*')):
            if path.suffix not in ('.c', '.h', '.inc') or not path.is_file():
                continue
            text = path.read_text(errors='replace')
            if name not in text:
                continue
            text = strip_comments(text)
            for match in word.finditer(text):
                why = result_read(text, match.start(), match.end())
                if why:
                    out.append(f"{path.relative_to(tree)}:{text.count(chr(10), 0, match.start()) + 1} {why}")
    return out


def result_read(text, start, end):
    """Why the mention text[start:end] may read the routine's result, or None."""
    line = start
    while True:                                     # the first line of a continued preprocessor line
        line = text.rfind('\n', 0, line) + 1
        if not text[:line].endswith('\\\n'):
            break
        line -= 1
    if text[line:].lstrip(' \t').startswith('#'):
        return 'named in a preprocessor line'
    close = matching_paren(text, end)
    if close is None:
        return 'named without a call'
    before = text[:start].rstrip()
    word = re.search(r'[A-Za-z_]\w*$', before)
    if word and word.group(0) not in STOP - TYPE_WORDS:
        return None                                 # `type name(`: a declaration or the definition
    if not text[close + 1:].lstrip().startswith(';'):
        return 'called inside an expression'
    if not before or before[-1] in ';{}' or word and word.group(0) in ('else', 'do'):
        return None
    if before[-1] == ':':
        label = re.search(r'[;{}]([^;{}]*):$', before)
        if label and re.fullmatch(r'\s*(case\b[^?]*|[A-Za-z_]\w*\s*)', label.group(1)):
            return None
    if before[-1] == ')':
        opened = opening_paren(before, len(before) - 1)
        if opened is not None:
            if re.search(r'(?<![A-Za-z0-9_])(if|while|for|switch)\s*$', before[:opened]):
                return None
            if before[opened + 1:-1].strip() == 'void':
                return result_read(text[:opened] + text[start:], opened, opened + end - start)
    return 'called where its result may be read'


def matching_paren(text, at):
    """Index of the ')' that closes the '(' at the first non-blank place from `at`, or None."""
    at += len(text[at:]) - len(text[at:].lstrip())
    if text[at:at + 1] != '(':
        return None
    depth = 0
    for i in range(at, len(text)):
        depth += (text[i] == '(') - (text[i] == ')')
        if depth == 0:
            return i
    return None


def opening_paren(text, at):
    """Index of the '(' that the ')' at `at` closes, or None."""
    depth = 0
    for i in range(at, -1, -1):
        depth += (text[i] == ')') - (text[i] == '(')
        if depth == 0:
            return i
    return None


def honour_missing_result(row, reason, tree):
    """None when a hand-written -Wreturn-type row may stand for the rising group, else the reason it may not."""
    if not reason:
        return 'the row gives no reason (column 6)'
    if tree is None:
        return 'no tree to read'
    messages = [m for m in (row.get('messages') or '').split(' | ') if m.strip()]
    if messages != [NO_RESULT]:
        return f'a message other than `{NO_RESULT}`'
    sites = [site for site in (row.get('sites') or '').split(';') if site]
    if len(sites) != 1 or row['head_sites'] != 1:
        return 'more than one site'
    path, line = sites[0].split(':')[:2]
    source = Path(tree) / path
    if path != row['file'] or not source.is_file():
        return f'the site {sites[0]} is not in the row\'s file'
    text = source.read_text(errors='replace')
    lines, clean = text.splitlines()[:int(line)], strip_comments(text).splitlines()[:int(line)]
    head = re.compile(r'^[A-Za-z_].*(?<![A-Za-z0-9_])' + re.escape(row['function']) + r'\s*\(')
    starts = [i for i, l in enumerate(clean) if head.match(l)]
    if not starts or 'BUG:' not in '\n'.join(lines[starts[-1]:]):
        return 'the routine does not say so: no `BUG:` comment before the site'
    reads = result_reads(tree, row['function'])
    if reads:
        return 'a result may be read: ' + '; '.join(reads[:3])
    return None


def sdk_functions(tree):
    """Names of the functions include/sdk/*.h declares in the given tree."""
    names = set()
    for header in sorted((Path(tree) / 'include/sdk').glob('*.h')):
        text = '\n'.join(l for l in strip_comments(header.read_text(errors='replace')).splitlines()
                         if not l.lstrip().startswith('#'))
        names.update(m.group(1) for m in SDK_PROTOTYPE.finditer(text))
    return names - STOP


def is_sdk_message(message, sdk):
    match = SDK_PASSING.match(message.strip())
    return bool(match) and match.group(1) in sdk


def other_sites(sites, messages, site_messages, sdk):
    """(number of a group's sites with a message other than an SDK passing-argument one, exact).  Without
    per-site messages (a census written before lint_build's site_messages column) the count is bounded by the
    site count less the group's SDK message kinds: exact when every kind is SDK (0) or none is."""
    if not sites:
        return 0, True
    if site_messages:
        per_site = json.loads(site_messages)
        return sum(1 for msgs in per_site.values() if not msgs or not all(is_sdk_message(m, sdk) for m in msgs)), True
    kinds = [m for m in (messages or '').split(' | ') if m.strip()]
    sdk_kinds = sum(1 for m in kinds if is_sdk_message(m, sdk))
    if sdk_kinds == len(kinds):
        return 0, True
    return max(sites - sdk_kinds, 1), sdk_kinds == 0


def stamp_of(text):
    """sha256 of an accepted-file text (`none` for an absent file), the --write-accepted stamp value."""
    return 'none' if text is None else hashlib.sha256(text.encode()).hexdigest()


def carried_rows(head, before, names, renames, stale_files=frozenset(), joined=None):
    """{HEAD key: BASE key} for HEAD rows that re-key a BASE row after an R6 rename: the BASE row's key is gone
    from HEAD, the warning class is the same, the file is the same or git records it renamed (renames: {HEAD
    path: BASE path}) or the BASE row names a file BASE no longer has (stale_files: a rename that landed before
    BASE left the row behind), config/names.tsv records both function names at one address (names:
    recorded_renames) and the HEAD count is not higher; or the function keeps its name and only its file is
    renamed (git records the HEAD file renamed from the BASE row's file: the file took a renamed neighbour's
    name) or joined with others into the HEAD file (joined: joined_functions).  Exactly one BASE row must match;
    such a row is the BASE record under its new key, so it is neither added nor raised and honours nothing.  A
    BASE row that two HEAD rows ask for answers neither."""
    out = {}
    asked = collections.Counter()
    gone = [k for k in before if k not in head]
    for key, sites in head.items():
        if key in before:
            continue
        file, function, warning = key
        base_file = (renames or {}).get(file, file)
        match = [b for b in gone if b[2] == warning and sites <= before[b]
                 and (((b[0] == base_file or b[0] in stale_files) and b[1] != function
                       and (names.get(b[1], set()) & names.get(function, set())))
                      or (b[1] == function and base_file != file and b[0] == base_file)
                      or (b[1] == function and (joined or {}).get((file, function)) == b[0]))]
        asked.update(match)
        if len(match) == 1:
            out[key] = match[0]
    return {key: old for key, old in out.items() if asked[old] == 1}


def stale_accepted_files(root, base, rows):
    """Files named by accepted rows that the BASE tree does not have."""
    files = sorted({k[0] for k in rows})
    if not files:
        return frozenset()
    listed = subprocess.run(['git', 'ls-tree', '--name-only', base, '--', *files], cwd=root,
                            capture_output=True, text=True)
    if listed.returncode != 0:
        return frozenset()
    return frozenset(files) - set(listed.stdout.split('\n'))


def accepted_renames(root, base):
    """{HEAD path: BASE path} for src/include files git records renamed since BASE (the working tree)."""
    try:
        return {new: old for status, old, new in changes(root, base, None) if status == 'R'}
    except (OSError, subprocess.CalledProcessError):
        return {}


def accepted_rows(root, base, names=None, renames=None):
    """(honoured, refused) for the --root accepted file against BASE's copy.  Rows added or raised against BASE
    are honoured only when the file carries the --write-accepted stamp of BASE's copy and their class is
    acceptable; otherwise each is refused (the closure fails).  Lowered, dropped and unchanged rows honour
    nothing, nor does a BASE row carried to a renamed function's key (carried_rows)."""
    head_text = show(root, None, ACCEPTED)
    base_text = show(root, base, ACCEPTED)
    head, before = read_accepted(head_text), read_accepted(base_text)
    grown = {k: v for k, v in head.items() if before.get(k) is None or v > before[k]}
    if any(k not in before for k in grown) and base_text is not None:
        carried = carried_rows(head, before, recorded_renames(root, base) if names is None else names,
                               accepted_renames(root, base) if renames is None else renames,
                               stale_accepted_files(root, base, before), joined_functions(root, base))
        grown = {k: v for k, v in grown.items() if k not in carried}
    stamp = STAMP_LINE.search(head_text or '')
    stamped = bool(stamp) and stamp.group(1) == stamp_of(base_text)
    honoured, refused, reasons = {}, [], read_reasons(head_text)
    for key, limit in sorted(grown.items()):
        was = before.get(key)
        what = f"{key[2]} {key[0]} {key[1]}: {'added' if was is None else f'raised {was} ->'} {limit}"
        if key[2] not in ACCEPTABLE_CLASSES | HAND_CLASSES:
            refused.append(what + ' (class cannot be accepted)')
        elif key[2] in HAND_CLASSES and (limit != 1 or key not in reasons):
            refused.append(what + ' (a hand-written row accepts one site and gives its reason in column 6)')
        elif not stamped:
            refused.append(what + ' (no --write-accepted stamp for this BASE: a change may only lower or drop rows)')
        else:
            honoured[key] = limit
    return honoured, refused


def honour_row(row, sdk, reasons, tree):
    """None when the accepted row of a rising group may be honoured, else the reason it may not."""
    if row['warning'] in HAND_CLASSES:
        return honour_missing_result(row, reasons.get((row['file'], row['function'], row['warning'])), tree)
    return honour_sdk_only(row, sdk)


def honour_sdk_only(row, sdk):
    """None when a rising group's growth is SDK passing-argument sites only, else the reason it is not."""
    head_other, _ = other_sites(row['head_sites'], row.get('messages'), row.get('site_messages'), sdk)
    base_other, exact = other_sites(row['base_sites'], row.get('base_messages'), row.get('base_site_messages'), sdk)
    if head_other > base_other:
        return (f"{head_other} site(s) with assignment/initialization/return or non-SDK callee messages "
                f"(BASE {base_other}{'' if exact else ', bounded'})")
    return None


def write_accepted(root, rising, base=None, sdk=frozenset(), tree=None):
    """Record the rising groups of acceptable classes whose growth is SDK passing-argument sites only in the
    --root accepted file, stamped for BASE's copy; rows this change wrote earlier whose group no longer rises are
    dropped and BASE's rows are kept.  A rising group of HAND_CLASSES is recorded only when its hand-written row is
    there and holds.  Returns the recorded groups (honoured in this run)."""
    path = Path(root) / ACCEPTED
    reasons = read_reasons(path.read_text() if path.is_file() else None)
    base_text = show(root, base, ACCEPTED) if base else None
    before = read_accepted(base_text)
    current = read_accepted(path.read_text() if path.is_file() else None)
    rows, added = {}, {}
    carried = carried_rows(current, before, recorded_renames(root, base), accepted_renames(root, base),
                           stale_accepted_files(root, base, before), joined_functions(root, base)) if base else {}
    for key, sites in current.items():
        if key in before or key in carried:
            rows[key] = sites
    for row in rising:
        key = (row['file'], row['function'], row['warning'])
        if row['warning'] in HAND_CLASSES:
            if current.get(key) != 1:
                continue
        elif row['warning'] not in ACCEPTABLE_CLASSES:
            continue
        why = honour_row(row, sdk, reasons, tree)
        if why:
            if row['warning'] in HAND_CLASSES:
                print(f"hand-written row not kept {row['warning']} {row['file']} {row['function']}: {why}")
            continue
        callees = ','.join(sorted(set(CALLEE.findall(row.get('messages') or ''))))
        rows[key] = (row['head_sites'], callees)
        added[key] = row['head_sites']
    callee_cols = {}
    for line in (path.read_text().splitlines() if path.is_file() else []):
        cols = line.split('\t')
        if len(cols) >= 4 and not line.startswith('#') and cols[0] != 'warning':
            callee_cols[(cols[1], cols[2], cols[0])] = cols[4] if len(cols) > 4 else ''
    body = []
    for key, value in rows.items():
        sites, callees = value if isinstance(value, tuple) else (value, callee_cols.get(key, ''))
        body.append('\t'.join([key[2], key[0], key[1], str(sites), callees] + ([reasons[key]] if key in reasons else [])))
    header = ['# Warning groups accepted once by the landing that wrote them (tools/lint/lint_closure.py).',
              STAMP + stamp_of(base_text) + ' (written by --write-accepted; rows added or raised against any other '
              'BASE fail the closure)',
              ACCEPTED_HEADER]
    path.write_text('\n'.join(header + sorted(body, key=lambda l: l.split('\t')[1:3] + [l.split('\t')[0]])) + '\n')
    print(f'wrote {len(added)} accepted group(s) to {ACCEPTED}')
    return added


def report(base_findings, head_findings, base_failures, head_failures, renames, started, names=None,
           line_map=None, accepted=None, write_root=None, base=None, sdk=frozenset(), unlinted=(), reasons=None,
           tree=None):
    """Print the gate and return its exit code.  `accepted` is accepted_rows()'s (honoured, refused) pair (a
    bare dict is taken as honoured rows); refused rows fail.  `unlinted` (changed sources under src/ that no
    registered TU compiles) fail too.  `reasons` (read_reasons) and `tree` (the HEAD sources) are what a hand-written row
    is judged by."""
    honoured, refused = accepted if isinstance(accepted, tuple) else (accepted or {}, [])
    rising = increases(base_findings, head_findings, renames)
    hints = rename_hints(base_findings, head_findings, rising, renames)
    kept = []
    for row in rising:
        hint = hints.get((row['file'], row['function'], row['warning']))
        candidates = [hint] if isinstance(hint, str) else (hint or [])
        proven = [old for old in candidates if proven_rename(base_findings, row, old, names, line_map, renames)]
        if len(proven) == 1:
            print(f"renamed {row['warning']} {row['file']} {proven[0]} -> {row['function']}: the same "
                  f"{row['head_sites']} site(s), both names at one address in config/names.tsv (not new)")
        else:
            kept.append(row)
    rising = kept
    reported = [r for r in rising if m64_only(r)]
    for row in reported:
        print('REPORTED (m64 only, lossless on the -m32 port; not failing) ' + format_increase(row))
    rising = [r for r in rising if not m64_only(r)]
    if any(r.get('base_sites') and not r.get('base_site_messages') for r in rising):
        print('note: the BASE census has no per-site messages; BASE sites of other messages are bounded by the '
              'site count less the SDK message kinds')
    if write_root is not None:
        honoured, refused = write_accepted(write_root, rising, base, sdk, tree), []
    for line in refused:
        print('ACCEPTED ROW REFUSED ' + line)
    if honoured:
        kept = []
        for row in rising:
            limit = honoured.get((row['file'], row['function'], row['warning']))
            why = honour_row(row, sdk, reasons or {}, tree) if limit is not None else None
            if limit is not None and row['head_sites'] <= limit and why is None:
                print(f"accepted {row['warning']} {row['file']} {row['function']}: sites {row['base_sites']} -> "
                      f"{row['head_sites']} (recorded in {ACCEPTED} by this change)")
            else:
                if why:
                    print(f"not accepted {row['warning']} {row['file']} {row['function']}: {why}")
                kept.append(row)
        print(f'accepted groups: {len(rising) - len(kept)} of {len(rising)} rising')
        rising = kept
    back = {old: new for new, old in (renames or {}).items()}
    base_failed = {(back.get(f['tu'], f['tu']), f['mode'], f['phase']) for f in base_failures}
    new_failures = [f for f in head_failures if (f['tu'], f['mode'], f['phase']) not in base_failed]
    for row in rising:
        print('NEW ' + format_increase(row))
        old = hints.get((row['file'], row['function'], row['warning']))
        if old:
            print(f'    hint: possibly {" or ".join(old) if isinstance(old, list) else old} renamed '
                  '(same file, class and site count gone from BASE)')
    for failure in new_failures:
        print(f"NEW COMPILE FAILURE {failure['tu']} -{failure['mode']} {failure['phase']}: {failure['first_error']}")
    by_class = collections.Counter(r['warning'] for r in rising)
    summary = ', '.join(f'{w} +{n}' for w, n in sorted(by_class.items())) or 'none'
    for line in unlinted:
        print('ERROR: ' + line)
    status = 'FAIL' if rising or new_failures or refused or unlinted else 'PASS'
    print(f'lint closure {status}: {len(rising)} groups with new sites ({summary}), '
          f'{len(new_failures)} new compile failures, {len(refused)} refused accepted rows'
          + (f', {len(reported)} m64-only cast groups reported' if reported else '')
          + (f', {len(unlinted)} changed sources under src/ that no registered TU compiles' if unlinted else '')
          + f'; {time.time() - started:.1f}s total')
    return 1 if status == 'FAIL' else 0


def unlinted_sources(root, rows, registered):
    """Changed .c/.inc sources under src/ (rows: changes()) that no registered TU is or includes."""
    reg = set(registered)
    fragments = [new for _, _, new in rows
                 if new and new.startswith('src/') and new.endswith(('.c', '.inc')) and new not in reg]
    if not fragments:
        return []
    tree = Tree(root)
    return [f'{f}: changed source that no registered TU compiles' for f in fragments if not tree.includers([f]) & reg]


def extend_base_census(root, base, out, base_dir, registered, renames, port, cc='gcc', jobs=2):
    """(TUs, findings, failures) of the registered TUs the BASE census did not lint (its lint_units.tsv), linted
    now on BASE's sources (their BASE path when renamed).  A census cut before a TU was registered (a module copy
    the lint did not enumerate) gains that TU's BASE warnings, so the first census that covers it does not report
    them as new sites; a TU BASE does not have is not linted (its sites stay new)."""
    listed = Path(base_dir) / 'lint_units.tsv'
    if not listed.is_file():
        return [], [], []
    with listed.open(newline='') as stream:
        known = {row['tu'] for row in csv.DictReader(stream, delimiter='\t')}
    missing = sorted({(renames or {}).get(tu, tu) for tu in registered} - known)
    if not missing:
        return [], [], []
    present = [tu for tu in missing if show(root, base, tu) is not None]
    if not present:
        return [], [], []
    tree = materialize(root, base, Path(out) / 'base_tree')
    findings, failures = lint_tree(tree, present, port, cc, jobs)
    return present, findings, failures


def merge_findings(rows, extra):
    """Census rows plus lint_tree rows, one row per (file, function, warning): sites and messages united."""
    merged = {(r['file'], r['function'], r['warning']): dict(r) for r in rows}
    for row in extra:
        key = (row['file'], row['function'], row['warning'])
        if key not in merged:
            merged[key] = dict(row)
            continue
        have = merged[key]
        have['sites'] = ';'.join(sorted({s for s in (have.get('sites') or '').split(';') + row['sites'].split(';') if s}))
        have['messages'] = ' | '.join(sorted({m for m in (have.get('messages') or '').split(' | ')
                                              + row['messages'].split(' | ') if m}))
        if have.get('site_messages'):     # a census without per-site messages stays without (bounded counts)
            site_messages = json.loads(have['site_messages'])
            for site, messages in json.loads(row.get('site_messages') or '{}').items():
                site_messages[site] = sorted(set(site_messages.get(site, [])) | set(messages))
            have['site_messages'] = json.dumps(dict(sorted(site_messages.items())), separators=(',', ':'))
        have['count'] = int(have['count']) + int(row['count'])
    return [merged[k] for k in sorted(merged)]


def run_full(args, root, out, started, registered=()):
    base_dir = args.base_census.resolve()
    base_summary = json.loads((base_dir / 'lint_summary.json').read_text())
    if base_summary.get('limited'):
        print('--base-census is a partial (--only) census; it cannot gate a full run', file=sys.stderr)
        return 2
    census = out / 'full'
    code = lint_build.main(['--root', str(root), '--port', str(args.port), '--out', str(census),
                            '--cc', args.cc, '--jobs', str(args.jobs)])
    summary = json.loads((census / 'lint_summary.json').read_text())
    for key in ('schema_version', 'compiler', 'modes', 'phases', 'flags'):
        if base_summary.get(key) != summary.get(key):
            print(f'base census {key} differs from this run; re-census BASE before comparing', file=sys.stderr)
            return 2
    head_findings = read_census(census)
    if 'untagged_findings' not in base_summary:
        # A census written before untagged warnings were grouped cannot say which untagged sites BASE had.
        print('note: the BASE census has no untagged groups; HEAD untagged groups are not compared (re-census BASE)')
        head_findings = lint_build.listed(head_findings)
    print(lint_build.format_unlisted(summary.get('unlisted_by_class', {})))
    if base_summary.get('units') != summary.get('units'):
        print(f"note: TU count {base_summary.get('units')} -> {summary.get('units')}")
    base_failures = list(csv.DictReader((base_dir / 'lint_compile_failures.tsv').open(), delimiter='\t')) \
        if (base_dir / 'lint_compile_failures.tsv').is_file() else []
    head_failures = list(csv.DictReader((census / 'lint_compile_failures.tsv').open(), delimiter='\t'))
    rows = changes(root, args.base, None)
    renames = {new: old for status, old, new in rows if status == 'R'}
    base_findings = read_census(base_dir)
    linted, extra_findings, extra_failures = extend_base_census(root, args.base, out, base_dir, registered, renames,
                                                                args.port, args.cc, args.jobs)
    if linted:
        print(f'note: the BASE census did not lint {len(linted)} TU(s) registered here; linted on BASE now '
              f'({len(extra_findings)} finding groups, {len(extra_failures)} failed jobs): new coverage, not new sites')
        base_findings = merge_findings(base_findings, extra_findings)
        base_failures = base_failures + extra_failures
    base_findings = follow_joined(base_findings, head_findings, joined_functions(root, args.base, None, rows))
    unlinted = unlinted_sources(root, rows, registered)
    result = report(base_findings, head_findings, base_failures, head_failures,
                    renames, started, recorded_renames(root, args.base), diff_line_map(root, args.base, renames),
                    accepted=accepted_rows(root, args.base), write_root=root if args.write_accepted else None,
                    base=args.base, sdk=sdk_functions(root), unlinted=unlinted,
                    reasons=read_reasons(show(root, None, ACCEPTED)), tree=root)
    if not args.no_decl_check:
        import decl_agreement
        names = decl_agreement.changed_function_names(root, args.base, None)
        result |= decl_agreement.check_change(root, args.base, root, names, renames,
                                                 fail_void=args.fail_void, fail_knr=True)
    # lint_build exits 1 on any failed compiler job; failures BASE already had (report found none new) do not
    # stop the census from being saved for the next landing
    if args.save_census and result == 0 and (code == 0 or head_failures):
        args.save_census.mkdir(parents=True, exist_ok=True)
        for name in ('lint_findings.tsv', 'lint_summary.json', 'lint_compile_failures.tsv', 'lint_units.tsv'):
            shutil.copy2(census / name, args.save_census / name)
        print(f'census saved to {args.save_census}')
    return result


if __name__ == '__main__':
    sys.exit(main())
