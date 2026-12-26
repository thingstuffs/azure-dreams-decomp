#!/usr/bin/env python3
"""A new union of record pointers that a member of the same record selects is data, not a disguised cast.

    split(root, messages) -> (the messages that still refuse, [(site, selector, two functions)])

debt_check refuses every new union that holds two pointer types (`pointer_pun`).  One passes when that is its only reason and
  (a) its live row in ledger/unions.jsonl names a `selector`, a plain integer member of the record that holds the union,
      or a pointer in it to a record type with a name, which selects by being null or not;
  (b) every arm is a pointer to a record type with a name, each to a different one;
  (c) in at least two functions the source tests that selector (`if ... else` or `?:`) and reads one arm on one side and
      another arm on the other, all of the same object.  This is read from the text; the row's word does not count.
Everything else stays refused, and the message then says which part is missing."""
import json
from pathlib import Path
import re
import sys

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / 'typing')]
import debt_check as D  # noqa: E402
import union_census as U  # noqa: E402

MESSAGE = re.compile(r'^(?P<site>(?P<file>[^:]+)::(?P<owner>\w+)\.(?P<path>[\w.<>]+)#(?P<n>\d+)): new bad-label union \(pointer_pun\)$')
ASSIGN = {'=', '+=', '-=', '*=', '/=', '%=', '&=', '|=', '^=', '<<=', '>>=', '++', '--'}
CONDITIONAL = re.compile(r'^[ \t]*#[ \t]*(?:if|el|endif)', re.M)


class Refused(Exception):
    pass


class Text:
    """Tokens of one file with the brackets paired both ways."""
    def __init__(self, text):
        self.text = text
        self.tokens = D.c.lex(text)
        self.values = [t.value for t in self.tokens]
        self.pairs = D.c.pairs_of(self.tokens)[0]
        self.back = {b: a for a, b in self.pairs.items()}


def records(root, name):
    """{(file, position)} of the struct definitions a type name stands for."""
    found = set()
    for path in sorted((root / 'include').rglob('*.h')):
        text = path.read_text(errors='replace')
        if not re.search(r'\b%s\b' % re.escape(name), text):
            continue
        t = Text(text)
        for row in D.aggregates(t.tokens, t.pairs):
            tag = t.values[row['start'] + 1] if t.values[row['start'] + 1] != '{' else None
            alias = U.after_brace(t.tokens, row['end']) if row['start'] and t.values[row['start'] - 1] == 'typedef' else None
            if row['kind'] == 'struct' and name in (tag, alias):
                found.add((path, row['start']))
    return found


def union_of(root, file, owner, member):
    """(members of the record that holds the union, arms of the union)."""
    t = Text((root / file).read_text(errors='replace'))
    aggregates = D.aggregates(t.tokens, t.pairs)
    for row in aggregates:
        if row['kind'] != 'union' or U.after_brace(t.tokens, row['end']) != member:
            continue
        above = min((r for r in aggregates if r['body'] < row['start'] < r['end']), key=lambda r: r['end'] - r['body'], default=None)
        if above and above['kind'] == 'struct' and above['name'] == owner:
            return (U.member_decls(t.tokens, t.pairs, above['body'], above['end']),
                    U.member_decls(t.tokens, t.pairs, row['body'], row['end']))
    raise Refused('it is no member of a named record')


def bare(values):
    """The expression without the brackets around the whole of it."""
    while len(values) > 1 and values[0] == '(' and values[-1] == ')':
        depth = 0
        for i, v in enumerate(values):
            depth += (v == '(') - (v == ')')
            if not depth:
                break
        if i != len(values) - 1:
            break
        values = values[1:-1]
    return values


