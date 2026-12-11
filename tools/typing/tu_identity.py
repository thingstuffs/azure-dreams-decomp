#!/usr/bin/env python3
"""Complete-TU object identity for a typed-field rewrite (no moves, no renames of files).

    snapshot  --edit FILE... [--header H...] --receipt R.jsonl   before the rewrite
    compare   --receipt R.jsonl [--results OUT.jsonl]               after the rewrite
    roundtrip --base REV --receipt R.jsonl [--results OUT.jsonl]    after the rewrite, for every src/ and include/
                                                                    file that differs from REV (see below)

The proof set is every registered physical TU whose preprocessor dependency closure contains an edited file:
the union of tools/layout_dependencies.consumer_paths (quoted includes) and a `clang -MM` closure over every
physical TU (catches macro-selected includes).  Each TU is compiled at its registered recipe through
layout_compile_identity.capture_one (the LL7 identity primitive): raw object SHA-256 plus canonical assembly
and canonical object SHA-256.  A rewrite is accepted only when every TU is raw- and canonical-equal.

--ignore-local-labels (compare only) also accepts a TU whose raw object and canonical object are equal and
whose canonical assembly differs only in compiler-local `$L<n>` label numbering (structured control flow
can renumber labels without changing a byte).  Such TUs are reported as label_only; raw and canonical
object equality are still required.

--proof build-graph (the default when the root has a built tree: build/.state/index.json + build/obj)
adds the build-graph proof after the TU filter passes: tools/build/affected.py compiles every
production recipe whose closure contains an edited file (placement copies and SLUS partitions included)
at its production args, compares raw objects and relocations with the root's pre-edit build/obj and
relinks every image with a changed object.  The snapshot records the pre-edit sha of each --edit file
(<receipt>.base.json) so the baseline objects are checked against the text they were built from.
--proof tu keeps the standalone-capture proof only.

roundtrip (for a batch already written, with no snapshot taken before it): the working tree's src/ and include/
changes against REV are reverse-applied (git apply -R of the diff, kept beside the receipt as R.jsonl.patch), the
snapshot is taken over the changed files, the diff is applied again, and then the compare runs.  git apply writes
the files it touches with the process umask, which differs from the modes the tree was checked out with, so a
hash over (mode, path, content) such as the remote proof's tree hash would name another tree afterwards: every
touched file gets its mode bits and times back, and the roundtrip fails loudly if any touched file's content or
mode is not what it was before.  Untracked files under src/ or include/ are refused (the snapshot would see them).
Only src/ and include/ go back to REV: ledger/layout_inline.jsonl (merged units' member extents) stays as it is.  If
the run is killed between the two applies, the tree stays at REV: `git apply --binary R.jsonl.patch` restores it.
"""
from __future__ import annotations

import argparse
from concurrent.futures import ProcessPoolExecutor
import contextlib
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
TOOLS = HERE.parent
sys.path[:0] = [str(TOOLS)]


def _mm(args):
    root, rel, recipe = args
    import layout_compile_identity as L
    root = Path(root).resolve()
    (root / 'build_ovl').mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='tu-mm-', dir=root / 'build_ovl') as td:
        with L.compilation_input(root, rel, recipe, Path(td)) as source:
            res = subprocess.run(['clang', '--target=mipsel-unknown-none', '-w', '-MM', '-I', 'include', str(source)],
                                 cwd=root, capture_output=True, text=True)
        if res.returncode:
            raise ValueError('dependency scan failed: ' + rel + ': ' + res.stderr[-500:])
        deps = []
        for token in res.stdout.replace('\\\n', ' ').split(':', 1)[-1].split():
            p = Path(os.path.normpath(token))
            if not p.is_absolute(): p = root / p
            if p.is_relative_to(root) and not p.is_relative_to(td):
                deps.append(p.relative_to(root).as_posix())
        # Generated partition fragments derive from these canonical parents.
        if 'slus_unit' in recipe:
            from slus_module_context import partition_context, source_path
            from source_layout import registry
            parents, owners, _ = partition_context(registry(root)[recipe['row_id']], root)
            inputs = {p['source'] for p in parents} | {m['source'] for m in owners}
            inputs.update(x['source'] for m in owners for x in m['members'])
            deps.extend(source_path(p, root).relative_to(root).as_posix() for p in inputs)
    return rel, sorted(set(deps) - {rel})


