#!/usr/bin/env python3
"""Every built C object against what the genuine ASPSX 2.79 makes of the same compiler output (`make genuine-check`).

The build assembles with maspsx and GNU as. This check compiles each unit of the built tree again with its recorded recipe
and assembles the text twice, with maspsx and with ASPSX.EXE. Two things have to hold:
  - the object in the tree is what its recipe makes: the same instructions outside relocated fields and the same relocation
    places and types (names, addresses and read-only data are the image check's);
  - every function has the same instructions and relocations from ASPSX (compare_units of aspsx_diff.py).
A recipe that names ASPSX 2.34 (--aspsx-version) is held against that one. It is a DOS program: it runs where dosemu and the
ASPSX.EXE of Psy-Q 3.5 are present, and there it decides alone. Elsewhere 2.79 is asked, and genuine_accepted.tsv lists the
sources of such units that 2.79 does not confirm. A comparison that did not run is refused, for a listed source too.

A verdict is kept in build/.state/genuine.tsv with a key over the object, its recipe and the tools; only a unit with another
key is judged again. A refused unit is never kept. It needs the images built (`make`) and ASPSX.EXE (docs/BUILD.md).

  genuine_gate.py [--root ROOT] [--workers N] [--source FILE ...]
Exit status: 0 all confirmed or listed, 1 something is refused, 2 the check could not run.
"""
import argparse
import functools
import hashlib
import json
import os
import shlex
import shutil
import struct
import subprocess
import sys
import tempfile
import time
from multiprocessing import Pool
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
VERSION, OLD = '2.79', '2.34'
STATE, SCRATCH = 'build/.state/genuine.tsv', 'build/genuine'
ACCEPTED = 'tools/fidelity/genuine_accepted.tsv'
TOOLS = ('tools/fidelity/genuine_gate.py', 'tools/fidelity/aspsx_diff.py', 'tools/fidelity/objread.py',
         'tools/fidelity/maspsx_trace.py', 'tools/build/ccproc.py', 'toolchain/genuine/psyq/psyq4.4/ASPSX.EXE')
RELOCATED = {2: 0, 4: 0xFC000000}           # what stays of a word with a relocation; every other type has 16 bits


def old_program(root):
    """The ASPSX.EXE of version OLD if it can run here, else None."""
    A = comparer(root)
    return None if A.old_aspsx_unavailable(OLD) else A.old_aspsx_exe(OLD)


def names_old(unit):
    return '--aspsx-version=' + OLD in unit['asm'].split()


def version(unit, old):
    """The ASPSX that judges a unit: OLD if its recipe names it and it can run here."""
    return OLD if old and names_old(unit) else VERSION


def tool_key(root, old=None):
    h = hashlib.sha256(old.read_bytes() if old else b'')
    front = [p for p in sorted((root / 'tools/maspsx').rglob('*.py')) if 'tests' not in p.parts]
    for p in [root / t for t in TOOLS] + front:
        h.update(p.relative_to(root).as_posix().encode() + b'\0' + (p.read_bytes() if p.is_file() else b''))
    return h.hexdigest()


def key(data, recipe, tools):
    return hashlib.sha256(data + b'\0'.join(x.encode() for x in (*recipe, tools))).hexdigest()[:24]


def units(root):
    """{id: unit} of the C objects that the images of the built tree take, the executable's among them."""
    state, out = root / 'build/.state', {}
    index = json.loads((state / 'index.json').read_text())
    used = set()
    for image in index['images']:
        if image['file'] == 'slus':             # linked by its own recipe, without a plan: slus_recipes below
            continue
        plan = state / 'images' / (os.path.basename(image['output'])[:-4] + '.json')
        if not plan.is_file():
            raise ValueError('no plan of an image: %s' % plan)
        used |= {u['recipe'] for u in json.loads(plan.read_text())['units']}
    for name in sorted(used):
        s = json.loads((state / 'recipes' / (name + '.json')).read_text())
        if s['wrapper'].endswith('cc.sh'):
            cell, cc, asm = (list(s['args']) + ['', '', ''])[:3]
            out[name] = dict(id=name, source=s['source'], input=s['source'], output=s['output'], view='build_ovl', cell=cell,
                             cc=cc, asm=asm)
    for path in index['slus_recipes']:
        s = json.loads((root / path).read_text())
        words = shlex.split(s['command'].replace('&&', ' && '))
        at = next((i for i, w in enumerate(words) if w.endswith('cc.sh')), None)
        if at is None:
            continue
        words = words[at:]
        words = (words[:words.index('&&')] if '&&' in words else words) + [''] * 6
        name = Path(path).stem
        out[name] = dict(id=name, source=words[1], input='build_slus/' + words[1], output=s['output'], view='build_slus',
                         cell=words[3], cc=words[4], asm=words[5])
    return out


