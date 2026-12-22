#!/usr/bin/env python3
"""Complete-TU object identity for a typed-field rewrite (no moves, no renames of files).

    snapshot  --edit FILE... [--header H...] --receipt R.jsonl   before the rewrite
    compare   --receipt R.jsonl [--results OUT.jsonl]               after the rewrite
    roundtrip --base REV --receipt R.jsonl [--results OUT.jsonl]    after the rewrite, for every src/ and include/
                                                                    file that differs from REV (see below)

The proof set is every registered physical TU whose preprocessor dependency closure contains an edited file:
the union of tools/layout_dependencies.consumer_paths (quoted includes) and a `clang -M` closure over every
physical TU (catches macro-selected includes).  Each TU is compiled at its registered recipe through
layout_compile_identity.capture_one (the LL7 identity primitive): raw object SHA-256 plus canonical assembly
and canonical object SHA-256.  A rewrite is accepted only when every TU is raw- and canonical-equal.

--ignore-local-labels (compare only) also accepts a TU whose raw object and canonical object are equal and
whose canonical assembly differs only in compiler-local `$L<n>` label numbering (structured control flow
can renumber labels without changing a byte).  Such TUs are reported as label_only; raw and canonical
object equality are still required.

--reloc-only (snapshot, compare, roundtrip; opt-in; owner ruling O4 of 12-21: "a relocation-only difference counts
as identical when the linked text is identical") adds two classes for a TU whose raw object differs:
  reloc_only   text, data, defined symbols and every relocation's section, offset and type are equal; only the
               symbol a relocation names, or the addend its field holds, differs.  Proven by reloc_masked_sha256
               (layout_compile_identity.relocation_view): every section's bytes with each relocated field zeroed
               (R_MIPS_32 all 32 bits, R_MIPS_26 the low 26, HI16/LO16/GPREL16 the low 16: these REL objects hold
               the addend in place), each relocation's (section, offset, type) and the defined symbols.
  reloc_added  the head only ADDS relocations (layout_compile_identity.relocation_added), e.g. a literal address
               now spelled by name: lui/addiu 0x800E/0 become %hi/%lo(table_page).  Every base relocation is still
               at the same (section, offset, type); each added one is HI16/LO16/32/26/GPREL16 inside text or data,
               an added HI16 comes with its LO16; sections and defined symbols are equal; the bytes are equal once
               the HEAD's relocation fields are masked on both sides (so the base's immediate there is masked).
Both hold for every production compile of the TU (a compile may also be byte-identical).  Anything else (a
relocation removed or retyped, a byte outside a relocated field, another relocation type, a RELA section) stays
changed.  The snapshot keeps every TU's objects in <receipt>.objects.json.gz (outside the receipt; ~0.5 KB per TU
gzipped) for reloc_added and --reloc-diff.  The classes are never counted as identical: the summary lists them
separately (reloc_only, reloc_only_count, reloc_added, reloc_added_count) and the exit status is 3 when they are
the only differences (1 as before when any TU changed or failed, 0 when every TU is identical or label_only).
The tool cannot see the link: it does not know what a new relocation resolves to, so the classes alone prove
nothing.  ACCEPTANCE RULE: a reloc_only or reloc_added TU counts as identical only when the exit status
is 3 (no TU changed) AND the image check of the same tree (make check: every image a full SHA-1 MATCH) passes,
which is what proves each new field resolves to the old constant; record that result beside the receipt.
The build-graph proof is not run while any TU is in these classes (it compares relocations and would fail).
--reloc-diff (implies --reloc-only; roundtrip passes it to both steps) adds reloc_diff to every TU that is not
identical in --results (reloc_only/reloc_added: one row per added relocation or changed site with the symbol now
there and the base's old field value; changed: the reason) and prints one line per reloc_only/reloc_added TU to
stderr.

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
sys.path[:0] = [str(TOOLS), str(HERE)]
import compile_memo  # noqa: E402
import tu_dependency_cache  # noqa: E402


def scan_one(args):
    """(unit, every other file under the root it reads, True when all of them are ordinary files a cache may digest)."""
    root, rel, recipe = args
    import layout_compile_identity as L
    root = Path(root).resolve()
    (root / 'build_ovl').mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='tu-mm-', dir=root / 'build_ovl') as td:
        with L.compilation_input(root, rel, recipe, Path(td)) as source:
            res = subprocess.run([*tu_dependency_cache.COMMAND, str(source)], cwd=root, capture_output=True, text=True)
        if res.returncode:
            raise ValueError('dependency scan failed: ' + rel + ': ' + res.stderr[-500:])
        deps, known = [], 'slus_unit' not in recipe
        for token in res.stdout.replace('\\\n', ' ').split(':', 1)[-1].split():
            p = Path(os.path.normpath(token))
            if not p.is_absolute(): p = root / p
            if p.is_relative_to(root) and not p.is_relative_to(td):
                deps.append(p.relative_to(root).as_posix())
                known &= deps[-1].startswith(('src/', 'include/')) and '\\' not in token and '$' not in token
            else:
                known = False
        # Generated partition fragments derive from these canonical parents.
        if 'slus_unit' in recipe:
            from slus_module_context import partition_context, source_path
            from source_layout import registry
            parents, owners, _ = partition_context(registry(root)[recipe['row_id']], root)
            inputs = {p['source'] for p in parents} | {m['source'] for m in owners}
            inputs.update(x['source'] for m in owners for x in m['members'])
            deps.extend(source_path(p, root).relative_to(root).as_posix() for p in inputs)
    return rel, sorted(set(deps) - {rel}), known


def _mm(args):
    """(unit, every other file under the root it reads)."""
    return scan_one(args)[:2]


def dependency_lists(root, physical, workers=6):
    """unit -> every file under the root it reads, for every physical TU (see tu_dependency_cache)."""
    def scan(units):
        if not units:
            return
        with ProcessPoolExecutor(max_workers=min(workers, len(units))) as ex:
            yield from ex.map(scan_one, [(str(root), p, physical[p]) for p in units],
                              chunksize=max(1, min(32, len(units) // (4 * workers))))
    return tu_dependency_cache.dependencies(root, sorted(physical), scan,
                                            never={p for p, r in physical.items() if 'slus_unit' in r})


def proof_sets(root, edited, physical, workers=6):
    """Per-path quoted and compiled dependency closures, with one dependency scan."""
    from layout_dependencies import consumer_paths, include_parents
    edited = set(edited)
    if not edited:
        return {}, {}
    parents = include_parents(root)
    quoted = {p: consumer_paths(root, {p}, parents=parents) & physical.keys() for p in edited}
    closure = {p: set() for p in edited}
    for rel, deps in dependency_lists(root, physical, workers).items():
        for p in edited & {rel, *deps}:
            closure[p].add(rel)
    return quoted, closure


def proof_set(root, edited, physical, workers=6):
    """Registered physical TUs that see any edited path."""
    by_quoted, by_compiled = proof_sets(root, edited, physical, workers)
    quoted = set().union(*by_quoted.values())
    closure = set().union(*by_compiled.values())
    return sorted(quoted | closure), sorted(quoted ^ closure)


def _capture(args):
    root, rel, recipe = args[:3]
    import layout_compile_identity as L
    try:
        if args[3:] and args[3]:
            return L.capture_one(root, rel, recipe, relocations=True, with_objects=True)
        return L.capture_one(root, rel, recipe)
    except Exception as exc:  # recorded, never silently passed
        return {'source': rel, 'error': str(exc)[-400:]}


def capture(root, tus, physical, workers, relocations=False):
    extra = (True,) if relocations else ()
    tasks = [(str(root), t, physical[t], *extra) for t in tus]
    if tasks and compile_memo.location():
        import layout_compile_identity as L
        L.production_recipes(root)                     # once, before the worker processes fork
        return compile_memo.captures(root, _capture, tasks, workers)
    with ProcessPoolExecutor(max_workers=workers) as ex:
        return list(ex.map(_capture, tasks))


def verdict(before, after, ignore_local_labels=False, reloc_only=False, objects=None):
    """Compare two capture records; return (record, accepted).  With reloc_only, a TU whose raw object differs is
    classed reloc_only (equal relocation-masked digests) or, given objects = (base objects, head objects) as
    capture_one(with_objects=True) keeps them, reloc_added; either way it stays NOT accepted (see the doc)."""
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
    if reloc_only and not accepted and not rec['raw_equal'] and 'error' not in rec:
        key, vkey = 'reloc_masked_sha256', 'variant_reloc_masked_sha256'
        if key not in before or key not in after:
            rec['error'] = 'receipt lacks ' + key + '; retake the snapshot with --reloc-only'
            return rec, False
        equal = before[key] is not None and before[key] == after[key]
        if 'variant_raw_sha256' in before or 'variant_raw_sha256' in after:
            vb, va = before.get(vkey), after.get(vkey)
            equal = equal and bool(vb) and vb == va and None not in vb.values()
        rec['reloc_view_equal'] = equal
        if equal:
            rec['reloc_only'] = True
        elif objects is not None:
            ok, rows = added_relocations(*objects)
            if ok:
                rec['reloc_added'] = True
            else:
                rec['reloc_added_refused'] = rows
        if rec.get('reloc_only') or rec.get('reloc_added'):
            rec['after_canonical_assembly_sha256'] = after['canonical_assembly_sha256']
            rec['after_canonical_object_sha256'] = after['canonical_object_sha256']
    return rec, accepted


def added_relocations(base, head):
    """(True, rows) when every production compile of a TU is byte-identical or relocation_added (at least one), else
    (False, reason); base/head: {'primary': object bytes, recipe id: object bytes} as capture_one keeps them."""
    import layout_compile_identity as L
    if not base or not head or sorted(base) != sorted(head):
        return False, 'objects missing or compiles differ'
    rows, added = [], False
    for k in sorted(base):
        if base[k] == head[k]:
            continue
        ok, got = L.relocation_added(base[k], head[k])
        if not ok:
            return False, '%s: %s' % (k, got)
        added = True
        if k == 'primary':
            rows = got
    return (True, rows) if added else (False, 'no compile differs')


def relocation_difference(before, after, limit=200):
    """Which relocations differ between two relocation_rows lists ([section, offset, type, symbol, field])."""
    if before is None or after is None:
        return {'kind': 'no_view', 'detail': 'an object has no relocation view (unparsed, RELA or an unknown type)'}
    sb = [tuple(r[:3]) for r in before]
    sa = [tuple(r[:3]) for r in after]
    if sb == sa:
        rows = [{'section': b[0], 'offset': '0x%X' % b[1], 'type': b[2], 'before': '%s field=0x%X' % (b[3], b[4]),
                 'after': '%s field=0x%X' % (a[3], a[4])} for b, a in zip(before, after) if b[3:] != a[3:]]
        return {'kind': 'symbols', 'count': len(rows), 'rows': rows[:limit]}
    at_b = {(r[0], r[1]): r for r in before}
    at_a = {(r[0], r[1]): r for r in after}
    def show(r):
        return '%s+0x%X type %d %s field=0x%X' % (r[0], r[1], r[2], r[3], r[4])
    added = [show(at_a[k]) for k in sorted(at_a.keys() - at_b.keys())]
    removed = [show(at_b[k]) for k in sorted(at_b.keys() - at_a.keys())]
    retyped = [show(at_b[k]) + ' -> type %d' % at_a[k][2] for k in sorted(at_a.keys() & at_b.keys())
               if at_a[k][2] != at_b[k][2]]
    return {'kind': 'sites', 'relocation_added': added[:limit], 'relocation_removed': removed[:limit],
            'relocation_retyped': retyped[:limit], 'counts': [len(added), len(removed), len(retyped)]}


def _objects_sidecar(receipt):
    return receipt.with_name(receipt.name + '.objects.json.gz')


def _encode_objects(objects):
    import base64
    return {k: base64.b64encode(v).decode() for k, v in (objects or {}).items()}


def _decode_objects(objects):
    import base64
    return {k: base64.b64decode(v) for k, v in (objects or {}).items()}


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


def readers_of_added(root, rev, workers):
    """(files under src/ and include/ that rev does not have, the physical TUs that read one of them in the tree as
    written).  Such a file is in no closure read at rev: a new header that answers an existing include before the old
    one does would leave its readers out of the proof set."""
    added = [l for l in _git(root, 'diff', '--name-only', '--no-renames', '--diff-filter=A', rev, '--', 'src',
                             'include').decode().splitlines() if l]
    if not added:
        return [], []
    import layout_compile_identity as L
    return added, proof_set(root, added, L.recipes(root)[0], workers)[0]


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
    common += ['--reloc-diff'] if args.reloc_diff else ['--reloc-only'] if args.reloc_only else []
    added, readers = readers_of_added(root, args.base, args.workers)
    with at_revision(root, args.base, args.receipt.with_name(args.receipt.name + '.patch')) as changed:
        if not changed:
            raise SystemExit('roundtrip: no src/ or include/ file differs from %s' % args.base)
        readers = [u for u in readers if u not in added]
        code = main(['snapshot', *common, '--edit', *changed] + (['--also-tu', *readers] if readers else []))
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
    ap.add_argument('--also-tu', nargs='*', default=[], help='snapshot: physical TUs to prove besides the closure')
    ap.add_argument('--receipt', type=Path, required=True)
    ap.add_argument('--results', type=Path)
    ap.add_argument('--workers', type=int, default=6)
    ap.add_argument('--proof', choices=('auto', 'tu', 'build-graph'), default='auto',
                    help='auto: build-graph when the root has a built tree, else tu')
    ap.add_argument('--ignore-local-labels', action='store_true',
                    help='compare: accept TUs whose objects are equal and whose assembly differs only in $L<n> numbering')
    ap.add_argument('--reloc-only', action='store_true',
                    help='snapshot/compare/roundtrip (O4): class TUs that differ only in relocations as reloc_only or '
                         'reloc_added (exit 3 when no TU changed); accept them only with a full image check MATCH')
    ap.add_argument('--reloc-diff', action='store_true',
                    help='implies --reloc-only; also show which relocations differ (in --results and on stderr)')
    args = ap.parse_args(argv)
    args.reloc_only = args.reloc_only or args.reloc_diff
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
            tus = sorted(set(tus) | set(args.also_tu))
        recs = capture(root, tus, physical, args.workers, args.reloc_only)
        args.receipt.parent.mkdir(parents=True, exist_ok=True)
        if args.reloc_only:
            import gzip
            kept = {r['source']: _encode_objects(r.pop('objects', None)) for r in recs}
            with gzip.open(_objects_sidecar(args.receipt), 'wt') as fh:
                json.dump(kept, fh, separators=(',', ':'))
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
    base_objects = None
    if args.reloc_only:
        import gzip
        if not _objects_sidecar(args.receipt).is_file():
            raise SystemExit('--reloc-only needs a snapshot taken with it (%s missing)' % _objects_sidecar(args.receipt))
        with gzip.open(_objects_sidecar(args.receipt), 'rt') as fh:
            base_objects = json.load(fh)
    after = {r['source']: r for r in capture(root, tus, physical, args.workers, args.reloc_only)}
    out, bad, relocated, added = [], [], [], []
    for b in before:
        a = after[b['source']]
        objects = None
        if base_objects is not None:
            objects = (_decode_objects(base_objects.get(b['source'])), a.pop('objects', None) or {})
        rec, accepted = verdict(b, a, args.ignore_local_labels, args.reloc_only, objects)
        if rec.get('reloc_only'):
            relocated.append(rec)
        elif rec.get('reloc_added'):
            added.append(rec)
        elif not accepted:
            bad.append(rec)
        if args.reloc_diff and not accepted and 'error' not in rec:
            import layout_compile_identity as L
            if rec.get('reloc_added'):
                rows = added_relocations(*objects)[1]
                rec['reloc_diff'] = {'kind': 'added', 'count': len(rows), 'rows': rows[:200]}
            else:
                pb, ph = objects[0].get('primary'), objects[1].get('primary')
                rec['reloc_diff'] = relocation_difference(L.relocation_rows(pb) if pb else None,
                                                          L.relocation_rows(ph) if ph else None)
                if rec.get('reloc_added_refused'):
                    rec['reloc_diff']['reloc_added_refused'] = rec['reloc_added_refused']
            d = rec['reloc_diff']
            if rec.get('reloc_only'):
                shown = ['%s+%s %s -> %s' % (r['section'], r['offset'], r['before'], r['after'])
                         for r in d.get('rows', [])]
            elif rec.get('reloc_added'):
                shown = ['%s+%s %s %s (field was %s, now %s)%s' % (r['section'], r['offset'], r['type'],
                                                                   r['symbol'], r['old_field'], r['new_field'],
                                                                   ' added' if r.get('added') else '')
                         for r in d['rows']]
            else:
                shown = None
            if shown is not None:
                print('%s %s: %s' % ('reloc_only' if rec.get('reloc_only') else 'reloc_added', b['source'],
                                     '; '.join(shown[:8]) + (' ...' if len(shown) > 8 else '')), file=sys.stderr)
        out.append(rec)
    graph_summary = None
    side = _sidecar(args.receipt)
    if not bad and not relocated and not added and side.is_file() and args.proof != 'tu':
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
    elif not bad and not relocated and not added and args.proof == 'build-graph':
        raise SystemExit('--proof build-graph needs a snapshot taken with it (%s missing)' % side)
    if args.results:
        rows = out + ([{'source': '<build-graph>', 'build_graph': graph_summary}] if graph_summary else [])
        args.results.write_text(''.join(json.dumps(r, sort_keys=True) + '\n' for r in rows))
    summary = {'tus': len(out),
               'identical': len(out) - len([b for b in bad if b['source'] != '<build-graph>'])
               - len(relocated) - len(added),
               'label_only': [r['source'] for r in out if r.get('label_only')][:50],
               'changed_or_error': [r['source'] for r in bad][:50],
               'build_graph': None if graph_summary is None else
               {k: graph_summary[k] for k in ('verdict', 'counts', 'recipes', 'images', 'seconds')}}
    if args.reloc_only:
        summary['reloc_only_count'] = len(relocated)
        summary['reloc_only'] = [r['source'] for r in relocated][:50]
        summary['reloc_added_count'] = len(added)
        summary['reloc_added'] = [r['source'] for r in added][:50]
        if (relocated or added) and not bad:
            summary['reloc_acceptance'] = 'needs rcheck of this tree: full SHA-1 MATCH (O4); exit 3'
    print(json.dumps(summary))
    return 1 if bad else 3 if (relocated or added) else 0


if __name__ == '__main__':
    sys.exit(main())
