#!/usr/bin/env python3
"""One written form for one thing: pointers beside 0, decimal and hex numbers, enums of one, names of callback parameters, braces, includes.

    python3 tools/lint/one_form.py [--root DIR] [--summary] [--write-known] [--base REV]

A place is found when
  null      0 is assigned to, compared with, returned as or passed for a pointer: write NULL;
  shift     a shift count is hex: write it decimal;
  quantity  a position, a size or a time is set to or compared with a hex number below 0x1000, or WORLD_UNITS() takes one: write it
            decimal.  So do the calls and macros of SCREEN, which take positions and sizes on the screen or in video memory.  The
            name that takes the value decides (x, height, timer; u0, tex_v, right_u for a position in a texture), never the look of the number; an expression with a mask or
            a shift is passed over, and so are the middle of a mask (`x = rand() & 0xFF; x -= 0x80;`) and angles, scales, speeds and
            colours, which stay hex, and `u += 0xFF`, which is -1 in a byte;
  enum      an enum outside a routine has one enumerator: a single number is a #define, a set of numbers is an enum;
  callback  the parameters (ActorRecord *, ObjectPosition *, SpriteFrameState *, ActorRecord *) are not called body, position, sprite,
            actor, or the last two of (any, ObjectPosition *, SpriteFrameState *) not position, sprite; `unused_` may stand before each;
  brace     the opening brace of a routine stands on a line of its own;
  empty     two or more empty lines follow each other;
  include   a header is named again that the same file has included already, in the same #if or outside it.
src/sdk/ is read for null, brace, empty and include only, as its numbers and names are those of the library.

The program reads text and knows no types.  It is a guard for new code and no count of the tree: what clang finds is more (of 3,622
zeros that a compiler takes for pointers it saw about 2,900).  It does not see
  null      0 == p, (0), 0x0, (T *)0, return (0), (p = q) == 0, a ? p : 0, a global pointer, a pointer member in a macro, and a member
            or parameter that is a pointer in one record and a number in another (624 of the 4,390 names of pointers: next is one);
  shift     << (0x10);
  quantity  a number that is not the whole right side (x = y + 0x20, (0x20), a ? 0x20 : y), one on the left (0x20 < x), case 0x20, and
            that one quantity stands in two forms;
  enum      typedef enum { A = 1 } T; and an enum with a blank before it;
  callback  a routine with a fifth parameter, a pointer to a routine, (*f)(...), and a type that the prototype leaves without a name;
  brace     a brace with a blank before it or behind a comment;
  include   a header that comes again through another header.
Files that are not .c or .h are not read (include/ has three .inc files of the assembler).

tools/lint/one_form_known.tsv lists the places that stay: class, file, name (the routine, the enum or its enumerator, the macro, or `-`),
count, reason.  The check fails on more places than listed, on a row that lists more than there are, on a row that stands twice and on one
without a reason.  --write-known lowers and drops rows and never adds one.  --base REV compares the list with that of the revision REV (the
preflight gives its BASE): a row that it had not, or a higher count, is refused, so that the list only shrinks.  A row whose file,
name or both are others now counts as the same row when the old ones are gone from the tree and the new ones did not stand at REV; another
class never does.  When REV has no list the program says so: then every row has to be read.
Exit 0: nothing new; 1: new places, rows without a place or a list that grew; 2: usage, or a tree without sources.
"""
import argparse
import collections
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from bare_ids import grown, list_faults, renamed, split_arguments, strip, text_at  # noqa: E402

KNOWN = 'tools/lint/one_form_known.tsv'
# what is checked: a rule that is taken back leaves by its name here
CLASSES = ('null', 'shift', 'quantity', 'enum', 'callback', 'brace', 'empty', 'include')
TYPE = r'(?:(?:const|volatile|static|extern|register|struct|union|enum|unsigned|signed)\s+)*[A-Za-z_]\w*'
NOT_TYPE = {'return', 'else', 'case', 'goto', 'sizeof', 'do', 'typedef', 'define', 'include', 'if', 'while', 'for', 'switch'}
IS_TYPE = re.compile(r'^(?:const\s+)?(?:struct|union|enum)\b|(?:[A-Z]\w*|[su](?:8|16|32|64)|void|char|short|int|long|signed|unsigned|_t)$')
DECLARED = re.compile(r'(?<![\w.>*])(%s)(\s*\*[\s*]*|\s+)(?:const\s+)?(\w+)\s*(?=[;,=)\[:])' % TYPE)
CALLBACK = re.compile(r'\(\s*\*\s*(\w+)\s*(?:\[[^\]]*\]\s*)?\)\s*\(')
HEAD = re.compile(r'^([A-Za-z_][\w \t*]*?)\b(\w+)[ \t]*\(([^(){};]*)\)\s*([{;])', re.M)
PLACE = set('x y z x0 x1 x2 x3 y0 y1 y2 y3 z0 z1 z2 z3 height width depth radius distance row column'.split())
WHOLE = {'w', 'h', 'vx', 'vy', 'vz'}
TIME = set('timer ticks tick countdown lifetime delay duration elapsed age life frames'.split())
OTHER = set('or velocity speed accel acceleration angle rotation scale step shift flags kind index count phase heading color colour growth id '
            'mode bits rate delta sine rot angles'.split())
