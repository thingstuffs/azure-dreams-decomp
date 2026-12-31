#!/usr/bin/env python3
"""address_calls.py [--root DIR] [--base REV] [--list] [--write-known]: a routine that has a name is not called by its address.

An address symbol (func_XXXXXXXX) in the code of src or include is refused when
  named     config/names.tsv has a word name for it: write the name.  A call that reaches a copy of the routine at another address keeps the name of the
            routine too, and config/link/copy_links.json, a binding in config/link or the import of the module says which copy;
  unused    only declarations of it stand there: a declaration that nothing uses goes.  This finds the second prototype of a routine that has a name;
  unnamed   it is used and has no name.
A symbol that has to stay is a row of tools/lint/address_calls_known.tsv: symbol, class, uses, declarations, reason.  Every file that
holds the symbol stands there with its count, the uses apart from the declarations (- for none), so a further call or prototype of a listed symbol is refused as well, and
so is a prototype in place of a call.  Another caller in the same file under the same count is not seen.

Read is the C text without comments and strings (a second signature declared with __asm__("func_...") may stay), with continued lines joined.  A definition and a macro
that holds the symbol count as uses, also when nothing calls the macro, and so does code under a false #if.  A name put together with ## is seen only when func_, alone or
with digits of an address, stands beside the ## (refused).  A symbol is compared as it is written: a call through a number, or another spelling of an address (small letters, D_XXXXXXXX), is not
looked for.  A call by an address of its own that reaches a routine named elsewhere is `unnamed`: the reason in the list has to say what the call reaches at each of
its places, and this program does not check that.

The list only gets shorter: a row that no longer fits is refused (--write-known takes it out or lowers its counts, and never adds anything), and with --base a row, a file
or a higher count that the list of that revision did not have; a file that git shows as renamed from that revision to HEAD keeps the counts of its old name.  Rows with another class or reason are shown.
Exit 0 clean, 1 refused, 2 nothing was decided: usage, or something could not be read (then --write-known writes nothing)."""
import argparse, bisect, collections, os, re, subprocess, sys
from pathlib import Path

KNOWN, CLASSES, HEAD = 'tools/lint/address_calls_known.tsv', ('named', 'unnamed'), 'symbol\tclass\tuses\tdeclarations\treason'
USE, DECLARATION = 'uses', 'declarations'
SKIP = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
SYMBOL = re.compile(r'\bfunc_[0-9A-F]{8}\b')
PASTED = re.compile(r'\bfunc_[0-9A-F]*\s*##|##\s*func_[0-9A-F]*\b')
# A declaration inside a function begins with a storage class or a type; one at file scope is every statement that opens no body.  What stands behind the `=` of a
# declarator is a use.
DECLARES = re.compile(r'\s*(?:(?:extern|static|register|const|volatile|unsigned|signed|struct|union|enum|void|char|short|int|long|float|double)\b|'
                      r'(?!(?:return|if|else|while|for|do|switch|case|goto|sizeof)\b)[A-Za-z_]\w*(?:\s+const)?(?:\s*\*+\s*|\s+)\(?\s*func_)')


class Unreadable(Exception): pass


def declared(text):
    """The offsets of the symbols that only stand in a declaration"""
    out, depth, start = set(), 0, 0
    for m in re.finditer(r'[{};]|\Z', text):
        piece = text[start:m.start()]
        if 'func_' in piece and m[0] == ';' and (not depth or DECLARES.match(piece)):
            inside, value, symbols = 0, False, {s.start() for s in SYMBOL.finditer(piece)}
            for i, c in enumerate(piece):
                inside += (c in '([') - (c in ')]')
                if not inside and c in '=,': value = c == '='
                if i in symbols and not value: out.add(start + i)
        depth = max(0, depth + {'{': 1, '}': -1}.get(m[0], 0)); start = m.end()
    return out


def places(raw):
    """[(symbol, line, is it a declaration)] and the lines where a name is pasted together"""
    joined, splices, n = [], [], 0
    for part in re.split(r'\\\r?\n', raw): joined.append(part); n += len(part); splices.append(n)
    text = SKIP.sub(lambda m: re.sub(r'[^\n]', ' ', m[0]), ''.join(joined))
    line = lambda at: text.count('\n', 0, at) + bisect.bisect_right(splices[:-1], at) + 1
    bare = declared(re.sub(r'(?m)^[ \t]*#[^\n]*', lambda m: ' ' * len(m[0]), text))
    return [(m[0], line(m.start()), m.start() in bare) for m in SYMBOL.finditer(text)], [line(m.start()) for m in PASTED.finditer(text)]


