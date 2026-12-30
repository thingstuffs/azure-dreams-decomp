"""Land reviewed text patches using complete make image proof.

A failure never commits. It writes the failed tree to build/landing/failed.diff
(new files also to build/landing/failed-new.tar) and puts the checkout back to
HEAD, which is safe because a landing only starts on a clean worktree and index;
--keep-failed leaves the applied tree in place for inspection instead, and
--abort restores a checkout such a landing left behind. Use --no-commit for a
complete proof rehearsal (it leaves the passing tree applied). This is an opt-in
successor; it does not modify the old lander or run arbitrary
package scripts.

Optional native compile check: the retail build compiles only linked TUs, so a
shared-header edit can break a host-native build of the same source (unlinked
row facades, decoded-image TUs, the native runtime's own C) without failing
make. When AZURE_NATIVE_PORT names a native port checkout (kept outside this
repository), the 'native-check' step runs its port/tools/natcheck.py against
this root before configure; it reads the tree and writes nothing in it besides
build/landing/native-check.{log,json}. Unset, the step records a SKIP. See
docs/maintainer/BUILD_INTERNALS.md, "Optional native compile check". --native-port-patch FILE checks
against a temporary clone of that checkout (under build/landing/) with FILE
applied, for a batch whose native consumers need the port's matching change;
the port checkout itself is never written. Whether FILE applies is checked
before the first patch is applied.

Code map refresh: after a landing succeeds, build/codemap.db (tools/codemap) is
refreshed incrementally at nice 10 under a time limit. It never fails a landing:
a refresh error or timeout is logged as a warning in build/landing/codemap.log.
AZURE_CODEMAP_REFRESH=0 skips it; unset, it runs only when the db already
exists; 1 also builds a missing db. AZURE_CODEMAP_TIMEOUT sets the limit in
seconds (default 600).
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import resource
import signal
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
# Generic privacy patterns; personal strings (names, emails, private checkout names) are listed one per line in an
# untracked .scrub_patterns file (or $AZURE_SCRUB_PATTERNS) so the published tree never carries them.
PATTERNS = ('/'+'home/', 'claude.ai'+'/code')


def scrub_patterns(root):
    local = Path(os.environ.get('AZURE_SCRUB_PATTERNS') or root/'.scrub_patterns')
    extra = [l.strip() for l in local.read_text().splitlines()] if local.is_file() else []
    return PATTERNS + tuple(l for l in extra if l and not l.startswith('#'))


def command(argv, root):
    return subprocess.check_output(argv, cwd=root)


def scrub(root):
    changed = command(['git','diff','--name-only','-z','HEAD'], root).split(b'\0')
    changed += command(['git','ls-files','--others','--exclude-standard','-z'], root).split(b'\0')
    patterns = scrub_patterns(root)
    for name in sorted(set(changed)-{b''}):
        rel = os.fsdecode(name)
        p = root/rel
        if p.is_symlink():
            raise ValueError('landing refuses changed symlink: '+rel)
        if p.is_file():
            data = p.read_bytes()
            if any(pattern.encode() in data for pattern in patterns):
                raise ValueError('privacy scrub failed: '+rel)
            if b'\0' in data:
                raise ValueError('landing refuses binary file: '+rel)


# "No new debt" (owner 2026-10-16): changed C/headers may not add these beyond what HEAD had.
# Counted in code only (comments and string literals removed). asm is never waivable.
DEBT = {
    'asm': r'\b__asm__\b|\basm\s*(?:volatile\s*)?\(|\bINCLUDE_ASM\b|\bINCLUDE_RODATA\b',
    'volatile': r'\bvolatile\b',
    'NON_MATCHING': r'\bNON_MATCHING\b',
    'pragma': r'^\s*#\s*pragma\b',
    'goto': r'\bgoto\b',
    'm2c': r'\bM2C_\w+',
}
REPORT_ONLY = {'S_addr': r'\bS_[0-9A-Fa-f]{8}\w*'}
_COMMENT_OR_STRING = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)


def debt_counts(text):
    code = _COMMENT_OR_STRING.sub(lambda m: ' ' if m[0].startswith(('/', '"', "'")) else m[0], text)
    return {k: len(re.findall(v, code, re.M)) for k, v in {**DEBT, **REPORT_ONLY}.items()}


def debt_scan(root, allowed=()):
    """Compare debt in every changed src/ and include/ C file with its HEAD version."""
    changed = command(['git','diff','--name-only','-z','HEAD','--','src','include'], root).split(b'\0')
    changed += command(['git','ls-files','--others','--exclude-standard','-z','--','src','include'], root).split(b'\0')
    before, after, files = {}, {}, {}
    for name in sorted({os.fsdecode(n) for n in changed if n}):
        if not name.endswith(('.c', '.h')):
            continue
        try:
            old = subprocess.run(['git','show','HEAD:'+name], cwd=root, capture_output=True, check=True).stdout.decode('utf-8','replace')
        except subprocess.CalledProcessError:
            old = ''
        new = (root/name).read_text(errors='replace') if (root/name).is_file() else ''
        b, a = debt_counts(old), debt_counts(new)
        for k in b:
            before[k] = before.get(k, 0)+b[k]; after[k] = after.get(k, 0)+a[k]
        if a != b:
            files[name] = dict(before=b, after=a)
    report = dict(before=before, after=after, files=files, allowed=sorted(allowed))
    (root/'build/landing').mkdir(parents=True, exist_ok=True)
    (root/'build/landing/debt.json').write_text(json.dumps(report, indent=2, sort_keys=True)+'\n')
    grown = [k for k in DEBT if after.get(k, 0) > before.get(k, 0) and (k == 'asm' or k not in allowed)]
    if grown:
        raise ValueError('new debt in changed C: ' + ', '.join(f'{k} {before.get(k,0)}->{after[k]}' for k in grown)
                         + ' (build/landing/debt.json)')
    return report


NATIVE_PORT_ENV = 'AZURE_NATIVE_PORT'
NATIVE_CHECKER = Path('port/tools/natcheck.py')
NATIVE_PIN_DRIFT = 3  # natcheck: every unit compiles; only port-side source pins are stale


NATIVE_PORT_CLONE = Path('build/landing/native-port')


def native_port_clone(root, patch, environ=None):
    """A clone of the configured native port's HEAD under build/landing/ with patch applied (the port checkout is
    only read). Returns the clone's path; raises ValueError when the port is unset or the patch does not apply."""
    import shutil
    environ = os.environ if environ is None else environ
    port = environ.get(NATIVE_PORT_ENV, '').strip()
    if not port:
        raise ValueError('--native-port-patch needs '+NATIVE_PORT_ENV)
    clone = Path(root)/NATIVE_PORT_CLONE
    shutil.rmtree(clone, ignore_errors=True)
    clone.parent.mkdir(parents=True, exist_ok=True)
    for argv in (['git', 'clone', '-q', '--shared', str(Path(port).expanduser().resolve()), str(clone)],
                 ['git', '-C', str(clone), 'apply', '--check', str(patch)],
                 ['git', '-C', str(clone), 'apply', str(patch)]):
        done = subprocess.run(argv, capture_output=True, text=True)
        if done.returncode:
            shutil.rmtree(clone, ignore_errors=True)
            raise ValueError('native port patch: %s failed: %s' % (' '.join(argv[:4]), (done.stderr or done.stdout).strip()[:300]))
    return clone


