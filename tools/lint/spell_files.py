#!/usr/bin/env python3
"""spell_files.py [--root DIR] [--base REV] [--list] [--write-known]: a spell is one source file.

A spell of the dungeon is a bank of 0x6000 bytes that the game loads as one unit (ledger/instance_load_regions.jsonl, selector 1 to 63; the banks of the later
spells follow in the same steps).  Refused is
  a bank whose rows of ledger/rows.jsonl belong to more than one source of ledger/layout.jsonl, or that has a row without a source of its own (a routine that
  a source of another program makes);
  a C file in a folder below src/dungeon/spell that belongs to no such bank: one file needs no folder;
  a bank without any row, but for the ones of NO_SPELL, and a row in one of those.
A bank that has to stay apart is a row of tools/lint/spell_files_known.tsv: bank, rows without a source of their own, its sources, reason. The row has to fit what stands there
now. The list only gets shorter: a row that no longer fits is refused (--write-known takes out the row of a bank that is one file now, and lowers the others; it never adds
anything, leaves the row of a bank that has no rows, and changes nothing while a row stands in a bank of NO_SPELL), and with --base a bank or a source that the list of that
revision did not have, or more rows without a source than it had there; a source that is only renamed, with the same bytes, counts as the one it was. A revision without the list decides nothing, but for one that has no spell_files.py either: there the
check is new, and every row has to be read.
What a routine of a bank does is not asked: a source outside src/dungeon/spell may be the one file of a bank.  A prototype that left a header while a caller needs it is
not looked for either: the two compiler checks refuse a new implicit declaration.
Exit 0 clean, 1 refused, 2 nothing was decided: usage, or something could not be read (then --write-known writes nothing)."""
import argparse, collections, json, os, re, subprocess, sys
from pathlib import Path

KNOWN, HEAD, FOLDER = 'tools/lint/spell_files_known.tsv', 'bank\tshared\tsources\treason', 'src/dungeon/spell/'
PROGRAM = 'tools/lint/spell_files.py'
FIRST, SIZE, BANKS, SELECTORS = 0x1834800, 0x6000, 72, 63
NO_SPELL = {46, 47, 49, 56, 63, 70}   # their first word on the disc is no address in the bank, as it is in every other: no spell stands there


class Unreadable(Exception): pass


def lines(root, name, *ids):
    out = [json.loads(l) for l in (root/name).read_text(encoding='utf-8').splitlines() if l.strip() and l.lstrip()[0] != '#']
    if not out or not all(isinstance(r, dict) for r in out): raise Unreadable('%s holds no row, or a line that is none' % name)
    for k in ids:
        twice = [i for i, n in collections.Counter(r[k] for r in out).items() if n > 1 or not isinstance(i, str) or not i]
        if twice: raise Unreadable('%s: %r stands twice or is no %s' % (name, twice[0], k))
    return out