def objects(t, i):
    """The object whose member the accessor at token i reads, as one spelling: `(&x)->m`, `x.m` and `(*&x).m` agree."""
    stop, j = i, i - 1
    while j >= 0:
        if t.values[j] in {')', ']'} and j in t.back:
            j = t.back[j]
            if t.values[j] == '[' or (j and t.tokens[j - 1].kind == 'id' and t.values[j - 1] not in D.c.CONTROL):
                j -= 1
                continue
        elif t.tokens[j].kind != 'id':
            return None
        if j and t.values[j - 1] in {'.', '->'}:
            j -= 2
            continue
        break
    values = bare(t.values[max(j, 0):stop])
    if t.values[i] == '->':
        values = bare(values[1:]) if values[:1] == ['&'] else ['*'] + values
    elif values[:1] == ['*'] and bare(values[1:])[:1] == ['&']:
        values = bare(bare(values[1:])[1:])
    elif values[:1] == ['*']:
        values = ['*'] + bare(values[1:])
    return tuple(values) or None


def tested(t, start, end, selector, pointer=False):
    """The object whose selector the condition tests, when the condition is that test and nothing else.  A pointer only against null."""
    while end - start > 1 and t.values[start] == '(' and t.pairs.get(start) == end - 1:
        start, end = start + 1, end - 1
    if t.values[start] == '!':
        start += 1
    elif end - start > 2 and t.values[end - 2] in {'==', '!='} and (
            t.values[end - 1] in {'0', 'NULL'} if pointer else t.tokens[end - 1].kind in {'id', 'number'}):
        end -= 2
    while end - start > 1 and t.values[start] == '(' and t.pairs.get(start) == end - 1:
        start, end = start + 1, end - 1
    if end - start < 3 or t.values[end - 1] != selector or t.values[end - 2] not in {'.', '->'}:
        return None
    found = objects(t, end - 2)
    whole = 0 if found is None else sum(v not in '()&*' for v in t.values[start:end - 2])
    return found if found and whole == sum(v not in '()&*' for v in found) else None


def arms_read(t, start, end, member, arms, of):
    """Arms of `of` that the tokens read; None when an arm is written or the object changes on the way."""
    names, found = {v for v in of if re.fullmatch(r'[A-Za-z_]\w*', v)}, set()
    for i in range(start, end):
        if t.values[i] in names and t.values[i - 1] not in {'.', '->'} and (
                t.values[i + 1] in ASSIGN or t.values[i - 1] in {'++', '--'}):
            return None
        if (t.values[i] in {'.', '->'} and t.values[i + 1:i + 3] == [member, '.'] and t.values[i + 3] in arms
                and objects(t, i) == of):
            if t.values[i + 4] in ASSIGN:
                return None
            found.add(t.values[i + 3])
    return found


def statement(t, i, end):
    """Index after the statement that starts at token i."""
    if t.values[i] == '{':
        return t.pairs[i] + 1
    if t.values[i] in {'if', 'for', 'while', 'switch'} and i + 1 in t.pairs:
        j = statement(t, t.pairs[i + 1] + 1, end)
        return statement(t, j + 1, end) if t.values[i] == 'if' and j < end and t.values[j] == 'else' else j
    if t.values[i] == 'do':
        i = statement(t, i + 1, end)
    while i < end and t.values[i] != ';':
        i = t.pairs[i] + 1 if i in t.pairs else i + 1
    return i + 1


def choices(t, start, end):
    """(condition, one side, other side) as token ranges, of every if/else and ?: between the two tokens."""
    for i in range(start, end):
        if t.values[i] == 'if' and i + 1 in t.pairs:
            close = t.pairs[i + 1]
            other = statement(t, close + 1, end)
            if other < end and t.values[other] == 'else':
                yield (i + 2, close), (close + 1, other), (other + 1, statement(t, other + 1, end))
        elif t.values[i] == '?':
            j = i - 1
            while j > start and t.values[j] not in ASSIGN | {';', ',', '?', ':', '{', '}', '(', '[', 'return'}:
                j = t.back[j] - 1 if j in t.back else j - 1
            colon, depth = i + 1, 1
            while colon < end:
                depth += (t.values[colon] == '?') - (t.values[colon] == ':')
                if not depth:
                    break
                colon = t.pairs[colon] + 1 if colon in t.pairs else colon + 1
            last = colon + 1
            while last < end and t.values[last] not in {';', ',', ')', ']', '}', ':'}:
                last = t.pairs[last] + 1 if last in t.pairs else last + 1
            yield (j + 1, i), (i + 1, colon), (colon + 1, last)


