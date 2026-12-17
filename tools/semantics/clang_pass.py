#!/usr/bin/env python3
"""Report-only clang semantic pass: clang -fsyntax-only -m32 over every registered TU.

    clang_pass.py [--port PORT] [--jobs 8] [--only TU ...] [--check | --write-baseline]

Uses the native lint census flags (lint_build.native_flags, without its gcc -W selection) and the warning set
below, which asks for diagnostics whose meaning depends on the compiler or is undefined: unsequenced side
effects, shifts out of range, uninitialized reads, tautological compares (`(x | 0x2000) != 0`), constant
conversion, division by zero, array bounds, missing returns and the like.  Every warning clang prints in a game
file (src/, include/) is a finding unless its class is in COVERED, the type-conversion and K&R classes the gcc
census (tools/lint/lint_build.py) or other ratchets already own.  Clang prints subgroup tags
(-Wtautological-bitwise-compare under -Wtautological-compare), so findings are never filtered by the requested
flag names.

Outputs in --out: clang_findings.tsv (one row per distinct site: class, file, line, column, function, TUs,
message), clang_failures.tsv (TUs clang cannot compile) and clang_counts.tsv.  The baseline
(tools/semantics/baselines/clang_semantic.tsv) keys a site by (class, file, function, message) with its site
count; a TU that fails to compile is a `compile-failure` row.  --check exits 1 when a key has more sites than the
baseline records, or a TU newly fails.  The pass never fails on existing sites.
"""
from __future__ import annotations

import argparse
import collections
import re
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import sem_common as common  # noqa: E402

NAME = 'clang_semantic'
WARNINGS = (
    '-Wunsequenced', '-Wshift-count-overflow', '-Wshift-count-negative', '-Wshift-negative-value',
    '-Wsometimes-uninitialized', '-Wconditional-uninitialized', '-Wuninitialized',
    '-Wtautological-constant-out-of-range-compare', '-Wtautological-compare', '-Wconstant-conversion',
    '-Wdivision-by-zero', '-Wchar-subscripts', '-Wformat', '-Wvarargs', '-Warray-bounds',
    '-Wsizeof-array-argument', '-Wcomma', '-Wbitfield-constant-conversion', '-Wreturn-type',
    '-Wshift-op-parentheses',
)
# Classes other ratchets own (lint_build's gcc census, the K&R prototype debt) or that say nothing about
# semantics; they are counted in clang_counts.tsv but are not findings.
COVERED = frozenset({
    '-Wincompatible-pointer-types', '-Wint-conversion', '-Wdeprecated-non-prototype', '-Wpointer-sign',
    '-Wincompatible-function-pointer-types', '-Wpointer-to-int-cast', '-Wint-to-pointer-cast',
    '-Wcompare-distinct-pointer-types', '-Wimplicit-function-declaration', '-Wpointer-integer-compare',
    '-Wint-to-void-pointer-cast', '-Wvoid-pointer-to-int-cast', '-Wincompatible-pointer-types-discards-qualifiers',
    '-Wmacro-redefined', '-Wignored-attributes', '-Wc23-extensions', '-Wcomment',
})
LOCATION = re.compile(r'^(.+?):(\d+):(\d+): (warning|error|fatal error): (.*?)(?: \[(-W[^\],]+)[^\]]*\])?$')
KEY = ('class', 'file', 'function', 'message')
FIELDS = ('class', 'file', 'line', 'column', 'function', 'tus', 'message')


def parse(log, root, tu):
    """[(severity, class, file, line, column, message)] of a clang stderr log, game files only."""
    out = []
    for line in log.splitlines():
        match = LOCATION.match(line)
        if not match:
            continue
        file, row, column, severity, message, tag = match.groups()
        file = common.sanitize(file, root)
        out.append((severity, tag or ('untagged' if severity == 'warning' else 'error'), file, int(row),
                    int(column), common.sanitize(message, root)))
    return out


def findings(results, root, sources):
    """(rows, counts, failures) from [(tu, returncode, log)]."""
    sites = collections.OrderedDict()
    counts = collections.Counter()
    failures = []
    for tu, code, log in results:
        diagnostics = parse(log, root, tu)
        if code:
            first = next((f'{d[2]}:{d[3]}: {d[5]}' for d in diagnostics if d[0] != 'warning'), '(no diagnostic)')
            failures.append(dict(tu=tu, first_error=first))
        for severity, tag, file, line, column, message in diagnostics:
            if severity != 'warning' or not file.startswith(('src/', 'include/')):
                continue
            key = (tag, file, line, column)
            if key not in sites:
                counts[tag] += 1
                sites[key] = [set(), message]
            sites[key][0].add(tu)
    rows = []
    for (tag, file, line, column), (tus, message) in sorted(sites.items()):
        if tag in COVERED:
            continue
        rows.append(dict({'class': tag}, file=file, line=line, column=column,
                         function=sources.function_at(file, line, column), tus=len(tus), message=message))
    return rows, counts, failures


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    common.add_common_arguments(parser, NAME, needs_port=True)
    parser.add_argument('--cc', default='clang')
    parser.add_argument('--jobs', type=int, default=8)
    parser.add_argument('--only', nargs='+', help='registered TUs (a partial run cannot check or write a baseline)')
    args = parser.parse_args(argv)
    if args.only and (args.check or args.write_baseline):
        parser.error('--only cannot check or write a baseline')
    if not args.port:
        parser.error('--port (or $PORT) is required')
    root = args.root.resolve()
    started = time.time()
    version = subprocess.check_output([args.cc, '--version'], text=True).splitlines()[0]
    flags, units = common.compile_setup(root, args.port, version)
    selected = sorted(args.only) if args.only else sorted(units)
    out = common.prepare_out(args.out)
    command = common.nice([args.cc, '-m32', *flags, '-fsyntax-only', *WARNINGS])

    def one(tu):
        result = subprocess.run([*command, tu], cwd=root, env=common.ENVIRONMENT, capture_output=True, text=True)
        return tu, result.returncode, result.stderr

    results = list(common.run_parallel(one, selected, args.jobs, NAME))
    rows, counts, failures = findings(results, root, common.Sources(root))
    common.write_tsv(out / 'clang_findings.tsv', FIELDS, rows)
    common.write_tsv(out / 'clang_failures.tsv', ('tu', 'first_error'), failures)
    common.write_tsv(out / 'clang_counts.tsv', ('class', 'sites', 'finding'),
                     [dict({'class': t}, sites=n, finding='no' if t in COVERED else 'yes')
                      for t, n in sorted(counts.items(), key=lambda kv: (-kv[1], kv[0]))])
    by_class = collections.Counter(r['class'] for r in rows)
    print(f'{NAME}: {len(selected)} TUs in {time.time() - started:.0f}s, {len(failures)} failed; '
          f'{len(rows)} finding sites (' + ', '.join(f'{t} {n}' for t, n in by_class.most_common()) + ')')
    covered = sum(n for t, n in counts.items() if t in COVERED)
    print(f'not findings: {covered} sites in {sum(1 for t in counts if t in COVERED)} classes other ratchets own')
    gated = rows + [dict({'class': 'compile-failure'}, file=f['tu'], function='', message='', line='')
                    for f in failures]
    return common.finish(args, NAME, gated, KEY, notes=[f'compiler: {version}'])


if __name__ == '__main__':
    sys.exit(main())