def native_check(root, jobs=4, require=False, allow_pin_drift=False, environ=None, port=None):
    """Run the configured native port's syntax check over every native consumer of this tree.

    Returns 'skipped', 'pass' or 'pin-drift'. Raises ValueError naming the
    failing units (first lines of build/landing/native-check.log) otherwise.
    port overrides the configured checkout (a patched clone, native_port_clone).
    """
    environ = os.environ if environ is None else environ
    root = Path(root)
    log_dir = root/'build/landing'
    log_dir.mkdir(parents=True, exist_ok=True)
    log = log_dir/'native-check.log'
    port = str(port) if port else environ.get(NATIVE_PORT_ENV, '').strip()
    if not port:
        message = ('SKIP: no native port checkout configured; set '+NATIVE_PORT_ENV
                   +' to check native consumers (row facades, decoded TUs, runtime units)')
        log.write_text(message+'\n')
        print('native-check '+message)
        if require:
            raise ValueError('native check required but '+NATIVE_PORT_ENV+' is unset')
        return 'skipped'
    checker = Path(port).expanduser().resolve()/NATIVE_CHECKER
    if not checker.is_file():
        raise ValueError(NATIVE_PORT_ENV+' does not contain '+str(NATIVE_CHECKER))
    argv = [sys.executable, str(checker), '--root', str(root.resolve()), '--jobs', str(max(1, min(jobs, 4))),
            '--report', str(log_dir/'native-check.json')]
    with log.open('wb') as stream:
        code = subprocess.run(argv, cwd=root, stdout=stream, stderr=subprocess.STDOUT).returncode
    if code == 0:
        return 'pass'
    lines = log.read_text(errors='replace').splitlines()
    if code == NATIVE_PIN_DRIFT and allow_pin_drift:
        with log.open('a') as stream:
            stream.write('ACCEPTED: --allow-native-pin-drift; the native port must refresh these pins\n')
        return 'pin-drift'
    shown = []
    for i, line in enumerate(lines):
        if line.startswith(('natcheck: UNIT', 'natcheck: PIN', 'natcheck: ADAPTATION', 'NATCHECK')):
            shown.append(line)
            if line.startswith('natcheck: UNIT') and i+1 < len(lines) and lines[i+1].startswith('    '):
                shown.append(lines[i+1])  # the unit's first compiler error
    detail = '\n  '.join(shown[:16] + (['... '+str(len(shown)-16)+' more lines'] if len(shown) > 16 else []))
    hint = ' (pins only: --allow-native-pin-drift accepts this)' if code == NATIVE_PIN_DRIFT else ''
    raise ValueError('native check failed'+hint+' (see build/landing/native-check.log)'+('\n  '+detail if detail else ''))


