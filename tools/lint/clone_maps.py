#!/usr/bin/env python3
"""The symbol maps of ledger/clone_sources.jsonl follow symbols that got another name.

    clone_maps.py --base REV [--root R] (--check | --write)

A copy's map takes the object symbols of its donor to the symbols of the copy.  When a rename respells one of them, the
pair is respelled too.  The proof is the text at REV: at the same token of the two definitions the map of REV took the
one symbol to the other, so the new pair names the same two places.  Refused, and nothing written: a definition with
another number of tokens, a pair that REV's map did not hold, a symbol whose old name is still used beside the new one,
one donor symbol for two copy symbols.
tools/lint/ledger_rekey.py runs this step when it has a --base.  Exit: 0 done or nothing to do, 1 --check found maps to
respell, 2 refused.
"""
import argparse
import io
import json
from pathlib import Path
import subprocess
import sys
import tarfile
import tempfile

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(HERE.parent))
sys.path.insert(0, str(HERE.parent / 'build'))      # name_inputs, for a tree that is only a folder of sources
import atomic_io  # noqa: E402
import clone_sources as C  # noqa: E402

FOLDERS = ('src', 'include', 'config', 'ledger')


class Side:
    """The definitions of one tree: tokens, spelled name and module tag of a ledger address, and its name table."""
    def __init__(self, root):
        import placed_copies as P
        self.root, self.rows, self.table, self.copies = root, P.Rows(root), C._table(root), C._copies(root)

    def __call__(self, address, row):
        hit, why = C.locate(self.rows, self.root, address, row, self.table, self.copies)
        if not hit:
            raise LookupError(f'{address}: {why}')
        return C.definition_tokens(hit[2], hit[1]), hit[1], C.module_tag(hit[0])


def respell(donor_was, copy_was, donor, copy, map_was, map_now, table_was, table):
    """(new map, pairs, dropped keys, refusal) of one copy.  Each definition is (tokens, name, module tag); a token is
    (spelling, kind, is a member)."""
    was, now = (lambda s: table_was.get(s, s)), (lambda s: table.get(s, s))
    if len({len(d[0]) for d in (donor_was, copy_was, donor, copy)}) != 1:
        return None, {}, set(), 'another number of tokens'
    pairs, live, spelled = {}, set(), [{t[0] for t in d[0] if not t[2]} for d in (donor, copy)]
    for old_a, old_b, (a, kind_a, member_a), (b, _, member_b) in zip(donor_was[0], copy_was[0], donor[0], copy[0]):
        if kind_a != 'id' or member_a:
            continue
        live.add(now(a))
        if member_b:
            continue
        same = a == b and not (now(a) in map_now and now(a) not in pairs)
        if same or (a, b) == (donor[1], copy[1]) or map_now.get(now(a), now(a)) == now(b):
            continue
        if map_was.get(was(old_a[0]), was(old_a[0])) != was(old_b[0]):
            return None, {}, set(), f'{a} and {b} were not a pair before'
        for old, new, words in ((old_a[0], a, spelled[0]), (old_b[0], b, spelled[1])):
            if old != new and old in words:
                return None, {}, set(), f'{new} stands for one use of {old} only: not a rename'
        if pairs.setdefault(now(a), now(b)) != now(b):
            return None, {}, set(), f'{a} goes to {pairs[now(a)]} and {now(b)}'
    before = {was(t[0]) for t in donor_was[0]}
    gone = {k for k in map_now if k not in live and k not in table_was and k in before}
    new = {k: v for k, v in map_now.items() if k not in gone}
    new.update(pairs)
    left = C.compare(donor[0], copy[0], donor[1], copy[1], new, table, (donor[2], copy[2]))
    return (None, {}, set(), f'still {left[0]}') if left else (dict(sorted(new.items())), pairs, gone, '')


def follow(families_was, text, before, after):
    """(new ledger text, [line per respelled copy], [refusals]).  `before` and `after` are Sides."""
    old = {f['donor'] + f['row']: {c['address'] + c['row']: c for c in f['copies']} for f in families_was}
    out, done, refused = [], [], []
    for line in text.splitlines(True):
        family = json.loads(line) if line.strip() else None
        touched = False
        for copy in family['copies'] if family else ():
            who = copy['address']
            try:
                donor_now, copy_now = after(family['donor'], family['row']), after(who, copy['row'])
                if not C.compare(donor_now[0], copy_now[0], donor_now[1], copy_now[1], copy.get('map', {}), after.table,
                                 (donor_now[2], copy_now[2])):
                    continue
                map_was = old[family['donor'] + family['row']][who + copy['row']].get('map', {})
                new, pairs, gone, why = respell(before(family['donor'], family['row']), before(who, copy['row']), donor_now,
                                                copy_now, map_was, copy.get('map', {}), before.table, after.table)
            except LookupError as error:
                new, why = None, f'no definition or no earlier row ({error})'
            if new is None:
                refused.append(f'{who}: {why}')
                continue
            copy['map'], touched = new, True
            done.append('%s: %s; no longer used: %s' % (who, ', '.join('%s -> %s' % p for p in sorted(pairs.items())) or 'no new pair',
                                                       ', '.join(sorted(gone)) or 'none'))
        if touched:
            spacing = (', ', ': ') if '": ' in line else (',', ':')
            plain = line.isascii()
            ordered = json.dumps(json.loads(line), sort_keys=True, separators=spacing, ensure_ascii=plain) + '\n' == line
            line = json.dumps(family, sort_keys=ordered, separators=spacing, ensure_ascii=plain) + '\n'
        out.append(line)
    return ''.join(out), done, refused


def step(root, base):
    """(new text or None when the tree has no such ledger, lines, refusals) for the tree at root against REV."""
    path = Path(root) / C.LEDGER
    if not path.is_file():
        return None, [], []
    with tempfile.TemporaryDirectory(prefix='clone_maps.') as folder:
        archive = subprocess.run(['git', '-C', str(root), 'archive', base, *FOLDERS], capture_output=True, check=True).stdout
        with tarfile.open(fileobj=io.BytesIO(archive)) as tar:
            tar.extractall(folder, filter='data')
        return follow(C.load(Path(folder)), path.read_text(), Side(Path(folder)), Side(Path(root)))


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--root', type=Path, default=HERE.parents[1])
    parser.add_argument('--base', required=True)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument('--check', action='store_true')
    mode.add_argument('--write', action='store_true')
    args = parser.parse_args(argv)
    text, done, refused = step(args.root, args.base)
    print('\n'.join(done + ['REFUSED ' + x for x in refused] + [f'clone maps that follow: {len(done)}, refused: {len(refused)}']))
    if refused:
        return 2
    if args.write and done:
        atomic_io.write_text(args.root / C.LEDGER, text)
    return 1 if args.check and done else 0


if __name__ == '__main__':
    sys.exit(main())