def proof_sets(root, edited, physical, workers=6):
    """Per-path quoted and compiled dependency closures, with one dependency scan."""
    from layout_dependencies import consumer_paths, include_parents
    edited = set(edited)
    if not edited:
        return {}, {}
    parents = include_parents(root)
    quoted = {p: consumer_paths(root, {p}, parents=parents) & physical.keys() for p in edited}
    closure = {p: set() for p in edited}
    with ProcessPoolExecutor(max_workers=workers) as ex:
        for rel, deps in ex.map(_mm, [(str(root), p, physical[p]) for p in sorted(physical)], chunksize=32):
            paths = {os.path.normpath(d) for d in deps}
            for p in edited & (paths | {rel}):
                closure[p].add(rel)
    return quoted, closure


def proof_set(root, edited, physical, workers=6):
    """Registered physical TUs that see any edited path."""
    by_quoted, by_compiled = proof_sets(root, edited, physical, workers)
    quoted = set().union(*by_quoted.values())
    closure = set().union(*by_compiled.values())
    return sorted(quoted | closure), sorted(quoted ^ closure)


def _capture(args):
    root, rel, recipe = args
    import layout_compile_identity as L
    try:
        return L.capture_one(root, rel, recipe)
    except Exception as exc:  # recorded, never silently passed
        return {'source': rel, 'error': str(exc)[-400:]}


def capture(root, tus, physical, workers):
    with ProcessPoolExecutor(max_workers=workers) as ex:
        return list(ex.map(_capture, [(str(root), t, physical[t]) for t in tus]))


def verdict(before, after, ignore_local_labels=False):
    """Compare two capture records; return (record, accepted)."""
    rec = {'source': before['source']}
    if 'error' in after or 'error' in before:
        rec['error'] = after.get('error') or before.get('error')
        return rec, False
    rec['raw_equal'] = after['raw_sha256'] == before['raw_sha256']
    variants = 'variant_raw_sha256'
    if variants in before or variants in after:
        rec['variant_raw_equal'] = before.get(variants) == after.get(variants)
        rec['raw_equal'] &= rec['variant_raw_equal']
    rec['canonical_assembly_equal'] = after['canonical_assembly_sha256'] == before['canonical_assembly_sha256']
    rec['canonical_object_equal'] = after['canonical_object_sha256'] == before['canonical_object_sha256']
    rec['after_raw_sha256'] = after['raw_sha256']
    accepted = rec['raw_equal'] and rec['canonical_object_equal'] and rec['canonical_assembly_equal']
    if ignore_local_labels and not accepted and rec['raw_equal'] and rec['canonical_object_equal']:
        key = 'label_normalized_assembly_sha256'
        if key not in before or key not in after:
            rec['error'] = 'receipt lacks ' + key + '; retake the snapshot'
            return rec, False
        if before[key] == after[key]:
            rec['label_only'] = True
            rec['after_canonical_assembly_sha256'] = after['canonical_assembly_sha256']
            rec['after_canonical_object_sha256'] = after['canonical_object_sha256']
            accepted = True
    return rec, accepted


def _build_graph_ready(root):
    return (root / 'build/.state/index.json').is_file() and (root / 'build/obj').is_dir()


def _proof_mode(args, root):
    if args.proof != 'auto':
        return args.proof
    if _build_graph_ready(root):
        return 'build-graph'
    print('tu_identity: no built tree in %s; proof falls back to standalone TU capture' % root, file=sys.stderr)
    return 'tu'


def _sidecar(receipt):
    return receipt.with_name(receipt.name + '.base.json')


def build_graph_proof(root, edited, known, workers):
    """affected.prove over the edit set; returns (report, accepted)."""
    import importlib.util
    spec = importlib.util.spec_from_file_location('tools_build_affected', TOOLS / 'build/affected.py')
    AF = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(AF)
    report = AF.prove(root, sorted(edited), root, workers=min(max(workers, 1), 8), known=known,
                      log=lambda m: print('build-graph ' + m, file=sys.stderr, flush=True))
    for line in AF.summary(report):
        print('build-graph ' + line, file=sys.stderr)
    return report, report['verdict'] == 'PASS'


