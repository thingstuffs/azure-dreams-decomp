#!/usr/bin/env python3
"""Bare numbers where the source has names: item kinds and ids, people, buildings and lots of the town.

    python3 tools/lint/bare_ids.py [--root DIR] [--write-known] [--base REV]

A place is found when a number other than 0 stands
  arg      in a call, at a parameter that the prototype (or the member of a service table) calls item_kind, item_id,
           person_id, building_id or lot;
  value    beside a local or parameter of such a name: compared with it, or as a case of a switch over it;
  member   beside a member subtype, item_subtype or item_kind; beside a member kind only when the same routine uses
           subtype of the same record, as other records have a kind of their own;
  byte     in byte 0 or 1 of an item that is put together one byte at a time: a local array of two to four bytes that
           is handed to a routine of ITEM_TAKERS, or a byte pointer that was set to the subtype of a record.

tools/lint/bare_ids_known.tsv lists the places that stay, with the reason (file, routine, text, count, reason).  The
check fails on a place that is not listed and names a row that no longer has its place; --write-known drops such
rows and never adds one.  A row that stands twice or has no reason is refused.  --base REV compares the list with that of the revision REV
(the preflight gives its BASE): a row that it had not, or a higher count, is refused, so that the list only shrinks.  A row
whose file, routine or both have another name now counts as the same row when the old ones are gone from the tree and the new
ones did not stand at REV.  When REV has no list the program says so: then every row has to be read.
Exit 0: nothing new; 1: new places, rows without a place or a list that grew; 2: usage, or a tree without sources.
"""
import argparse
import collections
from pathlib import Path
import re
import subprocess
import sys

NAMES = ('item_kind', 'item_id', 'person_id', 'building_id', 'lot')
ITEM_TAKERS = ('get_item_buy_money', 'get_item_sell_money', 'append_town_item', 'is_locked_flags_8_or_9_item')
KNOWN = 'tools/lint/bare_ids_known.tsv'
NUMBER = r'\(?(?:0[xX][0-9A-Fa-f]+|[0-9]+)[uUlL]*(?![\w.])'
COMPARE = r'(?:==|!=|<=|>=|<|>)'


def strip(text):
    """Comments and string contents as blanks, so that offsets and lines stay."""
    def blank(m):
        s = m[0]
        return re.sub(r'[^\n]', ' ', s) if s[0] == '/' else s[0] + re.sub(r'[^\n]', ' ', s[1:-1]) + s[-1]
    return re.sub(r'/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', blank, text, flags=re.S)


def split_arguments(text, start):
    """The arguments of the call whose '(' is at start, or None when it does not end."""
    depth, begin, out = 0, start + 1, []
    for i in range(start, len(text)):
        c = text[i]
        if c in '([{':
            depth += 1
        elif c in ')]}':
            depth -= 1
            if depth == 0:
                return out + [text[begin:i].strip()]
        elif c == ',' and depth == 1:
            out.append(text[begin:i].strip())
            begin = i + 1
    return None


def prototypes(texts):
    """{routine or table member: {position: parameter name}} for the parameters in NAMES."""
    found = {}
    for text in texts:
        for m in re.finditer(r'(?:\b(\w+)|\(\s*\*\s*(\w+)\s*\))\s*\(([^()]*)\)\s*(?:;|\{)', text):
            places = {}
            for i, p in enumerate(m[3].split(',')):
                w = re.search(r'(\w+)\s*$', p)
                if w and w[1] in NAMES and len(p.split()) > 1:
                    places[i] = w[1]
            if places:
                found.setdefault(m[1] or m[2], {}).update(places)
    return found


def routines(text):
    """(name, offset, text) of every routine: a head at the left edge, to the brace that closes it."""
    for m in re.finditer(r'^[A-Za-z_][\w \t\*]*?\b(\w+)\s*\([^;{}]*\)\s*\{', text, re.M):
        depth, i = 0, m.end() - 1
        while i < len(text):
            depth += (text[i] == '{') - (text[i] == '}')
            if depth == 0:
                break
            i += 1
        yield m[1], m.start(), text[m.start():i + 1]


def value(token):
    return int(token.strip('()').rstrip('uUlL'), 0) if not re.fullmatch(r'\(?0[0-7]+\)?', token) else int(token.strip('()'), 8)