def read(root):
    """{symbol: [(file, line, is it a declaration)]}, faults"""
    def stop(e): raise e
    out, bad, seen = collections.defaultdict(list), [], collections.Counter()
    for top in ('src', 'include'):
        for folder, dirs, files in os.walk(root/top, onerror=stop):
            dirs.sort()
            for d in [Path(folder), *(Path(folder)/d for d in dirs)]:
                if d.is_symlink(): raise Unreadable('%s is a link to a folder' % d)
            for f in sorted(files):
                if not f.endswith(('.c', '.h', '.inc')): continue
                seen[top] += 1; path = Path(folder)/f; raw = path.read_text(errors='replace')
                if 'func_' not in re.sub(r'\\\r?\n', '', raw): continue
                name = str(path.relative_to(root)); found, pasted = places(raw)
                for s, line, bare in found: out[s].append((name, line, bare))
                bad += ['%s:%d: a name is put together from func_ and ##: write it out' % (name, l) for l in pasted]
        if not seen[top]: raise Unreadable('%s holds no C file' % (root/top))
    return out, bad


def names(root):
    out, n = collections.defaultdict(list), 0
    for i, l in enumerate((root/'config/names.tsv').read_text(errors='replace').splitlines(), 1):
        if not l.strip() or l[0] == '#': continue
        c = l.split('\t'); n += 1
        if len(c) < 3 or not re.fullmatch(r'0[xX][0-9A-Fa-f]{8}', c[0]) or not re.fullmatch(r'\w+', c[1]) or not c[2]: raise Unreadable('config/names.tsv:%d is no row of an address, a symbol and a name: %s' % (i, l[:80]))
        if SYMBOL.fullmatch(c[1]) and not SYMBOL.fullmatch(c[2]): out[c[1]].append(c[2])
    if not n: raise Unreadable('config/names.tsv holds no row')
    return out


def scan(root):
    """{symbol: (class, what is said of it, {(file, USE or DECLARATION): count})}, faults"""
    known, out = names(root), {}; found, bad = read(root)
    for s, places in sorted(found.items()):
        first = '%s:%d' % next((p[:2] for p in places if not p[2]), places[0][:2]); uses = dict(collections.Counter((p[0], DECLARATION if p[2] else USE) for p in places))
        if all(p[2] for p in places): out[s] = 'unused', '%s: a prototype of %s that nothing uses%s' % (first, s, ': the routine is ' + ' or '.join(known[s]) if s in known else ''), uses
        elif s in known: out[s] = 'named', '%s: %s has the name %s' % (first, s, ' or '.join(known[s])), uses
        else: out[s] = 'unnamed', '%s: %s has no name, and %s does not say why' % (first, s, KNOWN), uses
    return out, bad


def row(symbol, kind, uses, reason): return '\t'.join((symbol, kind, *(' '.join('%s:%d' % (f, n) for (f, w), n in sorted(uses.items()) if w == what) or '-' for what in (USE, DECLARATION)), reason))


def rows(text):
    """({symbol: (class, {(file, USE or DECLARATION): count}, reason)}, faults)"""
    out, bad = {}, []
    for l in text.splitlines():
        if not l.strip() or l[0] == '#' or l == HEAD: continue
        c = l.split('\t'); uses = [(what, re.fullmatch(r'((?:src|include)/\S+):([1-9]\d*)', u)) for what, field in zip((USE, DECLARATION), c[2:4]) if field != '-' for u in field.split(' ')]
        if len(c) != 5 or not uses or not all(u for _, u in uses) or len({(u[1], what) for what, u in uses}) != len(uses) or not SYMBOL.fullmatch(c[0]) or c[1] not in CLASSES or not c[4].strip():
            bad.append('%s: a row is symbol, named or unnamed, file:count of every use, file:count of every declaration (- for none), reason: %s' % (KNOWN, l[:100])); continue
        if c[0] in out: bad.append('%s: %s stands twice' % (KNOWN, c[0]))
        out[c[0]] = c[1], {(u[1], what): int(u[2]) for what, u in uses}, c[4]
    return out, bad


def git(root, *argv):
    try: r = subprocess.run(['git', '-C', str(root), *argv], capture_output=True, text=True)
    except OSError as e: raise Unreadable('git: %s' % e)
    if r.returncode: raise Unreadable('git %s: %s' % (' '.join(argv), r.stderr.strip()[:200]))
    return r.stdout


