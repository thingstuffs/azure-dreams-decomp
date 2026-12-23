#!/usr/bin/env python3
"""Every .c and .inc file under src/ has a reader, and no routine of a module stands twice.

    python3 tools/lint/source_readers.py [--root DIR] [--list]

A file is read when a recipe of the generated build graph (overlay or executable, a placed copy through its owner) or a unit of
a decoded image compiles or includes it.  `make configure` writes the graph; without it the check stops with status 2.

  UNREAD   nothing compiles or includes the file: an edit there changes nothing and no compare can see it
  MEMBER   a module member has its own file, the module's unit does not include it, and nothing else compiles it
  TWICE    a module member's routine has a body in its own file and in the module's unit: the two texts can drift apart

unread_sources.tsv lists the files that are accepted, one `path<tab>reason` a line.  A line that no longer hits is an error, and
so is any length other than ALLOWED: the list may only get shorter, and ALLOWED goes down with it.
"""
import argparse
import json
import os
from pathlib import Path
import re
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / 'build'))
from affected import Graph  # noqa: E402

ALLOWED = 13
LIST = 'tools/lint/unread_sources.tsv'
INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*"([^"\n]+)"', re.M)
NOT_CODE = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
BODY = re.compile(r'^(?![ \t#}])[^;{}()=]*?\b(\w+)[ \t\n]*\([^;{}]*\)\s*(?:[^;{}()=]+;\s*)*\{', re.M)


def text_of(root, name):
    return (Path(root) / name).read_text(encoding='utf-8', errors='replace')


def bodies(text):
    """Names of the functions that the text defines, old-style parameter lists too."""
    return set(BODY.findall(NOT_CODE.sub(lambda m: ' ' if m[0][0] == '/' else '""', text)))


def closure(root, names):
    """names and every file of the tree that they include, directly or not."""
    seen, pending = set(), list(names)
    while pending:
        name = pending.pop()
        if name in seen or not (Path(root) / name).is_file():
            continue
        seen.add(name)
        for target in INCLUDE.findall(text_of(root, name)):
            pending += [os.path.normpath(os.path.join(d, target)) for d in (os.path.dirname(name), 'include', 'src')]
    return seen


def decoded_units(root):
    """Sources of the units of the decoded images (config/decoded/*.json)."""
    return {unit['source'] for path in sorted((Path(root) / 'config/decoded').glob('*.json'))
            for unit in json.loads(path.read_text()).get('units', [])}


def readers(root):
    """Every file that a recipe of the graph or a decoded unit reads.

    A recipe's own dependency list does not answer this: the recipe of a module's unit lists the files of its members too, also
    where the unit holds the routines itself.  What counts is the compiled source, the owner of a placed copy, the inputs that a
    generated source is made of, and what these include.
    """
    graph = Graph(root)
    if not graph.recipes:
        raise FileNotFoundError('the build graph has no recipes; run make configure')
    names = {n for spec in graph.recipes.values() for n in (graph.compile_source(spec), (spec.get('projection') or {}).get('owner')) if n}
    pending = list(names)
    while pending:
        group = graph.producer(pending.pop())
        if group:
            added = set(group['inputs']) - names
            names |= added
            pending.extend(added)
    files = {real for n in names for real in graph.identities(n) if real.startswith(('src/', 'include/'))}
    return closure(root, files | decoded_units(root))


def modules(root):
    return json.loads((Path(root) / 'config/overlays/modules.json').read_text())['modules']


def findings(root, read, table):
    """{file: [(kind, explanation)]}"""
    out = {}
    for path in sorted((Path(root) / 'src').rglob('*')):
        name = path.relative_to(root).as_posix()
        if path.suffix in ('.c', '.inc') and name not in read:
            out.setdefault(name, []).append(('UNREAD', 'nothing compiles or includes it'))
    for module in table:
        unit = module['source']
        own = sorted({m['source'] for m in module['members']} - {unit})
        if not own:
            continue
        inside, defined = closure(root, [unit]), bodies(text_of(root, unit))
        for name in own:
            if name in inside or not (Path(root) / name).is_file():
                continue
            if name not in read:
                out.setdefault(name, []).append(('MEMBER', 'its unit %s does not include it' % unit))
            for routine in sorted(bodies(text_of(root, name)) & defined):
                out.setdefault(name, []).append(('TWICE', '%s has a body in %s too' % (routine, unit)))
    return out


def accepted(text):
    """{file: reason} and the errors of the list itself."""
    rows, errors = {}, []
    for number, line in enumerate(text.splitlines(), 1):
        if not line.strip() or line.startswith('#'):
            continue
        name, _, reason = line.partition('\t')
        if not reason.strip():
            errors.append('%s:%d: no reason for %s' % (LIST, number, name))
        if name in rows:
            errors.append('%s:%d: %s stands twice' % (LIST, number, name))
        rows[name] = reason
    return rows, errors


def check(found, rows, allowed=ALLOWED):
    errors = ['%s %s: %s' % (kind, name, why) for name in sorted(set(found) - set(rows)) for kind, why in found[name]]
    errors += ['%s: %s is read now, or gone; take its line out and lower ALLOWED' % (LIST, name) for name in sorted(set(rows) - set(found))]
    if len(rows) != allowed:
        errors.append('%s has %d files, ALLOWED is %d; the list may only get shorter' % (LIST, len(rows), allowed))
    return errors


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    parser.add_argument('--root', type=Path, default=HERE.parents[1])
    parser.add_argument('--list', action='store_true', help='print every hit, the accepted ones too')
    args = parser.parse_args(argv)
    root = args.root.resolve()
    try:
        found = findings(root, readers(root), modules(root))
    except FileNotFoundError as error:
        print('source_readers: %s' % error, file=sys.stderr)
        return 2
    rows, errors = accepted(text_of(root, LIST))
    if args.list:
        for name in sorted(found):
            print('\n'.join('%s %s: %s' % (kind, name, why) for kind, why in found[name]))
    errors += check(found, rows)
    print('\n'.join(errors) if errors else 'source readers OK: %d accepted' % len(rows))
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main())