def readers(root, member, arms, selector, pointer=False):
    """Names of the functions that test the selector and read two different arms by the outcome."""
    found = set()
    for path in sorted((root / 'src').rglob('*.c')):
        text = path.read_text(errors='replace')
        if not all(re.search(r'\b%s\b' % w, text) for w in (member, selector)):
            continue
        t = Text(text)
        for _, name, start, end, _ in D.c.definitions(t.tokens, t.pairs):
            if CONDITIONAL.search(text, t.tokens[start].pos, t.tokens[end].pos):
                continue
            for condition, one, other in choices(t, start, end):
                of = tested(t, *condition, selector, pointer)
                sides = [arms_read(t, *side, member, arms, of) for side in (one, other)] if of else [None]
                if all(s and len(s) == 1 for s in sides) and sides[0] != sides[1]:
                    found.add(t.values[name])
    return sorted(found)


def record_pointed_to(root, kind):
    """The one definition of the record a pointer type names, () when it is no pointer to a record with a name."""
    m = re.fullmatch(r'(?:const )?(?:struct )?(\w+) (?:const )?\*', kind)
    found = records(root, m[1]) if m else ()
    return found if len(found) == 1 else ()


def judge(root, rows, file, owner, path, ordinal):
    """(selector, functions) of a union that passes; raises Refused with the missing part."""
    if '.' in path or ordinal != '1':
        raise Refused('it is no direct member of a named record, or not the only one of that name')
    found = [r for r in rows if r['id'] == '%s::%s.%s' % (file, owner, path) and r.get('status') == 'proven']
    selector = found[0].get('selector') if len(found) == 1 else None
    if not isinstance(selector, str):
        raise Refused('its row in ledger/unions.jsonl names no selector')
    members, arms = union_of(root, file, owner, path)
    types = [m['type'] for m in members if m['name'] == selector]
    pointer = len(types) == 1 and bool(record_pointed_to(root, types[0]))
    if not pointer and not any(kind in D.INTEGER_TYPES for kind in types):
        raise Refused('the selector %s is no plain integer member of %s, and no pointer in it to a named record' % (selector, owner))
    kinds = []
    for arm in arms:
        kind = record_pointed_to(root, arm['type'])
        if not kind or kind in kinds:
            raise Refused('the arm %s is no pointer to a named record type of its own' % arm['name'])
        kinds.append(kind)
    names = {a['name'] for a in arms}
    for r in rows:
        if r is not found[0] and r.get('status') != 'retired' and r['path'].split('.')[-1] == path \
                and len(names & {m['name'] for m in r['members']}) > 1:
            raise Refused('%s has a member and arms of the same names, so the text does not tell them apart' % r['id'])
    functions = readers(root, path, names, selector, pointer)
    if len(functions) < 2:
        raise Refused('%s test(s) %s and read(s) two arms by the outcome; two functions must'
                      % (functions[0] if functions else 'no function', selector))
    return selector, functions


def split(root, messages):
    root, kept, passed, rows = Path(root), [], [], None
    for message in messages:
        m = MESSAGE.match(message)
        if m:
            if rows is None:
                ledger = root / 'ledger/unions.jsonl'
                rows = [json.loads(line) for line in ledger.read_text().splitlines() if line.strip()] if ledger.exists() else []
            try:
                selector, functions = judge(root, rows, m['file'], m['owner'], m['path'], m['n'])
                passed.append((m['site'], selector, functions[:2]))
                continue
            except Refused as why:
                message += '; ' + str(why)
        kept.append(message)
    return kept, passed