CODEMAP_ENV = 'AZURE_CODEMAP_REFRESH'
CODEMAP_TIMEOUT_ENV = 'AZURE_CODEMAP_TIMEOUT'
CODEMAP_TIMEOUT = 600


def codemap_refresh(root, environ=None, timeout=None):
    """Refresh build/codemap.db after a successful landing. Never raises.

    Returns 'skipped', 'pass' or 'warning'; the reason is in build/landing/codemap.log.
    The refresh runs at nice 10 in its own process group, which is killed on timeout.
    """
    environ = os.environ if environ is None else environ
    root = Path(root)
    log = root/'build/landing/codemap.log'
    def finish(result, message):
        try:
            log.parent.mkdir(parents=True, exist_ok=True)
            with log.open('a') as stream:
                stream.write(message+'\n')
        except OSError:
            pass
        print('codemap-refresh '+message)
        return result
    try:
        log.parent.mkdir(parents=True, exist_ok=True)
        log.write_text('')
        mode = environ.get(CODEMAP_ENV, '').strip()
        if mode == '0':
            return finish('skipped', 'SKIP: '+CODEMAP_ENV+'=0')
        db = root/'build/codemap.db'
        if not db.exists() and mode != '1':
            return finish('skipped', 'SKIP: no build/codemap.db (codemap.py build creates it; '
                          +CODEMAP_ENV+'=1 builds it here)')
        tool = root/'tools/codemap/codemap.py'
        if not tool.is_file():
            return finish('warning', 'WARNING: tools/codemap/codemap.py is missing; map not refreshed')
        limit = timeout if timeout is not None else float(environ.get(CODEMAP_TIMEOUT_ENV) or CODEMAP_TIMEOUT)
        argv = ['nice', '-n', '10', sys.executable, str(tool), 'refresh', '--root', str(root.resolve())]
        started = time.monotonic()
        with log.open('ab') as stream:
            proc = subprocess.Popen(argv, cwd=root, stdout=stream, stderr=subprocess.STDOUT,
                                    start_new_session=True)
            try:
                code = proc.wait(timeout=limit)
            except subprocess.TimeoutExpired:
                # The refresh and its worker pool share the session this call created.
                os.killpg(proc.pid, signal.SIGTERM)
                try:
                    proc.wait(timeout=30)
                except subprocess.TimeoutExpired:
                    os.killpg(proc.pid, signal.SIGKILL)
                    proc.wait()
                return finish('warning', 'WARNING: refresh exceeded %gs and was stopped; the map is stale '
                              '(codemap.py refresh)' % limit)
        if code:
            return finish('warning', 'WARNING: refresh exited %d; the map may be stale (see this log)' % code)
        return finish('pass', 'PASS: refreshed in %.1fs' % (time.monotonic()-started))
    except Exception as exc:   # a landing never fails on its code map
        return finish('warning', 'WARNING: refresh not run: %s: %s' % (type(exc).__name__, exc))