SMALL = re.compile(r'(?:(?<![-+*/&|^<>=!])=|[-+=!<>]=|(?<![<>-])[<>])\s*-?\s*0[xX][0-9A-Fa-f]{1,3}\b(?=\s*(?:[;,)?]|&&|\|\|))')
SCREEN = re.compile(r'\b(?:(?:WORLD_UNITS|SetGeomScreen)\(|(?:SetGeomOffset|RECT_WORD|GetClut)\((?:[^,()]*,)?|(?:MoveImage\([^,()]*,|GetTPage\([^,()]*,[^,()]*,)(?:[^,()]*,)?)\s*-?\s*0[xX][0-9A-Fa-f]')
TAKER = re.compile(r'(?:\w+(?:\[[^\[\]]*\])?(?:->|\.))*\w+\s*$')
CORNER = re.compile(r'[uv][0-3]$')
NOT_TEXTURE = {'or', 'shade', 'phase', 'base', 'boat', 'color', 'colour'}      # shade_u: u for unsigned
ONE = re.compile(r'^enum\b\s*\w*\s*\{[^{},]*,?\s*\}\s*;', re.M)
ACTOR = ('ActorRecord *', 'ObjectPosition *', 'SpriteFrameState *', 'ActorRecord *')


def declared(text, pointer_types):
    """(names declared as pointers, names declared as anything else)"""
    yes, no = set(CALLBACK.findall(text)), set()
    for m in DECLARED.finditer(text):
        words = m[1].split()
        if words[0] not in NOT_TYPE and words[-1] not in NOT_TYPE and ('*' not in m[2] or IS_TYPE.search(m[1])):      # `dx * distance` is a product
            (yes if '*' in m[2] or words[-1] in pointer_types else no).add(m[3])
    return yes, no


def bodies(text):
    """(head match, its text to the closing brace, offset of the brace) of every routine"""
    for m in HEAD.finditer(text):
        if m[4] == '{':
            end = re.compile(r'^\}', re.M).search(text, m.end())
            yield m, text[m.end():end.start() if end else len(text)], m.end()


class Pointers:
    """What the whole tree says is a pointer: members and globals, and the parameters of routines"""

    def __init__(self, texts):
        self.types = set()
        for t in texts:
            self.types |= set(re.findall(r'\btypedef\b[^;{}()]*\(\s*\*\s*(\w+)\s*\)', t))
        yes, no, self.parameters, bad = set(), set(), {}, set()
        for t in texts:
            a, b = declared(t, self.types)
            yes |= a
            no |= b
            for m in HEAD.finditer(t):
                at = tuple(i for i, p in enumerate(m[3].split(',')) if '*' in p or set(p.split()[:-1]) & self.types)
                if self.parameters.setdefault(m[2], at) != at:
                    bad.add(m[2])
        self.names = yes - no
        for n in bad:
            del self.parameters[n]
        self.parameters = {n: at for n, at in self.parameters.items() if at}


def null_places(text, known):
    member = re.compile(r'(?:->|\.)(\w+)(?:\[[^\[\]]*\])?\s*(?:[=!]=|=)\s*0\s*(?=[;,)?]|&&|\|\|)')
    local = re.compile(r'(?<![\w.>*])(?:(?<=\w )\*)?(\w+)\s*(?:[=!]=|=)\s*0\s*(?=[;,)?]|&&|\|\|)')
    for m in member.finditer(text):
        if m[1] in known.names and not re.search(r'[*(]\s*\*\s*[\w.>()\[\]-]*$', text[max(0, m.start() - 60):m.start()]):
            yield m.start(1)
    for head, body, at in bodies(text):
        yes, no = declared(head[3] + ')' + body, known.types)
        mine = yes - no
        for m in local.finditer(body):
            if m[1] in mine:
                before = body[max(0, m.start() - 40):m.start(1)].rstrip()
                if re.search(r'\*\s*\([^()]*\)$', before):       # *(s32 *)cursor = 0
                    continue
                if not before.endswith('*') or re.search(r'(?:^|[;{}(])\s*(?:struct\s+)?(?!return\b)[A-Za-z_]\w*\s*\*$', before):
                    yield at + m.start(1)
        if '*' in head[1] or head[1].split()[-1:] and head[1].split()[-1] in known.types:
            for m in re.finditer(r'\breturn\s+0\s*;', body):
                yield at + m.start()
        for m in re.finditer(r'(?<![\w.>])(\w+)\s*\(', body):
            want = known.parameters.get(m[1])
            args = split_arguments(body, m.end() - 1) if want else None
            for i in want or ():
                if args and i < len(args) and args[i] == '0':
                    yield at + m.start()


