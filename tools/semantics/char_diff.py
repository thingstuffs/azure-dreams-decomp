#!/usr/bin/env python3
"""Report-only plain-char differential: which functions change meaning with the signedness of plain `char`.

    char_diff.py [--port PORT] [--jobs 8] [--only TU ...] [--check | --write-baseline]

MIPS and x86 make plain `char` signed; ARM and PowerPC hosts make it unsigned.  Every registered TU is compiled
twice with clang -m32 -O1 -S (the native lint census flags, -fsigned-char replaced by each mode): once with
-fsigned-char and once with -funsigned-char.  The assembly is split per function (each function label up to the
next) and hashed; a function whose hash differs reads a plain char somewhere it matters (a compare, an
extension, a shift).  Granularity is (TU, function): open the function and look for its plain-char reads.

Outputs in --out: char_diff.tsv (TU, function per differing function) and char_failures.tsv (TUs clang cannot
compile).  The baseline (tools/semantics/baselines/char_diff.tsv) keys a site by (file, function); a TU that does
not compile is a `compile-failure` row with no function.  --check fails on a differing function or failing TU
the baseline does not hold.  A full run is about 12,000 compiles: several minutes at 8 jobs.
"""
from __future__ import annotations

import argparse
import hashlib
import re
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import sem_common as common  # noqa: E402

NAME = 'char_diff'
KEY = ('file', 'function')
FIELDS = ('file', 'function')
LABEL = re.compile(r'^([A-Za-z_][\w.$]*):')
MODES = ('-fsigned-char', '-funsigned-char')


def function_hashes(asm):
    """{function label: sha1 of its body lines} of clang assembly; local .L labels and file metadata ignored."""
    out, current, body = {}, None, []
    for line in asm.splitlines():
        match = LABEL.match(line)
        if match and not line.startswith('.L'):
            if current:
                out[current] = hashlib.sha1('\n'.join(body).encode()).hexdigest()
            current, body = match.group(1), []
        elif current and not line.lstrip().startswith(('.file', '.ident', '#', '.addrsig')):
            body.append(line)
    if current:
        out[current] = hashlib.sha1('\n'.join(body).encode()).hexdigest()
    return out


def differing(signed, unsigned):
    return sorted(k for k in signed.keys() | unsigned.keys() if signed.get(k) != unsigned.get(k))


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
    flags = [f for f in flags if f not in ('-g', *MODES)]
    selected = sorted(args.only) if args.only else sorted(units)

    def one(tu):
        hashes = []
        for mode in MODES:
            result = subprocess.run(common.nice([args.cc, '-m32', *flags, '-w', mode, '-S', '-o', '-', tu]),
                                    cwd=root, env=common.ENVIRONMENT, capture_output=True, text=True)
            if result.returncode:
                first = next((line for line in result.stderr.splitlines() if ' error: ' in line), '(no diagnostic)')
                return tu, None, common.sanitize(first, root)
            hashes.append(function_hashes(result.stdout))
        return tu, differing(*hashes), ''

    rows, failures = [], []
    for tu, functions, error in common.run_parallel(one, selected, args.jobs, NAME):
        if functions is None:
            failures.append(dict(tu=tu, first_error=error))
        else:
            rows += [dict(file=tu, function=f) for f in functions]
    out = common.prepare_out(args.out)
    common.write_tsv(out / 'char_diff.tsv', FIELDS, rows)
    common.write_tsv(out / 'char_failures.tsv', ('tu', 'first_error'), failures)
    print(f'{NAME}: {len(selected)} TUs in {time.time() - started:.0f}s, {len(failures)} failed; '
          f'{len(rows)} functions differ in {len({r["file"] for r in rows})} TUs')
    for row in rows:
        print(f"differs {row['file']} {row['function']}")
    gated = rows + [dict(file=f['tu'], function='compile-failure') for f in failures]
    return common.finish(args, NAME, gated, KEY, notes=[f'compiler: {version}'])


if __name__ == '__main__':
    sys.exit(main())