def worktree_changes(root):
    """(tracked files changed against HEAD, new unignored files) of a checkout."""
    tracked = [os.fsdecode(n) for n in command(['git','diff','--name-only','-z','HEAD'], root).split(b'\0') if n]
    new = [os.fsdecode(n) for n in command(['git','ls-files','--others','--exclude-standard','-z'], root).split(b'\0') if n]
    return tracked, new


def mark_restored(log_dir):
    """Record in timings.json that the checkout was restored, so a later --abort refuses."""
    timings = Path(log_dir)/'timings.json'
    if timings.is_file():
        state = json.loads(timings.read_text())
        state['restored'] = True
        timings.write_text(json.dumps(state, indent=2)+'\n')


def restore_checkout(root, reason):
    """Put a checkout a landing changed back to HEAD, keeping what it held for inspection.

    Only called for a landing that started on a clean worktree and index, so every change is the landing's own: the
    tracked changes go to build/landing/failed.diff, new files to build/landing/failed-new.tar, then the index and
    worktree are reset to HEAD and the new files removed. Ignored paths (build/) are not touched. Returns the
    number of paths restored."""
    import tarfile
    root = Path(root)
    log_dir = root/'build/landing'
    log_dir.mkdir(parents=True, exist_ok=True)
    tracked, new = worktree_changes(root)
    mark_restored(log_dir)
    if not tracked and not new:
        return 0   # nothing to restore: the saved failed tree of an earlier restore stays as it is
    (log_dir/'failed.diff').write_bytes(subprocess.run(['git','diff','--binary','HEAD'], cwd=root,
                                                       capture_output=True, check=True).stdout)
    tar = log_dir/'failed-new.tar'
    tar.unlink(missing_ok=True)
    if new:
        with tarfile.open(tar, 'w') as stream:
            for name in new:
                stream.add(root/name, arcname=name, recursive=False)
    subprocess.run(['git','reset','-q','--hard','HEAD'], cwd=root, check=True)
    for name in new:
        p = root/name
        if p.is_symlink() or p.is_file():
            p.unlink()
        parent = p.parent
        while parent != root and parent.is_dir() and not any(parent.iterdir()):
            parent.rmdir()
            parent = parent.parent
    left = command(['git','status','--porcelain','--untracked-files=normal'], root).strip()
    if left:
        raise ValueError('checkout restore incomplete after %s: %s' % (reason, left.decode(errors='replace')[:200]))
    (log_dir/'restored.txt').write_text('%s: %d tracked file(s) and %d new file(s) restored to HEAD %s; '
                                        'the failed tree is in failed.diff%s\n' % (
        reason, len(tracked), len(new), command(['git','rev-parse','HEAD'], root).decode().strip(),
        ' and failed-new.tar' if new else ''))
    return len(tracked) + len(new)


def clean(root):
    """Cold proof: drop every object, link product and image so nothing stale can match."""
    import shutil
    for d in ('build/obj', 'build/.state/link', 'build/.state/native', 'build/.state/origins'):
        shutil.rmtree(root/d, ignore_errors=True)
    for f in (root/'build').glob('*.bin'):
        f.unlink()
    slus = root/'build_slus/build'
    if slus.is_dir():
        for f in slus.rglob('*.o'):
            f.unlink()
        for name in ('slus_006.14', 'slus_006.14.elf', 'slus_006.14.ok'):
            (slus/name).unlink(missing_ok=True)


def acknowledge_configuration(root):
    """Record successful verification for make's included-file mtime checks.

    Configure can verify identical generated bytes after an orchestration tool
    changes. A newer Makefile avoids repeating that verified generation during
    the build and check that follow. Object/input digest stamps are independent.
    """
    root = Path(root).resolve()
    path = root/'build/build.mk'
    if path.is_symlink() or not path.is_file() or not path.resolve().is_relative_to(root):
        raise ValueError('missing or unsafe generated Makefile after configure')
    path.touch()