def _git(root, *argv, data=None):
    return subprocess.run(['git', *argv], cwd=root, input=data, capture_output=True, check=True).stdout


def _file_state(path):
    """(mode bits, atime_ns, mtime_ns, sha1 of the content) of an existing file."""
    st = os.lstat(path)
    return st.st_mode & 0o7777, st.st_atime_ns, st.st_mtime_ns, hashlib.sha1(Path(path).read_bytes()).hexdigest()


@contextlib.contextmanager
def at_revision(root, rev, patch_path, paths=('src', 'include')):
    """The working tree's files under paths as they are at rev, for the duration of the block (yields the changed
    paths); afterwards the change is applied again and every touched file has its content, mode bits and times
    back.  Raises before touching anything when an untracked file stands under paths, and after restoring when a
    touched file differs from what it was (content, mode, presence)."""
    root = Path(root)
    untracked = [l[3:] for l in _git(root, 'status', '--porcelain', '--untracked-files=all', '--', *paths)
                 .decode().splitlines() if l.startswith('??')]
    if untracked:
        raise SystemExit('roundtrip: untracked files under %s (first %s): commit or remove them first'
                         % ('/'.join(paths), untracked[0]))
    changed = [l for l in _git(root, 'diff', '--name-only', '--no-renames', rev, '--', *paths).decode().splitlines() if l]
    patch = _git(root, 'diff', '--full-index', '--binary', '--no-renames', rev, '--', *paths)
    patch_path = Path(patch_path)
    patch_path.write_bytes(patch)
    before = {rel: _file_state(root / rel) for rel in changed if (root / rel).is_file()}
    if patch:
        _git(root, 'apply', '-R', '--binary', str(patch_path.resolve()))
    try:
        yield changed
    finally:
        if patch:
            try:
                _git(root, 'apply', '--binary', str(patch_path.resolve()))
            except subprocess.CalledProcessError as exc:
                raise SystemExit('roundtrip: re-applying %s failed (%s): the tree stays at %s for src/ and include/; '
                                 'restore it with `git apply --binary %s`'
                                 % (patch_path, exc.stderr.decode(errors='replace').strip()[-300:], rev,
                                    patch_path.resolve())) from None
        wrong = []
        for rel in changed:
            path = root / rel
            if rel not in before:
                if path.exists():
                    wrong.append(rel + ' (was absent)')
                continue
            mode, atime, mtime, digest = before[rel]
            if not path.is_file():
                wrong.append(rel + ' (missing)')
                continue
            os.chmod(path, mode)
            os.utime(path, ns=(atime, mtime))
            if _file_state(path)[3] != digest:
                wrong.append(rel + ' (content)')
        if wrong:
            raise SystemExit('roundtrip: the tree is not what it was after re-applying %s: %s'
                             % (patch_path, ', '.join(wrong[:10])))