def places(body, protos):
    """(offset, class, text) of each bare number of one routine."""
    out = []

    def add(offset, cls, text, number):
        if value(number):
            out.append((offset, cls, ' '.join(text.split())))

    for m in re.finditer(r'\b(\w+)\s*(?:\)\s*)?\(', body):
        want = protos.get(m[1])
        args = split_arguments(body, m.end() - 1) if want else None
        for i in sorted(want or ()):
            if args and i < len(args) and re.fullmatch(NUMBER + r'\)?', args[i]):
                add(m.start(), 'arg', '%s %s=%s' % (m[1], want[i], args[i]), args[i])
    names = '|'.join(NAMES)
    for m in re.finditer(r'(?<![\w.>])((?:%s))\s*%s\s*(%s)' % (names, COMPARE, NUMBER), body):
        add(m.start(), 'value', m[0], m[2])
    for m in re.finditer(r'\bswitch\s*\(\s*(?:%s)\s*\)\s*\{' % names, body):
        depth, i = 0, m.end() - 1
        while i < len(body):
            depth += (body[i] == '{') - (body[i] == '}')
            if depth == 0:
                break
            i += 1
        for c in re.finditer(r'\bcase\s+(%s)\s*:' % NUMBER, body[m.end():i]):
            add(m.end() + c.start(), 'value', c[0], c[1])
    with_subtype = set(re.findall(r'([\w.\[\]>-]+?)(?:->|\.)subtype\b', body))
    for m in re.finditer(r'([\w.\[\]>-]+?)(?:->|\.)(subtype|item_subtype|item_kind|kind)\s*(?:%s|=)\s*(%s)(?!\s*(?:\|(?!\|)|&(?!&)|<<|>>|[*+-]))'
                         % (COMPARE, NUMBER), body):
        if m[2] != 'kind' or m[1] in with_subtype:
            add(m.start(), 'member', m[0], m[3])
    arrays = {m[1] for m in re.finditer(r'\b(?:s8|u8|char)\s+(\w+)\[[234]\]\s*;', body)
              if re.search(r'\b(?:%s)\s*\)?\s*\(\s*&?%s\b' % ('|'.join(ITEM_TAKERS), m[1]), body)}
    arrays |= set(re.findall(r'\b(\w+)\s*=\s*(?:\([^()]*\)\s*)?&[\w.\[\]>-]+(?:->|\.)subtype\s*;', body))
    for name in sorted(arrays):
        for m in re.finditer(r'\b%s\[[01]\]\s*(?:%s|=)\s*(%s)' % (name, COMPARE, NUMBER), body):
            add(m.start(), 'byte', m[0], m[1])
    return sorted(set(out))


def scan(root):
    """[(file, line, routine, class, text)] over src/."""
    root = Path(root)
    texts = {p: strip(p.read_text(errors='surrogateescape'))
             for d in ('src', 'include') for p in sorted((root / d).rglob('*.[ch]'))}
    protos = prototypes(texts.values())
    found = []
    for path, text in texts.items():
        if path.suffix != '.c':
            continue
        for name, offset, body in routines(text):
            for at, cls, what in places(body, protos):
                found.append((str(path.relative_to(root)), text.count('\n', 0, offset + at) + 1, name, cls, what))
    return found


def list_faults(rows, keys):
    """What is wrong with a list by itself; a row is keys columns, a count and a reason"""
    seen, out = set(), []
    for r in rows:
        if r[:keys] in seen:
            out.append('%s: the row stands twice' % ' | '.join(r[:keys]))
        seen.add(r[:keys])
        if not r[-1].strip():
            out.append('%s: the row has no reason' % ' | '.join(r[:keys]))
        if r[keys] < 1:
            out.append('%s: the row counts %d' % (' | '.join(r[:keys]), r[keys]))
    return out


def text_at(root, rev, path):
    """The file at a revision, '' when it had none; an unknown revision is an error"""
    git = ['git', '-C', str(root)]
    subprocess.run([*git, 'rev-parse', '--verify', '--quiet', rev + '^{commit}'], check=True, stdout=subprocess.DEVNULL)
    if not subprocess.run([*git, 'ls-tree', rev, '--', path], check=True, capture_output=True, text=True).stdout:
        return ''
    return subprocess.run([*git, 'show', '%s:%s' % (rev, path)], check=True, capture_output=True, text=True).stdout