CLOSURE_TOOL_GLOBS = ('tools/lint/closure*.py', 'tools/lint/closure_known.tsv', 'tools/lint/test_closure*.py', 'config/closure/*', 'config/closure_rulings.tsv',
                      'config/asm_templates.tsv', 'docs/CLOSURE.md', 'tools/build/cover.py', 'tools/build/land_make.py',
                      'tools/decoded_images.py', 'tools/lint/closure_asm.py', 'Makefile')


def closure_gate(root):
    """Stop the landing unless the ownership check said that no new line of config/closure lies over compiled C and that no
    new run of bytes is without an owner. A check that did not get that far (an input error, a crash) has not said it."""
    from tools.lint.closure import OWNERSHIP_PASS
    lines = (root/'build/landing/closure.log').read_text().splitlines()
    stops = [line for line in lines if line.startswith('OWNERSHIP STOP')]
    if stops or not any(line.startswith(OWNERSHIP_PASS) for line in lines):
        raise ValueError('ownership of the bytes: ' + ('; '.join(stops[:5]) or
                         'the check gave no answer, its last line: ' + ([line for line in lines if line.strip()] or ['nothing at all'])[-1][:300]))


def closure_tool_changes(root):
    """(changed files of the ownership check, its rule constants that changed) against HEAD, read from git here so
    the landing's own copy of the tool cannot leave the line out."""
    def git(*argv):
        return subprocess.run(['git', *argv], cwd=root, capture_output=True, text=True).stdout
    names = set(git('diff', '--name-only', 'HEAD', '--', *CLOSURE_TOOL_GLOBS).split())
    names |= set(git('ls-files', '--others', '--exclude-standard', '--', *CLOSURE_TOOL_GLOBS).split())
    constants = set()
    for name in sorted(n for n in names if n.startswith('tools/lint/closure') and n.endswith('.py')):
        for raw in git('diff', '-U0', 'HEAD', '--', name).splitlines():
            if raw[:1] in '+-' and raw[:3] not in ('+++', '---') and '=' in raw:
                token = raw[1:].split('=')[0].strip()
                if token.isidentifier() and token.isupper() and not raw[1:2].isspace():
                    constants.add('%s %s:%s' % (raw[0], name.rsplit('/', 1)[1], token))
    return sorted(names), sorted(constants)


def closure_report(root):
    """Run the ownership check in landing mode and keep its report. Report only: a refusal, an input error or a
    crash is printed and recorded in build/landing/closure.log, and the landing goes on. Prints the changed tool
    files, every line the tool prints (no cut) and the exit code, so a refusal is never discarded silently."""
    log = root/'build/landing/closure.log'
    files, constants = closure_tool_changes(root)
    print('ownership check: tool files changed in this landing: %s | rule constants changed: %s' % (
        ', '.join(files) or 'none', ', '.join(constants) or 'none'), flush=True)
    try:
        done = subprocess.run([sys.executable, 'tools/lint/closure.py', 'landing', '--out', 'build/landing/closure'],
                              cwd=root, capture_output=True, text=True)
        log.write_text(done.stdout+done.stderr)
        lines = done.stdout.splitlines()
        for line in lines:
            print('ownership check: ' + line, flush=True)
        print('ownership check: exit code %d (report only)' % done.returncode, flush=True)
        if done.returncode != 0 or any(l.startswith('REFUSAL') for l in lines):
            print('ownership check: REFUSALS (report-only)', flush=True)
        return done.returncode
    except OSError as exc:
        log.write_text('closure check did not run: %s\n' % exc)
        print('ownership check: REFUSALS (report-only): the check did not run: %s' % exc, flush=True)
        return None