def shape(data):
    """The executable sections of an object, relocated fields blanked, each with the places and types of its relocations."""
    table, count = struct.unpack_from('<I', data, 32)[0], struct.unpack_from('<H', data, 48)[0]
    heads = [struct.unpack_from('<10I', data, table + 40 * i) for i in range(count)]
    code = {i: bytearray(data[h[4]:h[4] + h[5]]) for i, h in enumerate(heads) if h[1] == 1 and h[2] & 4 and h[5]}
    places = {i: [] for i in code}
    for h in heads:
        if h[1] == 9 and h[7] in code:
            for entry in range(h[4], h[4] + h[5], 8):
                at, kind = struct.unpack_from('<I', data, entry)[0], data[entry + 4]
                places[h[7]].append((at, kind))
                word = struct.unpack_from('<I', code[h[7]], at)[0]
                struct.pack_into('<I', code[h[7]], at, word & RELOCATED.get(kind, 0xFFFF0000))
    return [(bytes(code[i]), sorted(places[i])) for i in sorted(code)]


@functools.lru_cache(None)
def comparer(root):
    """aspsx_diff.py of this tree, with its scratch files under build/."""
    os.environ['AZURE_ASPSX_TMP'] = str(root / SCRATCH)
    sys.path[:0] = [str(HERE), str(HERE.parent)]
    import aspsx_diff
    aspsx_diff.NICE = []
    return aspsx_diff


def judge(job):
    """(id, verdict): the version that confirms it, 'none: first difference' (from 2.79),
    'ASPSX 2.34: first difference' or 'error: why there is no answer'."""
    root, unit = job
    scratch = Path(tempfile.mkdtemp(prefix='u', dir=root / SCRATCH))
    try:
        return unit['id'], compare(root, unit, scratch)
    except Exception as e:                       # one unit without an answer must not end the others
        return unit['id'], 'error: ' + ' '.join(repr(e).split())[:200]
    finally:
        shutil.rmtree(scratch, ignore_errors=True)


def compare(root, unit, scratch):
    A = comparer(root)
    from objread import read_elf, read_lnk
    view, cc = root / unit['view'], root / 'toolchain/compilers' / ('gcc-' + unit['cell'])
    env = dict(os.environ, TMPDIR=str(scratch), PYTHONDONTWRITEBYTECODE='1')

    def run(*argv, text=None, cwd=root):
        r = subprocess.run([str(a) for a in argv], input=text, capture_output=True, text=True, env=env, cwd=cwd)
        if r.returncode:
            raise ValueError('%s: %s' % (Path(str(argv[0])).name, r.stderr.strip()[-160:]))
        return r.stdout
    run(cc / 'gcc', '-B%s/' % cc, '-S', '-O2', *unit['cc'].split(), '-I%s' % (view / 'include'), '-w', root / unit['input'], '-o', scratch / 'a.s',
        cwd=root if unit['view'] == 'build_ovl' else view)
    raw = (scratch / 'a.s').read_text()
    full = run(sys.executable, view / 'tools/ccproc.py', text=raw)
    names = run(sys.executable, view / 'tools/ccproc.py', '--names-only', text=raw)
    run(sys.executable, A.TRACE, '--trace', scratch / 'trace.json', '--', '--aspsx-version=' + VERSION, '--dont-force-G0', '-I%s' % view,
        '-I%s' % (view / 'include'), '-EL', '-march=r3000', '-G8', *unit['asm'].split(), '--run-assembler',
        '--gnu-as-path=mipsel-linux-gnu-as', '-o', scratch / 'm.o', text=full)
    ours = (scratch / 'm.o').read_bytes()
    if shape((root / unit['output']).read_bytes()) != shape(ours):
        return 'error: the object in the tree is not what its recipe makes'
    mine, aliases = A.View(read_elf(ours)), A.aliases(names)
    text = {equ: A.aspsx_input(names, equ=equ) for equ in (False, True)}
    differs = failed = None
    asked = version(unit, old_program(root))
    for flags, equ in A.genuine_modes(names, '-G0' if '-G0' in unit['cc'].split() else '')[0]:
        made, why = A.run_aspsx(text[equ], asked, flags, scratch)
        if made is None:
            failed = failed or 'error: ASPSX: ' + ' '.join(why.split())[:160]
            continue
        theirs = A.View(read_lnk(made), mine, aliases)
        for f in mine.funcs:
            theirs.add_unit(f, mine)
        got = A.compare_units(mine, theirs)
        if got['exact']:
            return asked
        differs = differs or '%s: %d word(s), first in %s' % ('none' if asked == VERSION else 'ASPSX ' + asked, got['diff'], got['regions'][0][0] if got['regions'] else '?')
    return differs or failed or 'error: no comparison'