def before(root, base):
    """The list of the revision base (None without one), and {new name: old name} of the files that were renamed since"""
    tree = git(root, 'rev-parse', '--verify', base + '^{tree}').strip()
    if not git(root, 'ls-tree', tree, '--', KNOWN).strip(): return None, {}
    old, bad = rows(git(root, 'show', '%s:%s' % (tree, KNOWN)))
    if bad: raise Unreadable('the list of %s: %s' % (base, bad[0]))
    fields = iter(git(root, 'diff', '--name-status', '-z', '--find-renames', '-l0', '--diff-filter=R', tree, 'HEAD', '--', 'src', 'include').split('\0')[:-1])
    return old, {new: was for _, was, new in zip(fields, fields, fields)}


def grown(base, old, moved, listed):
    """(what the list has that the list at base had not, what is only shown)"""
    if old is None: return [], ['address calls: %s has no list: every row has to be read' % base]
    out, shown = [], []
    for s, (kind, uses, reason) in sorted(listed.items()):
        if s not in old: out.append('%s: %s is a new row, the list only gets shorter' % (KNOWN, s)); continue
        for (f, what), n in sorted(uses.items()):
            was = old[s][1].get((moved.get(f, f), what), 0)
            if n > was: out.append('%s: %s has %d %s in %s and had %d, the list only gets shorter' % (KNOWN, s, n, what, f, was))
            elif f in moved: shown.append('%s: %s stands in %s, which was %s' % (KNOWN, s, f, moved[f]))
        shown += ['%s: %s has another %s, read it: %s (was: %s)' % (KNOWN, s, what, new, was) for what, new, was in (('class', kind, old[s][0]), ('reason', reason, old[s][2])) if new != was]
    return out, shown


def judge(root, a):
    p = root/KNOWN; old, moved = before(root, a.base) if a.base else (None, {})
    if (p.exists() or p.is_symlink()) and not p.is_file(): raise Unreadable('%s is no file' % KNOWN)
    text = p.read_text(encoding='utf-8') if p.is_file() else ''
    (found, out), (listed, bad) = scan(root), rows(text); out += bad
    if a.write_known and bad: raise Unreadable('the list is not rewritten: ' + bad[0])
    fits = {s for s, (k, uses, _) in listed.items() if s in found and (found[s][0], found[s][2]) == (k, uses)}
    if a.write_known:
        kept = {}
        for s, (k, uses, reason) in listed.items():
            left = {f: min(n, found[s][2][f]) for f, n in uses.items() if f in found[s][2]} if s in found and found[s][0] == k else {}
            if left: kept[s] = k, left, reason
        p.write_text(''.join(l if l.split('\t')[0] not in listed else row(l.split('\t')[0], *kept[l.split('\t')[0]]) + '\n' for l in text.splitlines(True) if l.split('\t')[0] not in listed or l.split('\t')[0] in kept), encoding='utf-8')
        listed = kept; fits = {s for s in listed if (found[s][0], found[s][2]) == listed[s][:2]}
    for s in sorted(listed.keys() - fits):
        if s not in found or found[s][0] != listed[s][0]: out.append('%s: %s is no longer %s: the row goes' % (KNOWN, s, listed[s][0])); continue
        for f, what in sorted(found[s][2].keys() | listed[s][1].keys()):
            now, was = found[s][2].get((f, what), 0), listed[s][1].get((f, what), 0)
            if now > was: out.append('%s: %s has %d %s here and the list allows %d' % (f, s, now, what, was))
            elif now < was: out.append('%s: %s has %d %s in %s, not %d: lower the row (--write-known)' % (KNOWN, s, now, what, f, was))
    out += [found[s][1] for s in sorted(found) if s not in fits and not (s in listed and found[s][0] == listed[s][0])]
    more, shown = grown(a.base, old, moved, listed) if a.base else ([], []); out += more
    if a.list: shown += ['listed\t' + row(s, *listed[s]) for s in sorted(fits)]
    print('\n'.join(shown + out + ['address calls: %d address symbols of routines, %d listed, %d refused' % (len(found), len(fits), len(out))])); return bool(out)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); ap.add_argument('--root', type=Path, default='.'); ap.add_argument('--base', metavar='REV')
    ap.add_argument('--list', action='store_true', help='name the listed ones too'); ap.add_argument('--write-known', action='store_true'); a = ap.parse_args(argv)
    try: return int(judge(a.root.resolve(), a))
    except (Unreadable, OSError, UnicodeError) as e: print('address calls: nothing was decided: %s' % e, file=sys.stderr); return 2


if __name__ == '__main__': sys.exit(main())