def accounting(root, step):
    """Reuse deterministic accounting only with current image proof and exact outputs."""
    from tools.build import content_cache as C
    from tools.build.make_evidence import checked_receipt
    checked_receipt(root)
    # tools/status.py also regenerates the per-container source indexes (they carry each row's level): outputs.
    indexes = sorted(str(p.relative_to(root)) for p in (root/'src').glob('*/INDEX.md'))
    excluded = {'ledger/levels.jsonl', *indexes}
    def inputs():
        names = C.inventory(root, ('ledger', 'src', 'include', 'config', 'tools', 'docs'), excluded)
        names.add('build/check.json')
        return C.hashes(root, names)
    before = inputs()
    marker = root/'build/.state/accounting.json'
    previous = C.load(marker)
    outputs = ('ledger/levels.jsonl', 'STATUS.md', *indexes)
    if (previous.get('inputs') == before
            and previous.get('outputs') == C.hashes(root, outputs)
            and all(v is not None for v in previous['outputs'].values())):
        for name in ('levels', 'status'):
            step(name, action=lambda name=name: (root/'build/landing'/(name+'.log')).write_text(
                'SKIP: accounting inputs and output content unchanged; current make proof verified\n'))
        return
    # Lint and typing tools do not feed levels.py (which retains its own row
    # fact cache). Keep status on this path: its generated UTC time describes
    # the most recent status run, even when the level rows remain unchanged.
    old_inputs = previous.get('inputs')
    changed = ({n for n in set(old_inputs) | set(before) if old_inputs.get(n) != before.get(n)}
               if isinstance(old_inputs, dict) else set())
    levels_unchanged = (bool(changed) and all(n.startswith(('tools/lint/', 'tools/typing/')) for n in changed)
                        and previous.get('outputs', {}).get('ledger/levels.jsonl') is not None
                        and previous['outputs']['ledger/levels.jsonl'] == C.hashes(root, ['ledger/levels.jsonl'])['ledger/levels.jsonl'])
    if levels_unchanged:
        step('levels', action=lambda: (root/'build/landing/levels.log').write_text(
            'SKIP: only lint/typing tools changed; current make proof and levels output verified\n'))
    else:
        step('levels', ['python3','tools/levels.py'])
    step('status', ['python3','tools/status.py'])
    if before != inputs():
        raise ValueError('accounting inputs changed during regeneration')
    checked_receipt(root)
    C.save(marker, dict(inputs=before, outputs=C.hashes(root, outputs)))


def main(argv=None, root=ROOT):
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--jobs', type=int, default=8)
    p.add_argument('--message')
    p.add_argument('--no-commit', action='store_true')
    p.add_argument('--keep-failed', action='store_true',
                   help='leave a failed landing applied in the checkout for inspection (default: save and restore)')
    p.add_argument('--abort', action='store_true',
                   help='restore a checkout a failed landing left behind (build/landing/timings.json incomplete)')
    p.add_argument('--native-port-patch', type=Path,
                   help='check native consumers against a clone of the native port with this patch applied')
    p.add_argument('--require-genuine', action='store_true', help='retained for compatibility; genuine ASPSX is now required by default')
    p.add_argument('--allow-maspsx-only', action='store_true', help='accept a landing without the native genuine ASPSX comparison')
    p.add_argument('--incremental', action='store_true', help='normal landing mode with a current build/; default remains a cold rebuild')
    p.add_argument('--allow-debt', action='append', default=[], choices=sorted(set(DEBT)-{'asm'}),
                   help='accept growth of one debt category (recorded in debt.json); asm is never accepted')
    p.add_argument('--require-native-check', action='store_true',
                   help='fail instead of skipping when '+NATIVE_PORT_ENV+' is unset')
    p.add_argument('--allow-native-pin-drift', action='store_true',
                   help='accept a native check whose units all compile but whose port source pins are stale')
    p.add_argument('--test-module', action='append', default=[],
                   help='extra unittest module run after accounting (default: the make/lander tests)')
    p.add_argument('patches', nargs='*', type=Path)
    args = p.parse_args(argv)
    if args.abort:
        timings = root/'build/landing/timings.json'
        state = json.loads(timings.read_text()) if timings.is_file() else {}
        if state.get('complete', True):
            raise ValueError('--abort: no incomplete landing recorded in build/landing/timings.json')
        pid = state.get('pid')
        if pid and pid != os.getpid():
            try:
                os.kill(pid, 0)
            except ProcessLookupError:
                pass
            except PermissionError:
                raise ValueError('--abort: landing process %d is still running' % pid)
            else:
                raise ValueError('--abort: landing process %d is still running' % pid)
        if state.get('restored'):
            raise ValueError('--abort: the checkout was already restored (the failed tree is in build/landing/)')
        if command(['git','rev-parse','HEAD'], root).decode().strip() != state.get('head', ''):
            raise ValueError('--abort: HEAD moved since the landing started; restore by hand')
        print('landing aborted: %d path(s) restored to HEAD (build/landing/restored.txt)' % restore_checkout(root, 'abort'))
        return
    if not args.message or not args.message.strip():
        p.error('--message is required and must not be empty')
    if not args.patches:
        p.error('at least one patch is required')
    if args.jobs < 1:
        p.error('--jobs must be positive')
    if command(['git','status','--porcelain','--untracked-files=normal'],root).strip():
        raise ValueError('landing requires a clean worktree/index')
    patches = [q.resolve() for q in args.patches]
    for q in patches:
        if not q.is_file():
            raise ValueError('missing patch')
    steps = []
    log_dir = root/'build/landing'
    log_dir.mkdir(parents=True, exist_ok=True)
    head = command(['git','rev-parse','HEAD'], root).decode().strip()
    try:
        landed = land(args, root, patches, steps, log_dir, head)
    except BaseException as exc:
        if args.keep_failed or command(['git','rev-parse','HEAD'], root).decode().strip() != head:
            raise
        n = restore_checkout(root, 'failure: %s' % (str(exc).splitlines() or [type(exc).__name__])[0][:200])
        print('LAND MAKE FAILED: the checkout is back at HEAD (%d path(s) restored; failed tree in '
              'build/landing/failed.diff)' % n, flush=True)
        raise
    if args.native_port_patch:
        import shutil
        shutil.rmtree(root/NATIVE_PORT_CLONE, ignore_errors=True)
    print('LAND MAKE PASS'+(' (proof rehearsal; no commit)' if args.no_commit else ' (one commit)'))
    return landed