def words(name):
    return {w.lower() for w in re.split(r'_|(?<=[a-z])(?=[A-Z])', name) if w}


def texture(names):
    """The last name is a coordinate in a texture or a step along it; v alone is none (position->z.v is a 16.16 value)"""
    n, w = names[-1], words(names[-1])
    if n in ('u', 'v'):
        return names[-2:-1] == ['bytes']
    return bool(CORNER.match(n) or len(w) > 1 and w & {'u', 'v'} and not w & NOT_TEXTURE)


def quantity_places(text):
    for m in SCREEN.finditer(text):
        yield m.start()
    for m in SMALL.finditer(text):
        taker = TAKER.search(text, max(text.rfind('\n', 0, m.start()), m.start() - 120), m.start())
        if not taker or taker[0].isupper():                 # an enumerator or a macro
            continue
        before = text[max(0, m.start() - 200):taker.start()].rstrip()
        if m[0][:2] in ('+=', '-=') and before.endswith(';') and re.match(r'%s\s*=[^=].*(?<!&)&(?!&)' % re.escape(taker[0].strip()),
                                                                         before[max(before.rfind(c, 0, -1) for c in ';{}') + 1:].strip(), re.S):
            continue                                        # the middle of the mask in the statement before
        names = [re.sub(r'\[.*', '', n).strip() for n in re.split(r'->|\.', taker[0])]
        if names[-1] == 'i' and names[-2:-1] == ['w']:
            names = names[:-2]
        if texture(names) and re.match(r'\+=\s*0xFF\b', m[0]):
            continue                                        # -1 in a byte
        if texture(names) or names and (names[-1] in WHOLE or words(names[-1]) & (PLACE | TIME)) and not any(words(n) & OTHER for n in names[-3:]):
            yield m.start()


def callback_places(text):
    for m in HEAD.finditer(text):
        types, names = [], []
        for p in m[3].split(','):
            x = re.match(r'\s*(?:const\s+)?(?:struct\s+)?(\w+)\s*(\**)\s*(\w*)\s*$', p)
            types.append('%s %s' % (x[1], x[2]) if x else '')
            names.append(x[3] if x else '')
        want = ('body', 'position', 'sprite', 'actor') if tuple(types) == ACTOR else \
            (None, 'position', 'sprite') if len(types) == 3 and tuple(types[1:]) == ACTOR[1:3] else None
        if want and all(names) and any(w and n not in (w, 'unused_' + w) for w, n in zip(want, names)):
            yield m.start(2)


def names_of(text):
    """[(start, end, name)] of the routines, prototypes, enums and macros of a text, the outer ones first"""
    out = [(m.start(), at + len(body) + 1, m[2]) for m, body, at in bodies(text)]
    out += [(m.start(), m.end(), m[2]) for m in HEAD.finditer(text) if m[4] == ';']
    for m in re.finditer(r'\benum\b\s*(\w*)\s*\{\s*(\w*)[^{}]*\}', text):
        out.append((m.start(), m.end(), m[1] or m[2] or '-'))
    out += [(m.start(), m.end(), m[1]) for m in re.finditer(r'^[ \t]*#[ \t]*define[ \t]+(\w+)(?:[^\n\\]|\\\n|\\)*', text, re.M)]
    return out


def include_places(raw):
    """The #include lines whose header the file has included before, where that earlier line holds as well"""
    found, branch, seen, at, number = [], [], {}, 0, 0
    for line in raw.splitlines(True):
        m = re.match(r'[ \t]*#[ \t]*(if|elif|else|endif|include)(?:n?def)?\b[ \t]*(["<][^">]+[">])?', line)
        if m and m[1] == 'include' and m[2]:
            if any(tuple(branch[:len(b)]) == b for b in seen.get(m[2], ())):
                found.append(at)
            seen.setdefault(m[2], []).append(tuple(branch))
        elif m:
            number += 1
            if m[1] != 'if' and branch:
                branch.pop()
            if m[1] != 'endif':
                branch.append(number)
        at += len(line)
    return found


