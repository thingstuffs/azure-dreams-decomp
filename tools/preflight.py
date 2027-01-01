#!/usr/bin/env python3
"""One preflight for a tree before it is proven, reviewed or landed: cheapest checks first, stop at the first failure.

    python3 tools/preflight.py --base BASE [--root DIR] [--accept-rises TSV] [--allow-ledger PATH ...]
                               [--build auto|require|skip] [--extra-gates JSON] [--receipt FILE] [--keep-going]
                               [--only NAMES] [--skip NAMES] [--list]

Lanes, the integration tree and the landing run the same command on a tree (BASE is the commit the tree's changes
are measured against: a lane root's first commit, or the master commit a candidate is built on). Order:

1. preconditions: a git checkout with BASE an ancestor of HEAD, no change or untracked file in the landing paths,
   no build/build.mk that names an input the tree no longer has (make would stop with "No rule to make target");
2. regeneration: every step the landing runs that rewrites tracked files (row registry, module graph, inline layout
   extents, source indexes, link graph capture) and the ledger refresh check must leave the tree unchanged. A step
   that changes a file fails here, names the file, and the file is restored: a generated file edited by hand is
   overwritten by the landing, so a check that passed on the hand edit proves nothing;
3. cheap gates: readability debt (refusals must be exactly rows of --accept-rises), unions, prototypes, bridge rows,
   ledger integrity, row database, source layout, declaration agreement (and, report-only, the coverage of standing
   disagreements by floor rows or --covered-disagreements rows), the public pages, evidence values, retail text, public
   ledgers, the landing's own debt counter and privacy scrub, new ledger files, the publish scan of changed files
   against BASE's versions, lane-local tokens in added lines, then --extra-gates (commands kept outside the tree);
4. unit tests: the landing's default modules plus the tests of every changed tool;
5. with a current build (build/check.json matching the tree): the physical census check and the ownership report.
   --build auto skips this step when there is no current build and the receipt says so; --build require fails.

--regenerate runs only the preconditions and the regeneration steps and keeps what they rewrite (exit 3 when a
file changed): the lane or integration tree reviews and commits that, then runs the preflight again.

Each step prints one line (PASS, FAIL or SKIP, seconds, reason). The receipt (JSON, default
build/preflight/receipt.json) names the tree by `content_id`: sha256 over the git blob ids of the landing paths
(LANDING_OUTPUTS left out, so a receipt survives the landing's own rewrite of them), plus HEAD and its tree id.
Result PASS only when every step ran (no --only/--skip; build steps may be skipped) and passed; PARTIAL when a
selection ran and passed (exit 0, but no receipt for a landing); INCOMPLETE when a step lacked an input; FAIL.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import time

# The paths a landing may change (tools/build/land_make.py); a scratch root that tracks only these and a full
# checkout of the same tree get the same content id.
LANDING_PATHS = ('src', 'include', 'config', 'ledger', 'link', 'docs', 'tools', 'Makefile', 'README.md',
                 'STATUS.md', 'CONTRIBUTING.md', '.gitignore', '.git-blame-ignore-revs')
# Rewritten by the landing itself after its build (accounting) or written by the lander (the debt baseline for the
# accepted rises): a receipt's content id leaves them out.
LANDING_OUTPUTS_RE = re.compile(r'^(STATUS\.md|ledger/levels\.jsonl|src/[^/]+/INDEX\.md|tools/lint/debt_baseline\.json)$')
# Longer than this the check of the pages counts as not run. It has about 5 s of work, but it reads thousands of files:
# on a machine whose disk other jobs keep busy the same check took 104 s, and a limit of 60 s stopped it.
DOCS_SECONDS = 600
# The landing's default unit modules (tools/build/land_make.py) run whenever a tool changes.
LANDING_TESTS = ('tools.tests.test_mkbuild', 'tools.tests.test_land_make', 'tools.tests.test_make_negative',
                 'tools.tests.test_compile_inputs', 'tools.build.tests.test_object_cache',
                 'tools.tests.test_recipe_cache', 'tools.tests.test_configure_reads', 'tools.lint.test_closure_detect', 'tools.lint.test_closure',
                 'tools.lint.test_closure_bootstrap', 'tools.lint.test_closure_v5', 'tools.lint.test_closure_v6',
                 'tools.lint.test_closure_asm', 'tools.lint.test_debt_check', 'tools.lint.test_proto_check')
# Added-line tokens that never belong in public text (rule R12); prepublish_scan covers src/include/docs, this
# covers every changed file. The scan tools that must spell the patterns are left out.
# (spelled in pieces: the landing's privacy scrub refuses a file that holds the home prefix verbatim)
ADDED_TOKEN_RE = re.compile('/' + r'home/[a-z][\w.-]*|\bwork/[a-z0-9]+_(?:lane|wave)\b[^\s",;)]*|\brun[0-9]{2,}\b'
                            r'|\br[0-9]{3}w_[a-z]\w*|\bc2[0-9]{2}_[a-z]\w*|\bBRIEF[0-9]+\b|\bAC1[0-9]{2}\b|\bbatchAC[0-9]+')
# config/link_graph/entries.003.jsonl: a numbered part of one generated table; rows move from part to part when the table grows or shrinks.
TABLE_PART_RE = re.compile(r'\.\d{3}(?=\.jsonl$)')
TOKEN_EXEMPT = ('tools/prepublish_scan.py', 'tools/tests/test_prepublish_scan.py', 'tools/preflight.py',
                'tools/tests/test_preflight.py', 'tools/lint/ledger_public.py', 'tools/lint/test_ledger_public.py')
DEBT_REFUSAL_RE = re.compile(r'^(?P<file>[^:\s]+)(?:::(?P<scope>\S+))?: (?P<cls>\w+) (?P<after>\d+) > baseline (?P<before>\d+)$')


def scan_findings(code, out, err, what):
    """The findings of a prepublish_scan --json run: the output must be an object with a findings list, and the exit
    status 1 exactly when that list is not empty (an uncaught exception also exits 1 and prints nothing)."""
    try:
        report = json.loads(out)
    except ValueError:
        report = None
    findings = report.get('findings') if isinstance(report, dict) else None
    if code not in (0, 1) or not isinstance(findings, list):
        raise StepFailure('%s crashed or printed no report (exit %d): %s' % (what, code, last_line(err) or last_line(out)))
    if (code == 1) != bool(findings):
        raise StepFailure('%s exit %d does not agree with its %d finding(s)' % (what, code, len(findings)))
    return findings


def run(argv, root, env=None, timeout=None, stdin=None):
    """(returncode, stdout, stderr) of one command in root; stdin is text for its standard input."""
    try:
        done = subprocess.run(argv, cwd=root, capture_output=True, text=True, env=env, timeout=timeout,
                              **({} if stdin is None else {'input': stdin}))
    except subprocess.TimeoutExpired as exc:
        said = [s.decode(errors='replace') if isinstance(s, bytes) else s or '' for s in (exc.stdout, exc.stderr)]
        return 124, said[0], said[1] + '\ntimeout after %ss' % timeout
    return done.returncode, done.stdout, done.stderr


def git(root, *argv):
    code, out, err = run(['git', '-c', 'core.quotePath=false', *argv], root)     # else a name like é comes as "\303\251"
    if code:
        raise StepFailure('git %s: %s' % (' '.join(argv), (err or out).strip().splitlines()[-1:] or ['failed']))
    return out


class StepFailure(Exception):
    pass


class StepSkip(Exception):
    pass


def last_line(text):
    lines = [l for l in (text or '').splitlines() if l.strip()]
    return lines[-1].strip() if lines else ''


def first_row_problem(log_text):
    """The first problem of a failed row database check's log: the exception when it crashed, else its first output
    line that is neither an OK line nor the closing count."""
    out, _, err = log_text.partition('\n--- stderr\n')
    if 'Traceback' in err:
        return last_line(err)
    for line in out.splitlines():
        if line.strip() and not re.match(r'(decoded registry OK|row database OK|\d+ problems$)', line.strip()):
            return line.strip()
    return last_line(err) or last_line(out)


def status_paths(root, paths=LANDING_PATHS):
    """Changed and untracked files in the landing paths (porcelain v1, one entry per path)."""
    present = [p for p in paths if (Path(root)/p).exists() or p in ('src', 'include')]
    out = git(root, 'status', '--porcelain', '--untracked-files=all', '-z', '--', *present)
    entries, items = [], out.split('\0')
    i = 0
    while i < len(items):
        item = items[i]
        if not item:
            i += 1
            continue
        code, name = item[:2], item[3:]
        entries.append((code, name))
        if code[0] in 'RC':
            i += 1   # the rename's source path follows
        i += 1
    return entries


def restore(root, entries):
    """Put changed tracked files back to HEAD and delete files a step created (the tree was clean before it)."""
    tracked = [n for c, n in entries if c != '??']
    if tracked:
        run(['git', 'checkout', '-q', 'HEAD', '--', *tracked], root)
    for c, n in entries:
        if c == '??':
            p = Path(root)/n
            if p.is_dir() and not p.is_symlink():
                shutil.rmtree(p, ignore_errors=True)
            else:
                p.unlink(missing_ok=True)


def content_id(root, rev='HEAD'):
    """sha256 over `mode type blob path` of every file in the landing paths at rev, landing outputs left out."""
    out = git(root, 'ls-tree', '-r', '--full-tree', rev, '--', *LANDING_PATHS)
    lines = sorted(l for l in out.splitlines() if l and not LANDING_OUTPUTS_RE.match(l.split('\t', 1)[1]))
    return hashlib.sha256('\n'.join(lines).encode()).hexdigest()


def parse_refusals(stderr):
    """debt_check --check refusal lines -> set of (file, scope, class, before, after); scope '<file>' = file level."""
    found, other = set(), []
    for line in (stderr or '').splitlines():
        line = line.strip()
        if not line:
            continue
        m = DEBT_REFUSAL_RE.match(line)
        if m:
            found.add((m['file'], m['scope'] or '<file>', m['cls'], int(m['before']), int(m['after'])))
        else:
            other.append(line)
    return found, other


def selected_unions_module():
    """tools/lint/selected_unions.py of this tree (a new union of record pointers that a member of its record selects)."""
    import importlib.util
    spec = importlib.util.spec_from_file_location('preflight_selected_unions', Path(__file__).resolve().parent/'lint/selected_unions.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


SCAN_CLASS = 'debt-scan:'


def read_rises(path, scan=False):
    """Accepted rises TSV (file, function, class, before, after, reason) -> set of keys as parse_refusals spells them.
    Rows whose class is debt-scan:<kind> belong to the debt-scan step, not to debt_check: left out here, and with
    scan=True the only rows read, as (file, kind, before, after)."""
    keys = set()
    if not path:
        return keys
    for i, line in enumerate(Path(path).read_text().splitlines()):
        cells = line.split('\t')
        if i == 0 and cells[:1] == ['file'] or not line.strip():
            continue
        if len(cells) < 5:
            raise StepFailure('accepted rises %s line %d: need file, function, class, before, after' % (path, i+1))
        if cells[2].startswith(SCAN_CLASS) != scan:
            continue
        if scan:
            keys.add((cells[0], cells[2][len(SCAN_CLASS):], int(cells[3]), int(cells[4])))
        else:
            keys.add((cells[0], cells[1], cells[2], int(cells[3]), int(cells[4])))
    return keys


def stale_build_inputs(build_mk, root):
    """Repository paths under config/ or ledger/ that a generated build/build.mk names and the tree does not have."""
    missing = set()
    token = re.compile(r'(?<![\w./-])((?:config|ledger)/[\w./+-]+)')
    with open(build_mk, errors='replace') as stream:
        for line in stream:
            if 'config/' not in line and 'ledger/' not in line:
                continue
            for name in token.findall(line):
                name = name.rstrip(':')
                # config/generated/ names the SLUS split's own outputs (under build_slus/), not tree inputs
                if not name.startswith('config/generated/') and not (Path(root)/name).exists():
                    missing.add(name)
    return sorted(missing)


def added_tokens(diff_text, exempt=TOKEN_EXEMPT):
    """Lane-local tokens on added lines of a unified diff, net of the same tokens on removed lines: [(file, token)].
    The numbered parts of one table count as one file, named without the number."""
    added, removed, current = {}, {}, None
    for line in diff_text.splitlines():
        if line.startswith('diff --git '):
            current = TABLE_PART_RE.sub('', line.split(' b/', 1)[1]) if ' b/' in line else None
            continue
        if current is None or current in exempt or line.startswith(('+++', '---')):
            continue
        if line.startswith('+') or line.startswith('-'):
            bucket = added if line[0] == '+' else removed
            for tok in ADDED_TOKEN_RE.findall(line[1:]):
                bucket[(current, tok)] = bucket.get((current, tok), 0) + 1
    return sorted(k for k, n in added.items() if n > removed.get(k, 0))


def publish_counts(findings, files):
    """{(file, rule): count} of prepublish_scan --json findings restricted to files."""
    counts = {}
    for f in findings:
        name = f.get('path') or f.get('file')
        if name in files:
            key = (name, f.get('rule') or f.get('id') or f.get('kind'))
            counts[key] = counts.get(key, 0) + 1
    return counts


def publish_rises(head, base):
    return sorted((k, base.get(k, 0), v) for k, v in head.items() if v > base.get(k, 0))


def exact_moves_module():
    """tools/lint/exact_moves.py of this tree (the one shared definition of an exact file move)."""
    import importlib.util
    spec = importlib.util.spec_from_file_location('preflight_exact_moves', Path(__file__).resolve().parent/'lint/exact_moves.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def rekey_debt_allowances(blob, renamed):
    """BASE's debt baseline (JSON text) with each exactly moved file's allowance under its new path (renamed:
    {new path: BASE path}, the exact move set P only). Refused (StepFailure) when a destination already holds a row at
    BASE and is not itself moved away, or when the result is not BASE's baseline with exactly those keys moved: every
    part but by_file unchanged, the multiset of rows unchanged (exact_moves.check_debt_rekey)."""
    if not renamed:
        return blob
    em = exact_moves_module()
    moves = {old: new for new, old in renamed.items()}
    try:
        record, _ = em.rekey_debt_baseline(json.loads(blob), moves)
    except em.DebtRekeyError as e:
        raise StepFailure('BASE debt allowances cannot follow the file moves: %s' % e)
    return em.baseline_text(record)


def label_renames_module():
    """tools/lint/label_renames.py of this tree (a listed union follows the rename of its own member)."""
    import importlib.util
    spec = importlib.util.spec_from_file_location('preflight_label_renames', Path(__file__).resolve().parent/'lint/label_renames.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


class Preflight:
    def __init__(self, args):
        self.args = args
        self.root = Path(args.root).resolve()
        self.base = args.base
        self.steps = []
        # Logs of this run, inside the root's ignored build/ directory (the previous run's are replaced).
        self.tmp = self.root/'build/preflight/logs'
        shutil.rmtree(self.tmp, ignore_errors=True)
        self.tmp.mkdir(parents=True)
        self.env = dict(os.environ)
        self.py = sys.executable
        self._changed = None
        self.regenerated = set()

    # ---- helpers
    base_is_head = False

    def tool(self, *argv, timeout=None, env=None, stdin=None):
        return run([self.py, *argv], self.root, env=env or self.env, timeout=timeout, stdin=stdin)

    def renamed(self):
        """{new path: BASE path} of the exact moves BASE..HEAD (tools/lint/exact_moves.py: rows of the reviewed move
        table, the whole file deleted and added with the same blob); nothing else counts as a move. A row the move
        table gains that is not an exact move fails."""
        if getattr(self, '_renamed', None) is None:
            em = exact_moves_module()
            try:
                moves, refused = em.explain(self.root, self.base, 'HEAD')
                claimed = em.added_rows(self.root, self.base, 'HEAD')
            except (em.MoveTableError, RuntimeError) as e:
                raise StepFailure('move table: %s' % e)
            bad = [r for r in claimed if moves.get(r[0]) != r[1]]
            if bad:
                why = {(o, n): w for o, n, w in refused}
                raise StepFailure('%d move table row(s) of this change are not exact moves, first %s -> %s (%s)'
                                  % (len(bad), bad[0][0], bad[0][1], why.get(bad[0], 'not in P')))
            self._renamed = em.map_back(moves)
        return self._renamed

    def edited_headers(self):
        """{new path: BASE path} of the headers that this change moves AND edits, from --header-moves (old_path, new_path; no
        new path: the header went). They are no exact moves, so nothing skips them: a step that counts compares the header
        with its old file. A row that this change does not hold fails."""
        if not self.args.header_moves:
            return {}
        lines = Path(self.args.header_moves).read_text().splitlines()
        rows = [tuple(line.split('\t')) for line in lines[1:]]
        gone = {p for s, p in self.changed() if s == 'D'}
        came = {p for s, p in self.changed() if s == 'A'}
        bad = [r for r in rows if len(r) != 2 or r[0] not in gone or (r[1] and r[1] not in came)
               or not all(p.startswith('include/') and p.endswith('.h') for p in r if p)]
        moved = {r[1]: r[0] for r in rows if len(r) == 2 and r[1]}
        if lines[:1] != ['old_path\tnew_path'] or bad or len({r[0] for r in rows}) != len(rows) or len(moved) != sum(1 for r in rows if r[-1]):
            raise StepFailure('--header-moves: %d row(s) are no header that this change moves, first %s'
                              % (len(bad), ' -> '.join(bad[0]) if bad else '(the first line, or a path that stands twice)'))
        return moved

    def changed(self):
        """(status, path) of every file changed between BASE and HEAD (no renames)."""
        if self._changed is None:
            out = git(self.root, 'diff', '--name-status', '--no-renames', '-z', self.base, 'HEAD').split('\0')
            self._changed = list(zip(out[::2], out[1::2]))
        return self._changed

    def require_clean_after(self, name):
        dirty = status_paths(self.root)
        if self.args.regenerate:
            dirty = [e for e in dirty if e[1] not in self.regenerated]
        if dirty and self.args.regenerate:
            self.regenerated.update(n for _, n in dirty)
            shown = ', '.join(n for _, n in dirty[:4]) + (' and %d more' % (len(dirty)-4) if len(dirty) > 4 else '')
            return 'rewrote %s (kept: review and commit)' % shown
        if dirty:
            restore(self.root, dirty)
            shown = ', '.join(n for _, n in dirty[:4]) + (' and %d more' % (len(dirty)-4) if len(dirty) > 4 else '')
            raise StepFailure('%s is not idempotent on this tree: it rewrote %s (restored; regenerate, review and '
                              'commit the regenerated files)' % (name, shown))

    def checked(self, name, argv, ok=None, timeout=None, env=None):
        code, out, err = self.tool(*argv, timeout=timeout, env=env)
        (self.tmp/(name+'.log')).write_text(out + ('\n--- stderr\n' + err if err else ''))
        if code or (ok and not ok(out, err)):
            detail = last_line(err) or last_line(out) or 'exit %d' % code
            raise StepFailure('%s (exit %d; log %s)' % (detail[:300], code, self.tmp/(name+'.log')))
        return last_line(out) or last_line(err) or 'ok'

    # ---- 1. preconditions
    def step_git(self):
        git(self.root, 'rev-parse', '--verify', 'HEAD^{commit}')
        git(self.root, 'rev-parse', '--verify', self.base + '^{commit}')
        code, _, _ = run(['git', 'merge-base', '--is-ancestor', self.base, 'HEAD'], self.root)
        if code:
            raise StepFailure('BASE %s is not an ancestor of HEAD' % self.base)
        self.base_is_head = git(self.root, 'rev-parse', self.base + '^{commit}').strip() == git(
            self.root, 'rev-parse', 'HEAD').strip()
        return 'HEAD %s, base %s, %d changed files' % (git(self.root, 'rev-parse', '--short=10', 'HEAD').strip(),
                                                       self.base, len(self.changed()))

    def step_clean(self):
        dirty = status_paths(self.root)
        if dirty:
            raise StepFailure('tree not clean: %d changed or untracked files in the landing paths, first %s %s'
                              % (len(dirty), dirty[0][0].strip(), dirty[0][1]))
        return 'no change or untracked file in the landing paths'

    def step_build_file(self):
        mk = self.root/'build/build.mk'
        if not mk.is_file():
            return 'no build/build.mk'
        missing = stale_build_inputs(mk, self.root)
        if missing:
            raise StepFailure('stale build/build.mk names %d input(s) the tree no longer has (first %s): run '
                              '`make configure` before any other make target' % (len(missing), missing[0]))
        return 'build/build.mk names no missing config/ledger input'

    # ---- 2. regeneration must be the identity
    def restore_untouched(self):
        """Put back what a crashed step left half-written (never what an earlier regenerate step kept)."""
        dirty = [e for e in status_paths(self.root) if e[1] not in self.regenerated]
        if dirty:
            restore(self.root, dirty)

    def regen(self, name, argv, timeout=None):
        try:
            line = self.checked(name, argv, timeout=timeout)
        except BaseException:
            self.restore_untouched()
            raise
        kept = self.require_clean_after(name)
        return kept or 'unchanged (%s)' % line[:120]

    def step_registry(self):
        return self.regen('registry', ['tools/registry.py'])

    def step_module_graph(self):
        return self.regen('module-graph', ['tools/gate/overlay_module_gate.py', '--root', str(self.root), '--graph'])

    def step_layout_inline(self):
        return self.regen('layout-inline', ['tools/typing/refresh_layout_inline.py', '--root', str(self.root),
                                            '--base', self.base])

    def step_source_index(self):
        return self.regen('source-index', ['tools/gen_src_index.py'])

    def step_link_graph(self):
        out = self.tmp/'link_graph'
        shutil.rmtree(out, ignore_errors=True)
        try:
            self.checked('link-graph-capture', ['tools/link/graph.py', '--root', str(self.root), '--graph', str(out),
                                                'capture', '--keep-base-from', 'config/link_graph'])
        except BaseException:
            self.restore_untouched()
            raise
        self.require_clean_after('link graph capture')
        have = {p.relative_to(self.root/'config/link_graph').as_posix(): p
                for p in (self.root/'config/link_graph').rglob('*') if p.is_file()}
        made = {p.relative_to(out).as_posix(): p for p in out.rglob('*') if p.is_file()}
        differ = sorted(n for n in set(have) | set(made)
                        if n not in have or n not in made or have[n].read_bytes() != made[n].read_bytes())
        if differ and self.args.regenerate:
            before = self.tmp/'link_graph.before'
            shutil.move(str(self.root/'config/link_graph'), str(before))
            try:
                shutil.move(str(out), str(self.root/'config/link_graph'))
                line = self.checked('link-graph-validate', ['tools/link/graph.py', '--root', str(self.root), 'validate'])
            except BaseException:
                shutil.rmtree(self.root/'config/link_graph', ignore_errors=True)
                shutil.move(str(before), str(self.root/'config/link_graph'))
                raise
            self.regenerated.update('config/link_graph/'+n for n in differ)
            return 'recaptured %d file(s) (kept: review and commit); %s' % (len(differ), line[:60])
        if differ:
            raise StepFailure('link graph capture differs from config/link_graph in %d file(s) (first %s): '
                              'recapture with tools/link/graph.py and commit' % (len(differ), differ[0]))
        line = self.checked('link-graph-validate', ['tools/link/graph.py', '--root', str(self.root), 'validate'])
        return 'capture equals config/link_graph (%d files); %s' % (len(have), line[:80])

    def step_ledger_refresh(self):
        code, out, err = self.tool('tools/lint/ledger_refresh.py', '--root', str(self.root), '--base', self.base, '--check')
        (self.tmp/'ledger-refresh.log').write_text(out + ('\n--- stderr\n' + err if err else ''))
        self.require_clean_after('ledger_refresh --check')
        if code == 0:
            return last_line(out)[:160]
        # The debt baseline is written by the landing for the accepted rises: pending rows there are its job.
        pending = next((l.split('files to change:', 1)[1].split() for l in out.splitlines() if 'files to change:' in l), None)
        if pending == ['tools/lint/debt_baseline.json']:
            return 'only the debt baseline would change (the landing writes it): %s' % last_line(out)[:100]
        raise StepFailure('%s: %s (exit %d; log %s)' % (last_line(out)[:120], ', '.join(pending or ['?'])[:120], code,
                                                        self.tmp/'ledger-refresh.log'))

    # ---- 3. cheap gates
    def step_debt(self):
        self.selected = []
        return self.debt_against_base() + ''.join('; new union %s passes: %s selects its arm in %s and %s' % (site, selector, *functions)
                                                  for site, selector, functions in self.selected)

    def debt_against_base(self):
        # Measured against BASE's allowances: a tree that raised its own baseline must still list the rise.
        allowances = self.tmp/'base_debt_baseline.json'
        code, blob, _ = run(['git', 'show', '%s:tools/lint/debt_baseline.json' % self.base], self.root)
        if code:
            raise StepFailure('BASE %s has no tools/lint/debt_baseline.json' % self.base)
        # an exactly moved file keeps its BASE allowance under its new path (pure key moves; anything else strict)
        text = rekey_debt_allowances(blob, self.renamed())
        # and a listed union whose member is renamed in place keeps its listing (label_renames.py says when)
        followed, renamed_labels = label_renames_module().follow(json.loads(text), self.root, self.base)
        allowances.write_text(json.dumps(followed) if renamed_labels else text)
        code, out, err = self.tool('tools/lint/debt_check.py', '--root', str(self.root), '--check',
                                   '--baseline', str(allowances), '--out', str(self.tmp/'debt'))
        (self.tmp/'debt.log').write_text(out + '\n--- stderr\n' + err)
        refused, other = parse_refusals(err)
        other, self.selected = selected_unions_module().split(self.root, other)
        accepted = read_rises(self.args.accept_rises)
        extra = sorted(refused - accepted)
        if other and code:
            raise StepFailure('debt_check: %s' % other[0][:400])
        if extra:
            f, s, c, b, a = extra[0]
            raise StepFailure('%d debt refusal(s) not in the accepted rises%s, first %s::%s %s %d -> %d'
                              % (len(extra), '' if self.args.accept_rises else ' (no --accept-rises given)', f, s, c, b, a))
        if code and not refused and not self.selected:
            raise StepFailure('debt_check exit %d: %s' % (code, last_line(err) or last_line(out)))
        unused = len(accepted - refused)
        return '%s; %d refusal(s), all accepted%s%s' % (last_line(out)[:80], len(refused),
                                                        '; %d accepted row(s) not needed' % unused if unused else '',
                                                        ''.join('; %s is now %s' % (o, n.split('::')[1]) for o, n in renamed_labels))

    def step_unions(self):
        return self.checked('unions', ['tools/lint/debt_check.py', '--root', str(self.root), '--unions', '--check',
                                       '--out', str(self.tmp/'unions')])

    def step_prototypes(self):
        return self.checked('prototypes', ['tools/lint/debt_check.py', '--root', str(self.root), '--prototypes',
                                           '--check', '--out', str(self.tmp/'protos')])

    def step_bridges(self):
        # The bridge gate prints a stale row on stderr and can still exit 0: any stderr line is a refusal.
        return self.checked('bridges', ['tools/lint/debt_check.py', '--root', str(self.root), '--bridges',
                                        '--out', str(self.tmp/'bridges')], ok=lambda out, err: not err.strip())

    def step_integrity(self):
        return self.checked('integrity', ['tools/lint/ledger_integrity.py', self.base, '--root', str(self.root),
                                          '--fail-new'])

    def step_row_db(self):
        try:
            return self.checked('row-db', ['tools/row_db.py', 'check'], ok=lambda out, err: 'OK' in out)
        except StepFailure as exc:
            # the check's last line is only a count ("2 problems") or an exception: name the first problem, and keep
            # what the row layout read (a collision can come from a ledger another process was writing)
            log = self.tmp/'row-db.log'
            text = log.read_text() if log.is_file() else ''
            first = first_row_problem(text)
            _, out, err = self.tool('tools/lint/row_layout_state.py', '--root', str(self.root))
            log.write_text(text + '\n--- row layout state\n' + out + (err and '\n--- stderr\n' + err))
            reread = next((l for l in out.splitlines() if l.startswith('re-read: ')), '')
            raise StepFailure('first: %s; %s%s' % (first, exc, ('; layout ' + reread) if reread else '')) from None

    def step_source_layout(self):
        return self.checked('source-layout', ['tools/source_layout.py', '--root', str(self.root), 'check'],
                            ok=lambda out, err: 'layout OK' in out)

    def step_decl_agreement(self):
        return self.checked('decl-agreement', ['tools/lint/decl_agreement.py', self.base, '--root', str(self.root),
                                               '--fail-new'])

    def step_decl_coverage(self):
        """Report-only: every declaration of the tree that disagrees with its definition and that no prototype-floor
        row of its name and no --covered-disagreements row writes down (UNCOVERED DISAGREEMENT); the count line is
        the step's reason, the full table build/preflight/logs/disagreement_coverage.tsv."""
        argv = ['tools/lint/decl_agreement.py', '--disagreement-coverage', '--root', str(self.root),
                '--out', str(self.tmp/'disagreement_coverage.tsv')]
        for path in getattr(self.args, 'covered_disagreements', None) or ():
            argv += ['--covered', str(Path(path).resolve())]
        return self.checked('decl-coverage', argv)

    def step_format(self):
        """The changed C files are laid out as tools/format/format.py lays them out; all files when the program or its rules changed."""
        tool = 'tools/format/format.py'
        if not (self.root/tool).is_file():
            if run(['git', 'cat-file', '-e', '%s:%s' % (self.base, tool)], self.root)[0] == 0:
                raise StepFailure('this change takes %s out of the tree: no file is checked any more' % tool)
            return 'the tree has no formatter'
        files = [p for s, p in self.changed() if s != 'D' and p.startswith(('src/', 'include/')) and p.endswith(('.c', '.h'))]
        everything = any(p in (tool, 'tools/format/clang-format.yaml') for _, p in self.changed())     # the rules taken away too: the program then fails
        if not files and not everything:
            return 'no C file changed'
        code, out, err = self.tool(tool, '--root', str(self.root), '--check', *([] if everything else files))
        (self.tmp/'format.log').write_text(out + err)
        if code == 2 and 'needs clang-format' in err:
            raise StepSkip('NOT CHECKED: ' + last_line(err))
        if code:
            raise StepFailure('%s; first %s; run python3 %s FILES (log %s)' % (last_line(out) or last_line(err), (out.splitlines() or ['?'])[0][:160], tool, self.tmp/'format.log'))
        asked = len(files) if not everything else sum(1 for d in ('src', 'include') for f in (self.root/d).rglob('*.[ch]'))
        looked = re.match(r'(\d+) files\b', last_line(out))
        if not looked or int(looked[1]) != asked:
            raise StepFailure('%s was asked for %d files and says: %s' % (tool, asked, last_line(out)[:160] or 'nothing'))
        return last_line(out)

    def step_header_declarations(self):
        """Two headers that declare one routine differently: no compile reports it when no unit includes both."""
        return self.checked('header-declarations', ['tools/lint/decl_agreement.py', '--headers', '--root', str(self.root)])

    def step_evidence_values(self):
        return self.checked('evidence-values', ['tools/lint/evidence_values.py', self.base, '--root', str(self.root)])

    def step_names_paths(self):
        return self.checked('names-paths', ['tools/lint/names_paths.py', '--root', str(self.root)])

    def step_retail_text(self):
        return self.checked('retail-text', ['tools/lint/retail_text.py', '--root', str(self.root)])

    def step_docs(self):
        """Links, paths, names and commands on the public pages. It reads src and include, so it stands after steps
        that have read them. On a disk so slow that it needs more than DOCS_SECONDS it was not run: no pass, a SKIP."""
        code, out, err = self.tool('tools/docs/figures.py', '--root', str(self.root), timeout=DOCS_SECONDS)
        if code == 124:
            raise StepSkip('NOT RUN: the figures took more than %d s' % DOCS_SECONDS)
        if code:
            raise StepFailure(next((l for l in out.splitlines() if l.startswith('ERROR')), last_line(err))[:300])
        figures = last_line(out)
        code, out, err = self.tool('tools/docs/docs_check.py', '--root', str(self.root), timeout=DOCS_SECONDS)
        (self.tmp/'docs.log').write_text(out + ('\n--- stderr\n' + err if err else ''))
        if code == 124:
            raise StepSkip('NOT RUN: the check of the pages took more than %d s (a cold disk); run it again' % DOCS_SECONDS)
        if code:
            first = next((l.replace('\t', ' ') for l in out.splitlines() if not l.startswith('old\t')), last_line(err))
            raise StepFailure('%s; %s (log %s)' % (first[:200], last_line(out), self.tmp/'docs.log'))
        return '%s; %s' % (last_line(out), figures)

    def step_slot_names(self):
        return self.checked('slot-names', ['tools/lint/slot_names.py', '--root', str(self.root)])

    def step_slot_copies(self):
        return self.checked('slot-copies', ['tools/lint/slot_copies.py', '--root', str(self.root)])

    def step_bare_ids(self):
        return self.checked('bare-ids', ['tools/lint/bare_ids.py', '--root', str(self.root), '--base', self.base])

    def step_one_form(self):
        return self.checked('one-form', ['tools/lint/one_form.py', '--root', str(self.root), '--base', self.base])

    def step_bound_names(self):
        return self.checked('bound-names', ['tools/lint/bound_names.py', '--root', str(self.root), '--base', self.base])

    def step_callback_names(self):
        return self.checked('callback-names', ['tools/lint/callback_names.py', '--root', str(self.root), '--base', self.base, '--need-disc'])

    def step_address_calls(self):
        return self.checked('address-calls', ['tools/lint/address_calls.py', '--root', str(self.root), '--base', self.base])

    def step_spell_files(self):
        return self.checked('spell-files', ['tools/lint/spell_files.py', '--root', str(self.root), '--base', self.base])

    def step_bare_blocks(self):
        return self.checked('bare-blocks', ['tools/lint/bare_blocks.py', '--root', str(self.root), '--check', '--base', self.base])

    def step_ledger_public(self):
        return self.checked('ledger-public', ['tools/lint/ledger_public.py', 'check', self.base, '--root', str(self.root)])

    def step_debt_scan(self):
        # tools/build/land_make.py's own counter (asm, volatile, NON_MATCHING, pragma, goto, M2C_) and privacy scrub,
        # against BASE instead of the landing's HEAD.
        files = [p for s, p in self.changed() if p.endswith(('.c', '.h')) and p.startswith(('src/', 'include/'))]
        # an exactly moved file is compared with its source at BASE (the same blob), a header that moved and was edited with
        # its old file; any other added file with an empty one
        edited = self.edited_headers()
        files = [p for p in files if p not in set(edited.values())]      # its old counts stand beside the new ones, once
        renames = {**self.renamed(), **edited}
        script = (
            'import json,subprocess,sys\nsys.path.insert(0,"tools/build")\nimport land_make as L\n'
            'base=sys.argv[1];files,renames=json.load(sys.stdin);grown=[];tb={};ta={}\n'
            'for f in files:\n'
            ' old=subprocess.run(["git","show",base+":"+renames.get(f,f)],capture_output=True,text=True).stdout\n'
            ' try:new=open(f,errors="replace").read()\n'
            ' except FileNotFoundError:new=""\n'
            ' b,a=L.debt_counts(old),L.debt_counts(new)\n'
            ' grown+=[(f,k,b[k],a[k]) for k in L.DEBT if a[k]>b[k]]\n'
            ' for k in L.DEBT: tb[k]=tb.get(k,0)+b[k]; ta[k]=ta.get(k,0)+a[k]\n'
            'print(json.dumps([grown,tb,ta]))\n')
        # on standard input: one argument holds at most 128 KiB, which a change of some 3,000 files exceeds
        code, out, err = self.tool('-c', script, self.base, stdin=json.dumps([files, renames]))
        if code:
            raise StepFailure('debt counter did not run: %s' % last_line(err))
        grown, before, after = json.loads(last_line(out) or '[[], {}, {}]')
        # A file's rise passes only as an accepted row (class debt-scan:<kind>, exact counts) and only while that kind's
        # total over the changed files does not grow (tools/build/land_make.py debt_scan's own rule); asm never passes.
        accepted = read_rises(self.args.accept_rises, scan=True)
        refused = [g for g in grown if g[1] == 'asm' or tuple(g) not in accepted
                   or after.get(g[1], 0) > before.get(g[1], 0)]
        if refused:
            f, k, b, a = refused[0]
            raise StepFailure('new debt in changed C (%d): %s %s %d -> %d%s' % (
                len(refused), f, k, b, a, ' (total over the changed files %d -> %d)' % (before.get(k, 0), after.get(k, 0))
                if tuple(refused[0]) in accepted else ''))
        if grown:
            return '%d accepted per-file rise(s) (%s), totals over %d changed C files not grown' % (
                len(grown), ', '.join('%s %s %d -> %d' % tuple(g) for g in grown)[:120], len(files))
        return 'no asm/volatile/NON_MATCHING/pragma/goto/M2C_ growth in %d changed C files' % len(files)

    def step_scrub(self):
        # The lander's own pattern list (tools/build/land_make.py scrub_patterns: built-in ones plus the private file
        # named by AZURE_SCRUB_PATTERNS or .scrub_patterns), read from this root's copy of the lander.
        code, out, err = self.tool('-c', 'import json,sys;from pathlib import Path;sys.path.insert(0,"tools/build");'
                                         'import land_make as L;p=L.scrub_patterns(Path("."));'
                                         'print(json.dumps([list(p),len(L.PATTERNS)]))')
        if code:
            raise StepFailure('cannot read the lander\'s scrub patterns: %s' % last_line(err))
        patterns, builtin = json.loads(last_line(out))
        for status, name in self.changed():
            if status == 'D':
                continue
            p = self.root/name
            if p.is_symlink():
                raise StepFailure('changed symlink (the landing refuses it): ' + name)
            if p.is_file():
                data = p.read_bytes()
                if b'\0' in data:
                    raise StepFailure('binary file (the landing refuses it): ' + name)
                if any(x.encode() in data for x in patterns):
                    raise StepFailure('privacy scrub: %s holds a scrub pattern' % name)
        if len(patterns) == builtin:
            raise StepSkip('built-in patterns pass on %d changed files, but no private pattern file was given '
                           '(AZURE_SCRUB_PATTERNS or .scrub_patterns)' % len(self.changed()))
        return '%d changed files, %d patterns' % (len(self.changed()), len(patterns))

    def step_new_ledgers(self):
        new = [p for s, p in self.changed() if s == 'A' and p.startswith('ledger/')]
        allowed = tuple(self.args.allow_ledger)
        refused = [p for p in new if not p.startswith(allowed or ('\0',))]
        if refused:
            raise StepFailure('new ledger file %s (the public replay refuses it unless allowed: --allow-ledger %s after '
                              'checking it is public-clean)' % (refused[0], refused[0]))
        return '%d new ledger file(s), all allowed' % len(new)

    def step_publish_scan(self):
        changed = {p for s, p in self.changed() if s != 'D'}
        # A large file is held against the other rules too, listed or not, when the change touches it; its BASE version in the same way.
        large = [p for p in sorted(changed) if (self.root/p).is_file() and (self.root/p).stat().st_size > 1 << 20]
        read = [x for p in large or [''] for x in ('--read-large', p)]
        # The rules look at one file at a time and only the changed files count here, so the others are not read.
        code, out, err = self.tool('tools/prepublish_scan.py', '--root', str(self.root), '--json', '--files-from', '-', *read,
                                   stdin=''.join(p + '\n' for p in sorted(changed)))
        head = publish_counts(scan_findings(code, out, err, 'prepublish_scan'), changed)
        # BASE's versions go to a directory outside any checkout (the scan lists a git checkout's files through
        # git, which sees nothing in an ignored build/ directory).
        holder = tempfile.TemporaryDirectory(prefix='preflight-publish-')
        base_dir = Path(holder.name)
        files = sorted({n for n, _ in head})
        for name in files:
            code2, blob, _ = run(['git', 'show', '%s:%s' % (self.base, name)], self.root)
            if code2 == 0:
                (base_dir/name).parent.mkdir(parents=True, exist_ok=True)
                (base_dir/name).write_text(blob)
        base = {}
        if files:
            code3, out3, err3 = self.tool('tools/prepublish_scan.py', '--root', str(base_dir), '--json',
                                          '--allowlist', str(self.root/'tools/prepublish_allowlist.txt'), *read)
            base = publish_counts(scan_findings(code3, out3, err3, 'prepublish_scan of the base versions'), set(files))
        holder.cleanup()
        rises = publish_rises(head, base)
        if rises:
            (name, rule), b, a = rises[0]
            raise StepFailure('publish scan: %d rise(s) against BASE, first %s %s %d -> %d' % (len(rises), name, rule, b, a))
        return '%d changed files scanned; no rule counts more than on BASE (%d finding(s) in changed files)' % (
            len(changed), sum(head.values()))

    def step_added_tokens(self):
        diff = git(self.root, 'diff', '--no-renames', self.base, 'HEAD')
        hits = added_tokens(diff)
        if hits:
            raise StepFailure('%d lane-local token(s) on added lines, first %s in %s' % (len(hits), hits[0][1], hits[0][0]))
        return 'no home paths, work paths or lane ids added'

    def step_extra_gates(self):
        if not self.args.extra_gates:
            raise StepSkip('no --extra-gates given (the publish rules kept outside the tree did not run)')
        gates = json.loads(Path(self.args.extra_gates).read_text())
        lines = []
        for g in gates:
            argv = [a.replace('{root}', str(self.root)).replace('{base}', self.base).replace('{tmp}', str(self.tmp))
                    for a in g['argv']]
            code, out, err = run(argv, self.root, env=self.env, timeout=g.get('timeout'))
            (self.tmp/('extra-%s.log' % g['name'])).write_text(out + '\n--- stderr\n' + err)
            if code:
                raise StepFailure('extra gate %s: %s (exit %d)' % (g['name'], (last_line(out) or last_line(err))[:200], code))
            lines.append(g['name'])
        return 'passed: ' + ', '.join(lines)

    # ---- 4. unit tests
    def step_unit(self):
        tools = [p for s, p in self.changed() if s != 'D' and p.startswith('tools/') and p.endswith('.py')]
        own = []
        # The assembler front end keeps the layout of its upstream project: its tests import each other as a package and start
        # in its own directory, all of them for any change there. The programs under aspsx/ need the original assembler.
        front = any(p.startswith('tools/maspsx/') and not p.startswith('tools/maspsx/aspsx/') for p in tools)
        listed = self.root/'tools/tests/known_failures.tsv'
        no_tests = {l.split('\t')[0] for l in listed.read_text().splitlines() if l.split('\t')[1:2] == ['no-tests']} if listed.is_file() else set()
        for p in tools:
            path = Path(p)
            if p.startswith('tools/maspsx/') or p in no_tests:
                continue
            names = [path] if path.name.startswith('test_') else [
                path.with_name('test_'+path.name), Path('tools/tests')/('test_'+path.name),
                path.parent/'tests'/('test_'+path.name)]
            for n in names:
                mod = '.'.join(n.with_suffix('').parts)
                if (self.root/n).is_file() and mod not in own and mod not in LANDING_TESTS:
                    own.append(mod)
        if not tools:
            return 'no tool changed'
        env = dict(self.env, PYTHONPATH=os.pathsep.join(str(self.root/d) for d in ('tools', 'tools/tests', '.')),
                   AZURE_OBJECT_CACHE='0', AZURE_COMPILE_LIMIT_ENABLED='0')
        # The landing's modules run together, as the landing runs them; every other module in its own process
        # (several tool tests put their own directory first on sys.path, so one process would mix their imports).
        failed, log = [], []
        for group in [list(LANDING_TESTS)] + [[m] for m in own]:
            # A changed module is found by its file, not imported by its dotted name: a package directory beside a
            # module of the same name (tools/census/, tools/census.py) has no dotted name, and a module that skips
            # itself as a whole ends an import with an error where discovery reports a skip.
            path = Path(*group[0].split('.')).with_suffix('.py')
            how = group if len(group) > 1 else ['discover', '-s', str(path.parent), '-p', path.name]
            code, out, err = run([self.py, '-m', 'unittest', *how], self.root, env=env)
            log.append('=== %s\n%s%s' % (' '.join(group), out, err))
            if code:
                failed.append('%s: %s' % (group[0] if len(group) == 1 else 'landing modules', last_line(err)[:80]))
        if front:
            code, out, err = run([self.py, '-m', 'unittest', 'discover', '-s', 'tests', '-t', '.'], self.root/'tools/maspsx',
                                 env={k: v for k, v in env.items() if k != 'PYTHONPATH'})
            log.append('=== tools/maspsx\n%s%s' % (out, err))
            if code:
                failed.append('tools/maspsx: %s' % last_line(err)[:80])
        (self.tmp/'unit.log').write_text('\n'.join(log))
        if failed:
            raise StepFailure('unit tests failed in %d group(s), first %s (log %s)' % (len(failed), failed[0], self.tmp/'unit.log'))
        return 'landing modules + %d changed-tool module(s)%s pass' % (len(own), ' + the assembler front end' if front else '')

    # ---- 5. needs a current build
    def current_build(self):
        if self.args.build == 'skip':
            raise StepSkip('--build skip')
        code, out, err = self.tool('-c', 'import sys;sys.path.insert(0,"tools");from build.make_evidence import '
                                         'checked_receipt;checked_receipt(".")')
        if code:
            reason = 'no current build (%s): run the whole-tree check first' % (last_line(err)[:100] or 'no build/check.json')
            if self.args.build == 'require':
                raise StepFailure(reason)
            raise StepSkip(reason)

    def step_census(self):
        self.current_build()
        return self.checked('census', ['tools/physical_census.py', '--root', str(self.root), '--slus-map',
                                       'build_slus/build/slus_006.14.map', '--slus-image', 'build_slus/build/slus_006.14',
                                       '--check'])

    def step_ownership(self):
        self.current_build()
        out = self.root/'build/closure'
        line = self.checked('ownership', ['tools/lint/closure.py', 'batch', '--out', str(out)])
        report = out/'report.txt'
        if not report.is_file():
            raise StepFailure('the ownership check wrote no %s' % report)
        head = next((l for l in report.read_text().splitlines() if l.startswith('HEADLINE')), line)
        return head[:200]

    def step_copy_links(self):
        """Asked of the whole tree: a change that moves or splits the home of a routine can make a record wrong, or needed,
        whose own files it leaves alone."""
        if not (self.root/'config/link/copy_links.json').is_file():
            return 'no copy links'
        try:
            return self.checked('copy-links', ['tools/link/check_copy_links.py', '--root', str(self.root)],
                                ok=lambda out, err: 'all agree' in out)
        except StepFailure as exc:
            log = (self.tmp/'copy-links.log').read_text()
            if 'copy links NOT CHECKED' in log:
                raise StepSkip(last_line(log)) from None
            raise StepFailure('first: %s; %s' % (first_row_problem(log), exc)) from None

    # Cheapest first (seconds measured on a 1,334-file batch): regeneration 3-41 s each, then the gates by cost; the
    # row database check (about 4 minutes) and the unit tests come last.
    STEPS = (('git', 'pre'), ('clean', 'pre'), ('build-file', 'pre'),
             ('registry', 'regen'), ('layout-inline', 'regen'), ('module-graph', 'regen'), ('link-graph', 'regen'),
             ('ledger-refresh', 'regen'), ('source-index', 'regen'),
             ('scrub', 'gate'), ('new-ledgers', 'gate'), ('added-tokens', 'gate'), ('bridges', 'gate'),
             ('evidence-values', 'gate'), ('names-paths', 'gate'), ('source-layout', 'gate'), ('format', 'gate'), ('debt-scan', 'gate'), ('unions', 'gate'),
             ('ledger-public', 'gate'), ('debt', 'gate'), ('publish-scan', 'gate'), ('retail-text', 'gate'),
             ('slot-names', 'gate'), ('slot-copies', 'gate'), ('bare-ids', 'gate'), ('one-form', 'gate'), ('bound-names', 'gate'), ('callback-names', 'gate'), ('address-calls', 'gate'),
             ('bare-blocks', 'gate'), ('spell-files', 'gate'),
             ('decl-agreement', 'gate'), ('decl-coverage', 'gate'), ('header-declarations', 'gate'), ('copy-links', 'gate'), ('docs', 'gate'), ('prototypes', 'gate'), ('integrity', 'gate'), ('extra-gates', 'gate'),
             ('row-db', 'gate'), ('unit', 'tests'),
             ('census', 'build'), ('ownership', 'build'))

    def selected(self):
        only = set(filter(None, (self.args.only or '').split(',')))
        skip = set(filter(None, (self.args.skip or '').split(',')))
        for name, kind in self.STEPS:
            if self.args.regenerate and kind not in ('pre', 'regen'):
                continue
            if (only and name not in only and kind not in only) or name in skip or kind in skip:
                continue
            yield name, kind

    def receipt(self, result, started):
        def safe(f):
            try:
                return f()
            except Exception:
                return None
        return dict(schema='preflight.v1', result=result, root=str(self.root), base=self.base,
                    head=safe(lambda: git(self.root, 'rev-parse', 'HEAD').strip()),
                    git_tree=safe(lambda: git(self.root, 'rev-parse', 'HEAD^{tree}').strip()),
                    content_id=safe(lambda: content_id(self.root)),
                    accept_rises=(dict(path=self.args.accept_rises, sha256=hashlib.sha256(
                        Path(self.args.accept_rises).read_bytes()).hexdigest()) if self.args.accept_rises else None),
                    selection=dict(only=self.args.only, skip=self.args.skip, build=self.args.build,
                                   regenerate=bool(self.args.regenerate)),
                    started=started, finished=time.strftime('%Y-%m-%dT%H:%M:%SZ', time.gmtime()),
                    steps=self.steps, logs=str(self.tmp))

    def main(self):
        started = time.strftime('%Y-%m-%dT%H:%M:%SZ', time.gmtime())
        failed = skipped_input = False
        for name, kind in self.selected():
            t0 = time.monotonic()
            try:
                reason, status = getattr(self, 'step_'+name.replace('-', '_'))(), 'PASS'
            except StepSkip as exc:
                reason, status = str(exc), 'SKIP'
            except StepFailure as exc:
                reason, status = str(exc), 'FAIL'
            except Exception as exc:   # a crash is a failure of that step, never a pass
                reason, status = '%s: %s' % (type(exc).__name__, exc), 'FAIL'
            seconds = round(time.monotonic()-t0, 1)
            self.steps.append(dict(step=name, kind=kind, status=status, seconds=seconds, reason=reason))
            print('preflight %-15s %s %6.1fs  %s' % (name, status, seconds, reason), flush=True)
            if status == 'FAIL':
                failed = True
                if not self.args.keep_going:
                    break
            if status == 'SKIP' and kind != 'build':
                skipped_input = True
        partial = bool(self.args.only or self.args.skip or self.args.regenerate or self.base_is_head)   # BASE == HEAD gates nothing
        result = 'FAIL' if failed else ('INCOMPLETE' if skipped_input else ('PARTIAL' if partial else 'PASS'))
        if self.regenerated and not failed:
            result = 'REGENERATED'
        receipt = self.receipt(result, started)
        # a regenerate-only run never replaces the receipt of a full run
        path = Path(self.args.receipt) if self.args.receipt else self.root/(
            'build/preflight/receipt.regenerate.json' if self.args.regenerate else 'build/preflight/receipt.json')
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(json.dumps(receipt, indent=1, sort_keys=True) + '\n')
        skips = [s['step'] for s in self.steps if s['status'] == 'SKIP']
        first = next((s for s in self.steps if s['status'] == 'FAIL'), None)
        print('PREFLIGHT %s %s content_id=%s%s receipt=%s' % (
            result, ('at %s: %s' % (first['step'], first['reason'][:160])) if first else '',
            (receipt['content_id'] or '?')[:16], (' skipped=' + ','.join(skips)) if skips else '', path), flush=True)
        if result == 'REGENERATED':
            print('PREFLIGHT regenerated %d file(s): review them, commit, then run the preflight again'
                  % len(self.regenerated), flush=True)
            return 3
        return 0 if result in ('PASS', 'PARTIAL') else 1


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--root', default='.')
    p.add_argument('--base', help='commit the changes are measured against (required unless --list)')
    p.add_argument('--accept-rises', help='TSV of debt rises accepted for this tree (file, function, class, before, after, reason)')
    p.add_argument('--header-moves', help='TSV old_path, new_path of the headers that this change moves and edits')
    p.add_argument('--allow-ledger', action='append', default=[], help='prefix of a new ledger file the batch may add')
    p.add_argument('--build', choices=('auto', 'require', 'skip'), default='auto')
    p.add_argument('--extra-gates', help='JSON list of {"name","argv"[,"timeout"]} run after the cheap gates')
    p.add_argument('--covered-disagreements', action='append', default=[], metavar='TSV',
                   help='holds or accept TSV whose rows write down a standing declaration disagreement (the '
                        'report-only decl-coverage step; repeatable)')
    p.add_argument('--receipt')
    p.add_argument('--keep-going', action='store_true', help='run every step and report every failure')
    p.add_argument('--regenerate', action='store_true',
                   help='run the regeneration steps and KEEP what they rewrite (exit 3 when anything changed): '
                        'for a lane or the integration tree to commit before its proof')
    p.add_argument('--only', help='comma-separated steps or kinds (pre, regen, gate, tests, build)')
    p.add_argument('--skip', help='comma-separated steps or kinds')
    p.add_argument('--list', action='store_true', help='print the steps in order and exit')
    args = p.parse_args(argv)
    if args.list:
        for name, kind in Preflight.STEPS:
            print(kind, name)
        return 0
    if not args.base:
        p.error('--base is required')
    return Preflight(args).main()


if __name__ == '__main__':
    sys.exit(main())