def roundtrip(args, root):
    """snapshot at --base over the files that differ from it, the tree restored, then compare (see the doc)."""
    import signal

    def _term(signum, frame):              # unwind through at_revision's restore
        raise SystemExit(128 + signum)
    signal.signal(signal.SIGTERM, _term)
    if args.receipt.exists():
        raise SystemExit('receipt exists: %s' % args.receipt)
    args.receipt.parent.mkdir(parents=True, exist_ok=True)
    common = ['--root', str(root), '--receipt', str(args.receipt), '--workers', str(args.workers),
              '--proof', args.proof]
    with at_revision(root, args.base, args.receipt.with_name(args.receipt.name + '.patch')) as changed:
        if not changed:
            raise SystemExit('roundtrip: no src/ or include/ file differs from %s' % args.base)
        code = main(['snapshot', *common, '--edit', *changed])
    if code:
        return code
    return main(['compare', *common] + (['--results', str(args.results)] if args.results else []) +
                (['--ignore-local-labels'] if args.ignore_local_labels else []))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('mode', choices=('snapshot', 'compare', 'roundtrip'))
    ap.add_argument('--base', help='roundtrip: the revision the working tree\'s src/ and include/ changes are against')
    ap.add_argument('--root', type=Path, default=TOOLS.parent)
    ap.add_argument('--edit', nargs='*', default=[])
    ap.add_argument('--tu', nargs='*', default=[], help='explicit physical TUs (skip closure discovery)')
    ap.add_argument('--receipt', type=Path, required=True)
    ap.add_argument('--results', type=Path)
    ap.add_argument('--workers', type=int, default=6)
    ap.add_argument('--proof', choices=('auto', 'tu', 'build-graph'), default='auto',
                    help='auto: build-graph when the root has a built tree, else tu')
    ap.add_argument('--ignore-local-labels', action='store_true',
                    help='compare: accept TUs whose objects are equal and whose assembly differs only in $L<n> numbering')
    args = ap.parse_args(argv)
    root = args.root.resolve()
    if args.mode == 'roundtrip':
        if not args.base:
            ap.error('roundtrip needs --base REV')
        return roundtrip(args, root)
    import layout_compile_identity as L
    physical, _members = L.recipes(root)
    if args.mode == 'snapshot':
        if args.receipt.exists():
            raise SystemExit('receipt exists: %s' % args.receipt)
        if args.tu:
            tus, diff = sorted(args.tu), []
        else:
            tus, diff = proof_set(root, args.edit, physical, args.workers)
        recs = capture(root, tus, physical, args.workers)
        args.receipt.parent.mkdir(parents=True, exist_ok=True)
        if _proof_mode(args, root) == 'build-graph':
            import hashlib
            known = {e: hashlib.sha256((root / e).read_bytes()).hexdigest() for e in args.edit if (root / e).is_file()}
            _sidecar(args.receipt).write_text(json.dumps({'proof': 'build-graph', 'edited_sha256': known},
                                                         indent=1, sort_keys=True) + '\n')
        with open(args.receipt, 'w') as fh:
            for r in recs:
                r['edited'] = sorted(args.edit)
                fh.write(json.dumps(r, sort_keys=True) + '\n')
        errs = [r for r in recs if 'error' in r]
        print(json.dumps({'tus': len(recs), 'errors': len(errs), 'closure_only_or_quoted_only': diff[:20]}))
        return 1 if errs else 0
    before = [json.loads(l) for l in args.receipt.read_text().splitlines() if l.strip()]
    tus = [r['source'] for r in before]
    after = {r['source']: r for r in capture(root, tus, physical, args.workers)}
    out, bad = [], []
    for b in before:
        rec, accepted = verdict(b, after[b['source']], args.ignore_local_labels)
        if not accepted:
            bad.append(rec)
        out.append(rec)
    graph_summary = None
    side = _sidecar(args.receipt)
    if not bad and side.is_file() and args.proof != 'tu':
        meta = json.loads(side.read_text())
        edited = sorted(set(meta['edited_sha256']) | {e for r in before for e in r.get('edited', [])})
        report, accepted = build_graph_proof(root, edited, meta['edited_sha256'], args.workers)
        graph_summary = {'verdict': report['verdict'], 'counts': report.get('counts', {}),
                         'recipes': len(report['scope']['recipes']) + len(report['scope']['slus_recipes']),
                         'images': len(report['scope']['images']), 'seconds': report.get('seconds'),
                         'not_pass': {k: v for k, v in report['recipes'].items() if v['verdict'] != 'PASS'},
                         'images_not_pass': {k: v for k, v in report['images'].items() if v['verdict'] != 'PASS'},
                         'error': report.get('error')}
        if not accepted:
            bad.append({'source': '<build-graph>', 'verdict': report['verdict']})
    elif not bad and args.proof == 'build-graph':
        raise SystemExit('--proof build-graph needs a snapshot taken with it (%s missing)' % side)
    if args.results:
        rows = out + ([{'source': '<build-graph>', 'build_graph': graph_summary}] if graph_summary else [])
        args.results.write_text(''.join(json.dumps(r, sort_keys=True) + '\n' for r in rows))
    print(json.dumps({'tus': len(out), 'identical': len(out) - len([b for b in bad if b['source'] != '<build-graph>']),
                      'label_only': [r['source'] for r in out if r.get('label_only')][:50],
                      'changed_or_error': [r['source'] for r in bad][:50],
                      'build_graph': None if graph_summary is None else
                      {k: graph_summary[k] for k in ('verdict', 'counts', 'recipes', 'images', 'seconds')}}))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