def refused(verdicts, units, accepted):
    """[(source, unit, verdict)] that neither ASPSX nor the list accepts. The list excuses a difference from 2.79 of a unit whose
    recipe names OLD, and nothing else: another unit of the same source is not excused."""
    return sorted((units[i]['source'], i, v) for i, v in verdicts.items() if v not in (VERSION, OLD)
                  and not (v.startswith('none') and names_old(units[i]) and units[i]['source'] in accepted))


def rows(path):
    return [l.split('\t') for l in path.read_text().splitlines() if l.strip()] if path.is_file() else []


def main(argv=None, load=units, judge=judge, old_program=old_program):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--root', type=Path, default=ROOT)
    ap.add_argument('--workers', type=int, default=min(os.cpu_count() or 1, 12))
    ap.add_argument('--source', nargs='*', help='only the units of these sources')
    a = ap.parse_args(argv)
    root, started = a.root.resolve(), time.time()
    if not (root / TOOLS[-1]).is_file():
        print('genuine-check: NOT RUN: %s is missing (docs/BUILD.md)' % TOOLS[-1])
        return 2
    try:
        found = load(root)
        old = old_program(root)
        tools = tool_key(root, old)
        keys = {i: key((root / u['output']).read_bytes(), (u['cell'], u['cc'], u['asm']), tools) for i, u in found.items()}
    except (OSError, ValueError) as e:
        print('genuine-check: NOT RUN: the tree is not built (%s)' % e)
        return 2
    if a.source:
        found = {i: u for i, u in found.items() if u['source'] in a.source}
    if not found:
        print('genuine-check: NOT RUN: no unit found')
        return 2
    kept = {r[0]: r[2] for r in rows(root / STATE) if len(r) == 3 and keys.get(r[0]) == r[1]}
    todo = [(root, found[i]) for i in sorted(found) if i not in kept]
    (root / SCRATCH).mkdir(parents=True, exist_ok=True)
    if a.workers > 1 and len(todo) > 1:
        with Pool(a.workers) as pool:
            fresh = dict(pool.imap_unordered(judge, todo, chunksize=2))
    else:
        fresh = dict(map(judge, todo))
    verdicts = {i: fresh.get(i) or kept[i] for i in found}
    accepted = {r[0] for r in rows(root / ACCEPTED)}
    sources = {i: u['source'] for i, u in found.items()}
    bad = refused(verdicts, found, accepted)
    for source, _, verdict in bad:
        print('genuine-check: REFUSED %s: %s' % (source, verdict))
    good = {**kept, **{i: v for i, v in fresh.items() if (sources[i], i, v) not in bad}}
    (root / STATE).write_text(''.join('%s\t%s\t%s\n' % (i, keys[i], good[i]) for i in sorted(good)))
    if not a.source:
        for source in sorted(accepted - {sources[i] for i, v in verdicts.items() if v != VERSION}):
            print('genuine-check: STALE %s: ASPSX %s confirms it or no image has it: take its line out of %s' % (source, VERSION, ACCEPTED))
    confirmed, older = (sum(v == n for v in verdicts.values()) for n in (VERSION, OLD))
    print('genuine-check: %s: %d units, %d as ASPSX %s, %d as %s, %d listed, %d refused; %d judged now, %.0f s' % (
        'FAIL' if bad else 'PASS', len(found), confirmed, VERSION, older, OLD, len(found) - confirmed - older - len(bad), len(bad), len(fresh), time.time() - started))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
