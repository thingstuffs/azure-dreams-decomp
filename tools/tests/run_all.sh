#!/usr/bin/env bash
# Run every tool test of the tree, one process per file; print one line per failing file.
#
#   tools/tests/run_all.sh [-j JOBS] [-o DIR] [FILE ...]
#
# Files: every tracked test_*.py or *_test.py under tools/, or the FILEs named. tools/maspsx/aspsx/ is left out: its
# tests came with the vendored assembler front end and need the original assembler under an emulator.
# A test whose input is absent (toolchain, disc, capstone, a generated view) skips with the reason; it does not fail.
#
# tools/tests/known_failures.tsv lists what is accepted: file, kind, reason, owner. Kind "known" is a failure that is
# reported but does not fail the run; kind "no-tests" is a file with a test's name that holds none. A listed file that
# passes is reported as STALE: take its line out.
#
# -o DIR keeps the full output of each file (DIR/log) and the results with their times (DIR/result.txt).
# Exit status: 0 when nothing fails outside the list and no tracked file changed, 1 otherwise, 2 for a usage error.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$ROOT"
JOBS=8 OUT=
while getopts 'j:o:h' opt; do
  case $opt in
    j) JOBS=$OPTARG;;
    o) OUT=$OPTARG;;
    h) sed -n '2,/^set /{/^set /!s/^# \{0,1\}//p}' "${BASH_SOURCE[0]}"; exit 0;;
    *) exit 2;;
  esac
done
shift $((OPTIND - 1))
PY="$ROOT/.venv/bin/python"
"$PY" -c 'import pytest' 2>/dev/null || { echo "pytest is needed in .venv: run tools/setup.sh" >&2; exit 2; }
SCRATCH="$(mktemp -d)"
trap 'rm -rf "$SCRATCH"' EXIT
if [ -z "$OUT" ]; then OUT="$SCRATCH/out"; fi
mkdir -p "$OUT/log" "$SCRATCH/tmp" "$SCRATCH/lib"
# capstone is optional: when only the system's python3 has it, lend that one package to the tests.
if ! "$PY" -c 'import capstone' 2>/dev/null; then
  CAPSTONE="$(python3 -c 'import capstone, os; print(os.path.dirname(capstone.__file__))' 2>/dev/null || true)"
  if [ -n "$CAPSTONE" ]; then
    ln -s "$CAPSTONE" "$SCRATCH/lib/capstone"
    export PYTHONPATH="$SCRATCH/lib${PYTHONPATH:+:$PYTHONPATH}"
  fi
fi
OUT="$(cd "$OUT" && pwd)"
if [ $# -gt 0 ]; then
  printf '%s\n' "$@"
else
  git ls-files -- tools | grep -E '(^|/)(test_[^/]*|[^/]*_test)\.py$' | grep -v '^tools/maspsx/aspsx/'
fi > "$SCRATCH/files"
git status --porcelain > "$SCRATCH/before"

run_one() {
  local file=$1 rc=0 log start=$EPOCHREALTIME
  log="$OUT/log/$(tr / _ <<< "${file%.py}").txt"
  timeout "${TEST_TIMEOUT:-120}" "$PY" -m pytest -q --no-header -p no:cacheprovider -rfEs "$file" > "$log" 2>&1 || rc=$?
  printf '%s\t%d\t%s\t%s\n' "$rc" $(( (${EPOCHREALTIME/./} - ${start/./}) / 1000000 )) "$file" "$(tail -1 "$log" | cut -c1-100)"
}
export -f run_one
export OUT PY TMPDIR="$SCRATCH/tmp" PYTHONDONTWRITEBYTECODE=1
SECONDS=0
xargs -P "$JOBS" -I{} nice -n 10 bash -c 'run_one "$1"' _ {} < "$SCRATCH/files" > "$OUT/result.txt"
took=$SECONDS
git status --porcelain > "$SCRATCH/after"

"$PY" - "$OUT" "$SCRATCH" "$took" <<'PY'
import collections
import re
import sys
from pathlib import Path

out, scratch, took = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3]
known = {}
for line in Path('tools/tests/known_failures.tsv').read_text().splitlines():
    if line.strip() and not line.startswith('#'):
        name, kind, reason, owner = line.split('\t')
        known[name] = (kind, reason, owner)
wanted = (scratch / 'files').read_text().split()
results = {}
for line in (out / 'result.txt').read_text().splitlines():
    rc, _seconds, name, last = line.split('\t')
    results[name] = (int(rc), last)
bad = accepted = 0
for name in sorted(wanted):
    rc, last = results.get(name, (-1, 'no result'))
    log = out / 'log' / (name[:-3].replace('/', '_') + '.txt')
    # pytest exits 5 when it collects no test, which is also how a file whose import skips ends.
    ok = rc == 0 or (rc == 5 and 'skipped' in last)
    kind, reason, owner = known.get(name, (None, None, None))
    if ok:
        if kind and not re.search(r'\d skipped', last):
            print(f'STALE    {name}: passes now, take it out of the list')
    elif (kind == 'no-tests' and rc == 5) or (kind == 'known' and rc not in (5, -1)):
        accepted += 1
        if kind == 'known':
            print(f'KNOWN    {name}: {reason} ({owner})')
    else:
        bad += 1
        print(f'FAIL     {name}: ' + ('stopped at the time limit' if rc == 124 else 'holds no test' if rc == 5 else last))
        if rc not in (5, 124) and log.is_file():
            for line in [s for s in log.read_text(errors='replace').splitlines() if s.startswith(('FAILED', 'ERROR'))][:3]:
                print('           ' + line[:160])
for name in sorted(known):
    if not Path(name).is_file():
        print(f'STALE    {name}: no such file, take it out of the list')
absent = collections.defaultdict(set)
for log in (out / 'log').glob('*.txt'):
    for reason in re.findall(r'^SKIPPED \[\d+\] [^ ]+ (.*(?:is not here|is not installed))$', log.read_text(errors='replace'), re.M):
        absent[reason.removeprefix('unittest.case.SkipTest: ')].add(log.name)
for reason, files in sorted(absent.items()):
    print(f'ABSENT   {reason}: tests skipped in {len(files)} files')
changed = sorted(set((scratch / 'after').read_text().splitlines()) - set((scratch / 'before').read_text().splitlines()))
for line in changed:
    print('CHANGED  ' + line)
print(f'{len(wanted)} files, {bad} failed, {accepted} accepted, {took} s')
sys.exit(bool(bad or changed))
PY