def renamed(root, file, name, base):
    """followed(old, new) for grown(): one row has become the other because the file, the routine or both were renamed, and nothing else.
    file and name are the columns of the two.  What was renamed is gone from the tree, and its new name did not stand at the revision base:
    a routine that was there before cannot take the row of one that was deleted"""
    git = ['git', '-C', str(root)]
    words, stood = [], {}

    def gone(word):
        if not words:
            words.append({w for d in ('src', 'include') for p in (Path(root) / d).rglob('*.[ch]')
                          for w in re.findall(r'[A-Za-z_]\w*', strip(p.read_text(errors='surrogateescape')))})
        return word not in words[0]

    def there(word):
        if word not in stood:
            p = subprocess.run([*git, 'grep', '-lw', word, base, '--', 'src/*.[ch]', 'include/*.[ch]'], capture_output=True, text=True)
            if p.returncode > 1:
                raise ValueError('git grep: ' + p.stderr.strip())
            stood[word] = any(re.search(r'\b%s\b' % word, strip(text_at(root, base, x.split(':', 1)[1]))) for x in p.stdout.splitlines())
        return stood[word]

    def followed(old, new):
        columns = {i for i, (a, b) in enumerate(zip(old, new)) if a != b}
        if not columns or columns - {file, name}:
            return False
        if file in columns and ((Path(root) / old[file]).exists() or text_at(root, base, new[file])):
            return False
        return name not in columns or old[name].isidentifier() and new[name].isidentifier() and gone(old[name]) and not there(new[name])
    return followed


def grown(rows, before, keys, followed):
    """The rows that list more than the older list did.  What is left of an older row stands for a row that followed(old, new) allows"""
    room = collections.Counter()
    for r in before:
        room[r[:keys]] += r[keys]
    more = []
    for r in rows:
        n = min(r[keys], room[r[:keys]])
        room[r[:keys]] -= n
        if r[keys] > n:
            more.append((r[:keys], r[keys] - n))
    out = []
    for key, n in more:
        for old in list(room):
            if n and room[old] and followed(old, key):
                take = min(n, room[old])
                room[old] -= take
                n -= take
        if n:
            out.append('%s: %d more than the list at the base; it may only shrink' % (' | '.join(key), n))
    return out


def read_known(path):
    return known_rows(path.read_text() if path.exists() else '')


def known_rows(text):
    rows = []
    for line in text.splitlines():
        if line and not line.startswith(('#', 'file\t')):
            f, routine, text, count, reason = line.split('\t')
            rows.append((f, routine, text, int(count), reason))
    return rows


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--root', default='.')
    ap.add_argument('--write-known', action='store_true', help='drop rows whose place is gone')
    ap.add_argument('--base', metavar='REV', help='compare the list with that of this revision')
    a = ap.parse_args(argv)
    known = Path(a.root) / KNOWN
    rows = read_known(known)
    if not any(Path(a.root).glob('src/**/*.c')):
        print('%s holds no source under src/' % a.root, file=sys.stderr)
        return 2
    faults = list_faults(rows, 3)
    before = text_at(a.root, a.base, KNOWN) if a.base else ''
    if a.base and not before:
        print('%s: %s has no such list: not compared, its rows have to be read' % (KNOWN, a.base))
    if before:
        faults += grown(rows, known_rows(before), 3, renamed(a.root, 0, 1, a.base))
    found = scan(a.root)
    have = collections.Counter((f, r, t) for f, _, r, _, t in found)
    allowed = {(f, r, t): n for f, r, t, n, _ in rows}
    new = [x for x in found if have[x[0], x[2], x[4]] > allowed.get((x[0], x[2], x[4]), 0)]
    gone = [r for r in rows if have[r[:3]] < r[3]]
    if a.write_known and gone:
        keep = [(f, r, t, min(n, have[f, r, t]), why) for f, r, t, n, why in rows if have[f, r, t]]
        head = [l for l in known.read_text().splitlines() if l.startswith(('#', 'file\t'))]
        known.write_text('\n'.join(head + ['\t'.join(map(str, r)) for r in keep]) + '\n')
        gone = []
    for f, line, routine, cls, text in new:
        print('%s:%d: %s: %s: %s' % (f, line, routine, cls, text))
    for f, routine, text, n, _ in gone:
        print('%s: %s: "%s" is listed %d time(s) and found %d: run --write-known' % (f, routine, text, n, have[f, routine, text]))
    for fault in faults:
        print('%s: %s' % (KNOWN, fault))
    print('bare ids: %d places, %d listed, %d new, %d rows without a place' % (len(found), sum(allowed.values()), len(new), len(gone)))
    return 1 if new or gone or faults else 0


if __name__ == '__main__':
    sys.exit(main())
