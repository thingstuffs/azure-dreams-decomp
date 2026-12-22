#!/usr/bin/env python3
"""A union that BASE's debt baseline lists (bad_label_sites) keeps its listing when its member is renamed, and only then.

    follow(baseline, root, base) -> (the baseline with the renamed sites, [(old site, new site)])

BASE's list names a union by the path of its member (`file::Owner.member#n`), so a pure rename of that member reads as a
new site.  A listed site follows the rename when all of this holds, all read from the two committed trees:
  - same file and same owner record, and the member stands at the same offset (clang, both trees);
  - the old union is gone from the file, and the new name named no union there at BASE;
  - the union has no reason it did not have, no more arms than before and no arm of another type (names may differ).
Anything else, a layout clang cannot answer included, leaves the list as it was: the check then refuses the new site.
Nothing is added to the list: one old site becomes one new site."""
import os
import re
import subprocess
import sys
import tempfile
from collections import Counter
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import debt_check as D  # noqa: E402

ORDINAL = re.compile(r'#\d+$')


def arms(tokens, pairs, opening):
    """Counter of the union's arms without their names. An arm that is no plain declaration counts with every token."""
    out, start, i, close = Counter(), opening + 1, opening + 1, pairs[opening]
    top = []
    while i < close:
        if tokens[i].value in {'{', '(', '['} and i in pairs:
            i = pairs[i] + 1
            continue
        if tokens[i].value == ';':
            values = [t.value for t in tokens[start:i]]
            stop = next((j for j in top if values[j - start] in {'[', ':'}), i)
            names = [j for j in top if j < stop and tokens[j].kind == 'id']
            opened = [j for j in range(start, i) if tokens[j].value == '(' or tokens[j].value == ',']
            nested = {k for j in range(start, i) if tokens[j].value == '{' and j in pairs for k in range(j, pairs[j])}
            if names and not set(opened) - nested:
                del values[names[-1] - start]
            if values:
                out[tuple(values)] += 1
            start, top = i + 1, []
        else:
            top.append(i)
        i += 1
    return out


def unions(rel, text):
    """{identity without the file: dict(line, reasons, arms)} of the named unions of one file, listed or not."""
    tokens = D.c.lex(text)
    pairs = D.c.pairs_of(tokens)[0]
    reasons = {row['site'].split('::', 1)[1]: set(row['reasons']) for row in D.union_sites(rel, text, tokens, pairs)[1]}
    found = {}
    for identity, opening in identities(rel, tokens, pairs):
        found[identity] = dict(reasons=reasons.get(identity, set()), arms=arms(tokens, pairs, opening))
    return found


def identities(rel, tokens, pairs):
    """(Owner.path#n, index of the opening brace) of every braced union, spelled as debt_check.union_sites does."""
    definitions, counts = D.aggregates(tokens, pairs), Counter()
    for row in definitions:
        if row['kind'] != 'union' or not D.union_fields(tokens, pairs, row['body']):
            continue
        above = sorted((r for r in definitions if r['body'] < row['start'] < r['end']), key=lambda r: r['start'])
        alone = row['start'] > 0 and tokens[row['start'] - 1].value == 'typedef'
        owner = next((r['name'] for r in above if r['name']), (row['name'] if alone else None) or Path(rel).stem)
        steps = [D.after_brace(tokens, r['end']) or r['name'] for r in above[1:]]
        name = '%s.%s' % (owner, '.'.join([s for s in steps if s] + [D.after_brace(tokens, row['end']) or row['name'] or '<anonymous>']))
        counts[name] += 1
        yield '%s#%d' % (name, counts[name]), row['body']


def offset(tree, rel, identity):
    """Offset of Owner.path in the tree's file by clang, or None."""
    owner, _, path = ORDINAL.sub('', identity).partition('.')
    if not re.fullmatch(r'\w+', owner) or not re.fullmatch(r'\w+(?:\.\w+)*', path):
        return None
    clang = os.environ.get('LEDGER_INTEGRITY_CLANG', 'clang')
    with tempfile.TemporaryDirectory() as td:
        unit = Path(td) / 'offset.c'
        for tag in ('', 'struct '):
            unit.write_text('#include "%s"\nchar label_offset[__builtin_offsetof(%s%s, %s) + 1] = {1};\n'
                            % ((Path(tree) / rel).resolve(), tag, owner, path))
            try:
                p = subprocess.run([clang, '--target=mipsel-unknown-none', '-w', '-S', '-emit-llvm', '-I', 'include', '-o', '-',
                                    str(unit)], cwd=tree, capture_output=True, text=True, errors='replace')
            except OSError:
                return None
            m = re.search(r'^@label_offset = .*?\[(\d+) x i8\]', p.stdout, re.M)
            if p.returncode == 0 and m:
                return int(m[1]) - 1
    return None


def git(root, *argv):
    return subprocess.run(['git', '-C', str(root), *argv], check=True, capture_output=True).stdout


def follow(baseline, root, base):
    listed = baseline.get('bad_label_sites', [])
    changed = set(git(root, 'diff', '--name-only', '--no-renames', '--diff-filter=M', base, 'HEAD', '--', 'src', 'include').decode().split('\n'))
    moved, taken = [], set(listed)
    with tempfile.TemporaryDirectory() as td:
        trees = {}

        def tree(rev):
            if rev not in trees:
                trees[rev] = Path(td) / ('tree%d' % len(trees))
                trees[rev].mkdir()
                tar = git(root, 'archive', rev, '--', 'include')
                subprocess.run(['tar', '-x', '-C', str(trees[rev])], input=tar, check=True)
            return trees[rev]

        def place(rev, rel, identity):
            path = tree(rev) / rel
            if not path.exists():
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(git(root, 'show', '%s:%s' % (rev, rel)))
            return offset(tree(rev), rel, identity)

        for rel in sorted({s.split('::')[0] for s in listed} & changed):
            old = unions(rel, git(root, 'show', '%s:%s' % (base, rel)).decode(errors='replace'))
            new = unions(rel, git(root, 'show', 'HEAD:' + rel).decode(errors='replace'))
            gone = [s.split('::', 1)[1] for s in listed if s.startswith(rel + '::')]
            gone = [i for i in gone if i in old and i not in new]
            for name in [i for i, u in new.items() if u['reasons'] and i not in old]:
                same = [i for i in gone if i.split('.')[0] == name.split('.')[0]
                        and new[name]['reasons'] <= old[i]['reasons'] and not new[name]['arms'] - old[i]['arms']]
                at = place('HEAD', rel, name) if same else None
                same = [i for i in same if at is not None and place(base, rel, i) == at]
                if len(same) != 1 or '%s::%s' % (rel, name) in taken:
                    continue
                gone.remove(same[0])
                moved.append(('%s::%s' % (rel, same[0]), '%s::%s' % (rel, name)))
    if not moved:
        return baseline, []
    names = dict(moved)
    return dict(baseline, bad_label_sites=sorted(names.get(s, s) for s in listed)), moved