def scan(root):
    """({bank: (rows without a source, {source})} of the banks that have a row, the banks that miss theirs, the banks of NO_SPELL that have one, the C files below a folder of FOLDER)"""
    loaded = sorted((r['selector'], r['foff'], r['size']) for r in lines(root, 'ledger/instance_load_regions.jsonl') if r['container'] == 'dungeon' and 'selector' in r)
    if loaded != [(n + 1, FIRST + n * SIZE, SIZE) for n in range(SELECTORS)]: raise Unreadable('the banks of ledger/instance_load_regions.jsonl are not the ones of this program')
    path = {r['id']: r['path'] for r in lines(root, 'ledger/layout.jsonl', 'id')}; out = collections.defaultdict(lambda: [0, set()])
    tracked = set(git(root, 'ls-files', '-z', '--', 'src').split('\0'))
    for r in lines(root, 'ledger/rows.jsonl', 'id'):
        if r['container'] != 'dungeon': continue
        if type(r['foff']) is not int or type(r['size']) is not int or r['foff'] < 0 or r['size'] < 1: raise Unreadable('%s has no whole place and size' % r['id'])
        n, last = (r['foff'] - FIRST) // SIZE, (r['foff'] + r['size'] - 1 - FIRST) // SIZE
        if n != last and n < BANKS and last >= 0: raise Unreadable('%s reaches over the edge of a bank' % r['id'])
        if not 0 <= n < BANKS: continue
        bank = out[at(n)]
        if r['id'] not in path: bank[0] += 1; continue
        f = path[r['id']]
        if f not in tracked or not f.endswith('.c') or not (root/f).is_file(): raise Unreadable('the source of %s is no tracked C file: %s' % (r['id'], f))
        bank[1].add(f)
    return ({b: (n, f) for b, (n, f) in out.items()}, [at(n) for n in range(BANKS) if n not in NO_SPELL and at(n) not in out], [at(n) for n in sorted(NO_SPELL) if at(n) in out],
            sorted(str(p.relative_to(root)) for p in (root/FOLDER).rglob('*.c') if p.parent != root/FOLDER and p.is_file()))


def at(n): return '0x%X' % (FIRST + n * SIZE)


def row(bank, shared, sources, reason): return '\t'.join((bank, str(shared), ' '.join(sorted(sources)), reason))


def rows(text):
    """({bank: (rows without a source, {source}, reason)}, faults)"""
    out, bad = {}, []
    for l in text.splitlines():
        if not l.strip() or l[0] == '#' or l == HEAD: continue
        c = l.split('\t'); files = c[2].split(' ') if len(c) == 4 else []
        if len(c) != 4 or not re.fullmatch(r'0x[0-9A-F]+', c[0]) or not re.fullmatch(r'0|[1-9]\d*', c[1]) or not all(re.fullmatch(r'src/\S+\.c', f) for f in files) or len(set(files)) != len(files) or not c[3].strip():
            bad.append('%s: a row is bank, number of rows without a source, sources, reason: %s' % (KNOWN, l[:100])); continue
        if c[0] in out: bad.append('%s: %s stands twice' % (KNOWN, c[0]))
        out[c[0]] = int(c[1]), set(files), c[3]
    return out, bad


def git(root, *argv):
    try: r = subprocess.run(['git', '-C', str(root), *argv], capture_output=True, text=True)
    except OSError as e: raise Unreadable('git: %s' % e)
    if r.returncode: raise Unreadable('git %s: %s' % (' '.join(argv), r.stderr.strip()[:200]))
    return r.stdout


def moved(root, tree, gone, new):
    """The files of new that are one of gone under another name: the same bytes in a plain file whose name was not there at tree, the old name no longer there, not even as a link. Each file of gone stands for one."""
    left = collections.Counter(git(root, 'rev-parse', '%s:%s' % (tree, f)).strip() for f in gone if not os.path.lexists(root/f))
    same = set()
    for f in sorted(new):
        blob = git(root, 'hash-object', '--no-filters', '--', f).strip() if (root/f).is_file() and not (root/f).is_symlink() and not git(root, 'ls-tree', tree, '--', f).strip() else ''
        if left[blob] > 0: left[blob] -= 1; same.add(f)
    return same


def grown(root, base, listed):
    """(what the list has that the list at base had not, what is only shown)"""
    tree = git(root, 'rev-parse', '--verify', base + '^{tree}').strip()
    if not git(root, 'ls-tree', tree, '--', KNOWN).strip():
        if git(root, 'ls-tree', tree, '--', PROGRAM).strip(): raise Unreadable('%s has no %s' % (base, KNOWN))
        return [], ['spell files: %s has neither this check nor its list: every row has to be read' % base]
    old, bad = rows(git(root, 'show', '%s:%s' % (tree, KNOWN))); out, shown = [], []
    if bad: raise Unreadable('the list of %s: %s' % (base, bad[0]))
    for b, (n, files, reason) in sorted(listed.items()):
        if b not in old: out.append('%s: %s is a new row, the list only gets shorter' % (KNOWN, b)); continue
        if n > old[b][0]: out.append('%s: %s has %d rows without a source and had %d, the list only gets shorter' % (KNOWN, b, n, old[b][0]))
        out += ['%s: %s has %s and had not, the list only gets shorter' % (KNOWN, b, f) for f in sorted(files - old[b][1] - moved(root, tree, old[b][1] - files, files - old[b][1]))]
        if reason != old[b][2]: shown.append('%s: %s has another reason, read it: %s (was: %s)' % (KNOWN, b, reason, old[b][2]))
    return out, shown