def places(name, raw, known):
    """[(class, offset)] of one file"""
    text = strip(raw)
    found = [('null', p) for p in null_places(text, known)]
    if not name.startswith(('src/sdk/', 'include/sdk/')):
        found += [('shift', m.start()) for m in re.finditer(r'(?:<<|>>)=?\s*0[xX]', text)]
        found += [('quantity', p) for p in quantity_places(text)]
        found += [('callback', p) for p in callback_places(text)]
        found += [('enum', m.start()) for m in ONE.finditer(text)]
    found += [('brace', m.start() + 1) for m in re.finditer(r'(?<=\))[ \t]*\n\s*\{', text) if text[m.end() - 2] == '\n']
    found += [('empty', m.start()) for m in re.finditer(r'(?<=\n)(?:[ \t]*\n){2,}', raw)]
    found += [('include', p) for p in include_places(raw)]
    return sorted({x for x in found if x[0] in CLASSES}, key=lambda x: x[1])


def scan(root):
    """[(class, file, name, line, text)] over src/ and include/"""
    root = Path(root)
    raw = {str(p.relative_to(root)): p.read_text(errors='surrogateescape')
           for d in ('src', 'include') for p in sorted((root / d).rglob('*.[ch]'))}
    known = Pointers([strip(t) for t in raw.values()])
    out = []
    for name, t in raw.items():
        found = places(name, t, known)
        spans = names_of(strip(t)) if found else ()
        for cls, at in found:
            line = t.count('\n', 0, at) + 1
            inside = [(a, who) for a, b, who in spans if a <= at < b] if cls not in ('empty', 'include') else ()
            out.append((cls, name, max(inside)[1] if inside else '-', line, ' '.join(t.split('\n')[line - 1].split())[:120]))
    return out


def known_rows(text):
    rows = []
    for line in text.splitlines():
        if line and not line.startswith(('#', 'class\t')):
            cls, name, who, count, reason = line.split('\t')
            rows.append((cls, name, who, int(count), reason))
    return rows


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--root', default='.')
    ap.add_argument('--summary', action='store_true', help='the number of places of each class')
    ap.add_argument('--write-known', action='store_true', help='lower and drop rows whose places are gone')
    ap.add_argument('--base', metavar='REV', help='compare the list with that of this revision')
    a = ap.parse_args(argv)
    known = Path(a.root) / KNOWN
    rows, found = known_rows(known.read_text() if known.exists() else ''), scan(a.root)
    if not any(Path(a.root).glob('src/**/*.c')):
        print('%s holds no source under src/' % a.root, file=sys.stderr)
        return 2
    faults = list_faults(rows, 3)
    before = text_at(a.root, a.base, KNOWN) if a.base else ''
    if a.base and not before:
        print('%s: %s has no such list: not compared, its rows have to be read' % (KNOWN, a.base))
    if before:
        faults += grown(rows, known_rows(before), 3, renamed(a.root, 1, 2, a.base))
    have = collections.Counter(x[:3] for x in found)
    allowed = {r[:3]: r[3] for r in rows}
    new = [x for x in found if have[x[:3]] > allowed.get(x[:3], 0)]
    gone = [r for r in rows if have[r[:3]] < r[3]]
    if a.write_known and gone:
        head = [x for x in known.read_text().splitlines() if x.startswith(('#', 'class\t'))]
        keep = ['\t'.join((*r[:3], str(min(r[3], have[r[:3]])), r[4])) for r in rows if have[r[:3]]]
        known.write_text('\n'.join(head + keep) + '\n')
        gone = []
    for cls, name, who, line, text in new:
        print('%s:%d: %s: %s: %s' % (name, line, who, cls, text))
    for cls, name, who, n, _ in gone:
        print('%s: %s: %s is listed %d time(s) and found %d: run --write-known' % (name, who, cls, n, have[cls, name, who]))
    for fault in faults:
        print('%s: %s' % (KNOWN, fault))
    if a.summary:
        total = collections.Counter(x[0] for x in found)
        print(' '.join('%s %d' % (c, total[c]) for c in CLASSES))
    print('one form: %d places, %d listed, %d new, %d rows without a place' % (len(found), sum(allowed.values()), len(new), len(gone)))
    return 1 if new or gone or faults else 0


if __name__ == '__main__':
    sys.exit(main())
