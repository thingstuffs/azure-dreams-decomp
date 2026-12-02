#!/usr/bin/env python3
"""Move an #include a rewrite added to a merged TU into the TU's leading include block.

    merged_include_hoist.py [--root DIR] [--base REV] [--check] [FILE ...]

A merged TU (a `tu_new` of ledger/layout_inline.jsonl) is compiled as a whole for its own image and, for
each member placed in another image, as a placement copy: the TU's leading text (every byte before the
first member's extent) plus that member's own extent.  A declaration rewrite that adds `#include "h"`
after the TU's last leading include puts the line at the first member's extent boundary, and
tools/typing/refresh_layout_inline.py then assigns it to the first member: every other member's copy
loses the declaration (an implicit declaration, a different object).  This tool moves every #include line
that is new since --base and stands after the last leading include of --base to just before that include,
so it sits inside the leading block and every copy sees it.  Run refresh_layout_inline.py afterwards.

FILEs default to the merged TUs that differ from --base.  --check lists the moves without writing (exit 1
when any).  A merged TU whose leading block holds no #include is reported and left alone.
"""
from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

LEDGER = 'ledger/layout_inline.jsonl'
INCLUDE_LINE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*[<"][^">\n]+[>"]')


def leading_ends(ledger_text):
    """{tu_new: offset of its first member's extent} from a layout_inline.jsonl text."""
    out = {}
    for line in ledger_text.splitlines():
        if line.strip():
            r = json.loads(line)
            tu, off = r['tu_new'], int(r['offset'])
            out[tu] = min(off, out.get(tu, off))
    return out


def hoist(base_text, new_text, lead_end):
    """(text, moved lines, problem): new_text with every #include line absent from base_text that stands
    after the last #include of base_text[:lead_end] moved to just before that include."""
    lead_incs = [l for l in base_text[:lead_end].split('\n') if INCLUDE_LINE.match(l)]
    base_incs = {l for l in base_text.split('\n') if INCLUDE_LINE.match(l)}
    lines = new_text.split('\n')
    added = [i for i, l in enumerate(lines) if INCLUDE_LINE.match(l) and l not in base_incs]
    if not added:
        return new_text, [], None
    if not lead_incs:
        return new_text, [], 'no_leading_include'
    anchor = lead_incs[-1]
    if anchor not in lines:
        return new_text, [], 'leading_include_gone'
    at = lines.index(anchor)
    moving = [i for i in added if i > at]
    if not moving:
        return new_text, [], None
    moved = [lines[i] for i in moving]
    rest = [l for i, l in enumerate(lines) if i not in set(moving)]
    at = rest.index(anchor)
    rest[at:at] = moved
    return '\n'.join(rest), moved, None


def git_show(root, rev, rel):
    res = subprocess.run(['git', '-C', str(root), 'show', f'{rev}:{rel}'], capture_output=True)
    return None if res.returncode else res.stdout.decode('utf-8', 'surrogateescape')


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--root', type=Path, default=Path(__file__).resolve().parents[2])
    ap.add_argument('--base', default='HEAD')
    ap.add_argument('--check', action='store_true')
    ap.add_argument('files', nargs='*')
    args = ap.parse_args(argv)
    root = args.root.resolve()
    ends = leading_ends(git_show(root, args.base, LEDGER) or '')
    files = args.files
    if not files:
        diff = subprocess.run(['git', '-C', str(root), 'diff', '--name-only', args.base, '--', 'src'],
                              capture_output=True, text=True).stdout.split()
        files = [f for f in diff if f in ends]
    moves = 0
    for rel in files:
        if rel not in ends:
            continue
        base = git_show(root, args.base, rel)
        if base is None:
            continue
        path = root / rel
        new = path.read_bytes().decode('utf-8', 'surrogateescape')
        text, moved, problem = hoist(base, new, ends[rel])
        if problem:
            print(f'{rel}\t{problem}')
            continue
        if moved:
            moves += len(moved)
            print(f'{rel}\tmoved\t' + ' ; '.join(moved))
            if not args.check:
                path.write_bytes(text.encode('utf-8', 'surrogateescape'))
    print(f'{moves} include lines moved' + (' (check only)' if args.check else ''), file=sys.stderr)
    return 1 if args.check and moves else 0


if __name__ == '__main__':
    sys.exit(main())