def replace(p, text):
    """The list changes in one step or not at all"""
    new = p.with_name(p.name + '.new')
    try: new.write_text(text, encoding='utf-8'); os.replace(new, p)
    finally: new.unlink(missing_ok=True)


def judge(root, a):
    text = (root/KNOWN).read_text(encoding='utf-8'); (found, missing, strange, folders), (listed, out) = scan(root), rows(text); old = text
    apart = {b: v for b, v in found.items() if v[0] or len(v[1]) > 1}
    if a.write_known and not strange:
        if out: raise Unreadable('the list is not rewritten: ' + out[0])
        fit = {b: (min(n, apart[b][0]), files & apart[b][1] or files, reason) if b in apart else (n, files, reason) for b, (n, files, reason) in listed.items() if b in apart or b not in found}
        text = ''.join(l if b not in listed else row(b, *fit[b]) + '\n' for l in text.splitlines(True) for b in [l.split('\t')[0]] if b not in listed or b in fit); listed = fit
    out += ['bank %s has no row: a spell stands there on the disc' % b for b in missing] + ['bank %s has a row: no spell stands there on the disc' % b for b in strange]
    for b, (n, files) in sorted(apart.items()):
        if b not in listed: out.append('bank %s is not one file: %s%s' % (b, ' '.join(sorted(files)) or 'no source', ', %d rows without a source of their own' % n if n else '')); continue
        if n != listed[b][0]: out.append('%s: bank %s has %d rows without a source of their own, not %d' % (KNOWN, b, n, listed[b][0]))
        out += ['bank %s has a further source: %s' % (b, f) for f in sorted(files - listed[b][1])] + ['%s: bank %s no longer has %s' % (KNOWN, b, f) for f in sorted(listed[b][1] - files)]
    out += ['%s: bank %s %s' % (KNOWN, b, 'is one file now: the row goes (--write-known)' if b in found else 'has no row to compare with') for b in sorted(listed.keys() - apart.keys())]
    said, sole = (set().union(*(files for b, (_, files) in found.items() if (b in apart) == x)) for x in (True, False))
    out += ['%s: a spell is one file, without a folder' % f for f in folders if f in sole or f not in said]
    more, shown = grown(root, a.base, listed) if a.base is not None else ([], []); out += more
    if text != old: replace(root/KNOWN, text)
    if a.list: shown += ['listed\t' + row(b, *listed[b]) for b in sorted(listed.keys() & apart.keys())]
    print('\n'.join(shown + out + ['spell files: %d banks with rows, %d of them listed, %d refused' % (len(found), len(listed.keys() & apart.keys()), len(out))])); return bool(out)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); ap.add_argument('--root', type=Path, default='.'); ap.add_argument('--base', metavar='REV')
    ap.add_argument('--list', action='store_true', help='name the listed ones too'); ap.add_argument('--write-known', action='store_true'); a = ap.parse_args(argv)
    try: return int(judge(a.root.resolve(), a))
    except (Unreadable, OSError, UnicodeError, ValueError, KeyError, TypeError) as e: print('spell files: nothing was decided: %s' % (repr(e) if isinstance(e, (KeyError, TypeError)) else e), file=sys.stderr); return 2


if __name__ == '__main__': sys.exit(main())