def land(args, root, patches, steps, log_dir, head):
    def step(name, argv=None, action=None):
        start = time.monotonic(); cpu = resource.getrusage(resource.RUSAGE_CHILDREN); load = os.getloadavg()
        code = 0
        try:
            if action:
                action()
            else:
                with (log_dir/(name+'.log')).open('wb') as log:
                    code = subprocess.run(argv, cwd=root, stdout=log, stderr=subprocess.STDOUT).returncode
                if code:
                    raise ValueError('step failed: '+name+' (see build/landing/'+name+'.log)')
        except Exception:
            code = code or 1
            raise
        finally:
            after = resource.getrusage(resource.RUSAGE_CHILDREN)
            steps.append(dict(step=name, wall_seconds=time.monotonic()-start,
                              cpu_seconds=after.ru_utime+after.ru_stime-cpu.ru_utime-cpu.ru_stime,
                              returncode=code, load_start=list(load), load_end=list(os.getloadavg())))
            (log_dir/'timings.json').write_text(json.dumps(dict(steps=steps, complete=False, head=head, pid=os.getpid()),indent=2)+'\n')
    # Preconditions that need no applied tree run first: a port patch that does not apply fails in seconds.
    native_port = None
    if args.native_port_patch:
        def port_patch():
            nonlocal native_port
            native_port = native_port_clone(root, args.native_port_patch.resolve())
        step('native-port-patch', action=port_patch)
    # A later patch may depend on an earlier one.
    for i, patch in enumerate(patches):
        suffix = '' if len(patches)==1 else '_'+str(i+1)
        step('apply-check'+suffix, ['git','apply','--check',str(patch)])
        step('apply'+suffix, ['git','apply',str(patch)])
    step('scrub', action=lambda:scrub(root))
    step('debt', action=lambda:debt_scan(root, args.allow_debt))
    step('debt-baseline', [sys.executable, 'tools/lint/debt_check.py', '--check',
                           '--out', 'build/landing/readability-debt'])
    step('layout', ['python3','tools/source_layout.py','--root',str(root),'check'])
    step('registry', ['python3','tools/registry.py'])
    step('native-graph', ['python3','tools/gate/overlay_module_gate.py','--root',str(root),'--graph'])
    step('source-index', ['python3','tools/gen_src_index.py'])
    # Fail fast: about a minute cold, seconds warm, before the retail configure and build.
    native = {}
    step('native-check', action=lambda: native.update(result=native_check(
        root, args.jobs, args.require_native_check, args.allow_native_pin_drift, port=native_port)))
    step('configure', ['make','configure'])
    step('configure-mtime', action=lambda:acknowledge_configuration(root))
    if not args.incremental:
        step('clean', action=lambda:clean(root))
    step('build', ['make','-j'+str(args.jobs)])
    step('check', ['make','check'])
    if not args.allow_maspsx_only:
        def require():
            proof = json.loads((root/'build/check.json').read_text())
            if proof['assembler']['mode'] != 'genuine_aspsx_verified':
                raise ValueError('genuine ASPSX required; provision tools/setup.sh --psyq DIR')
        step('genuine', action=require)
    # The ownership check reports; only what ownership_stops names stops the landing (docs/CLOSURE.md).
    step('closure', action=lambda: closure_report(root))
    step('closure-gate', action=lambda: closure_gate(root))
    accounting(root, step)
    tests = ['tools.tests.test_mkbuild', 'tools.tests.test_land_make', 'tools.tests.test_make_negative',
             'tools.tests.test_compile_inputs', 'tools.build.tests.test_object_cache',
             'tools.tests.test_recipe_cache', 'tools.tests.test_configure_reads', 'tools.lint.test_closure_detect', 'tools.lint.test_closure',
             'tools.lint.test_closure_bootstrap', 'tools.lint.test_closure_v5', 'tools.lint.test_closure_v6',
             'tools.lint.test_closure_asm'] + args.test_module
    env = dict(os.environ, PYTHONPATH=os.pathsep.join(str(root/d) for d in ('tools', 'tools/tests', '.')),
               AZURE_OBJECT_CACHE='0', AZURE_COMPILE_LIMIT_ENABLED='0')
    def unit():
        with (log_dir/'unit.log').open('wb') as log:
            if subprocess.run([sys.executable,'-m','unittest',*tests], cwd=root, env=env, stdout=log, stderr=subprocess.STDOUT).returncode:
                raise ValueError('unit tests failed (see build/landing/unit.log)')
    step('unit', action=unit)
    step('final-scrub', action=lambda:scrub(root))
    # Accounting must not invalidate the checked source or image bytes.
    def freshness():
        import sys
        sys.path.insert(0,str(root/'tools'))
        from build.make_evidence import checked_receipt
        checked_receipt(root)
    step('final-proof', action=freshness)
    dirty = [os.fsdecode(n) for n in command(['git','diff','--name-only','-z','HEAD'],root).split(b'\0') if n]
    new = [os.fsdecode(n) for n in command(['git','ls-files','--others','--exclude-standard','-z'],root).split(b'\0') if n]
    staged = sorted(set(dirty+new))
    permitted = ('src/','include/','tools/','config/','docs/','ledger/','link/')  # link/ = byte maps / link lists
    if any(n not in ('Makefile','STATUS.md','.gitignore','.git-blame-ignore-revs','README.md','CONTRIBUTING.md') and not n.startswith(permitted) for n in staged):
        raise ValueError('unexpected changed path outside landing trees')
    if not args.no_commit:
        if not staged:
            raise ValueError('empty landing')
        step('stage', ['git','add','--',*staged])
        step('commit', ['git','commit','-m',args.message])
    # The landing has succeeded; its code map refresh is advisory and never fails it.
    started, cpu, load = time.monotonic(), resource.getrusage(resource.RUSAGE_CHILDREN), os.getloadavg()
    codemap = codemap_refresh(root)
    after = resource.getrusage(resource.RUSAGE_CHILDREN)
    steps.append(dict(step='codemap', wall_seconds=time.monotonic()-started,
                      cpu_seconds=after.ru_utime+after.ru_stime-cpu.ru_utime-cpu.ru_stime,
                      returncode=0, load_start=list(load), load_end=list(os.getloadavg()), result=codemap))
    record = dict(complete=True, committed=not args.no_commit, steps=steps, native_check=native.get('result'),
                  codemap=codemap,
                  patches=[dict(name=q.name,sha256=hashlib.sha256(q.read_bytes()).hexdigest()) for q in patches],
                  changed_files=staged)
    (log_dir/'timings.json').write_text(json.dumps(record,indent=2)+'\n')
    return record


if __name__ == '__main__':
    main()
