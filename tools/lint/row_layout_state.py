#!/usr/bin/env python3
"""What the row layout read: the state of its three ledgers, the paths several rows share, and a fresh read.

    python3 tools/lint/row_layout_state.py [--root DIR]

The row database check (tools/row_db.py check) and every reader of the row layout (tools/gate/source_layout.py)
stop with "two rows share a source path: P" when two rows of ledger/layout.jsonl name one file and not both have a
member record in ledger/layout_inline.jsonl (the members of a merged unit).  The first such path of the tree is the
message for any state in which the inline ledger is absent, empty or partly written, so the message alone cannot tell
a committed fault from a file another process was writing.  This tool prints, for the tree as it is now:

  ledgers   ledger/rows.jsonl, ledger/layout.jsonl, ledger/layout_inline.jsonl: bytes, mtime_ns, sha256 prefix and
            record count, or absent;
  shared    every path several layout rows name, with each row's inline record (yes/no), and how many paths lack one
            (a data table co-owned by its code row legally has none: compare with a tree that reads);
  re-read   whether the layout reads now (tools/gate/source_layout.mapping with its caches cleared).

It always exits 0 (a report).  The preflight's row-db step runs it when the check fails and keeps its output in the
step log.  It lives outside tools/gate and tools/row_db.py on purpose: those are configure inputs of the build.
"""
import argparse
import collections
import hashlib
import json
from pathlib import Path
import sys

TOOLS = Path(__file__).resolve().parents[1]
LEDGERS = ('ledger/rows.jsonl', 'ledger/layout.jsonl', 'ledger/layout_inline.jsonl')


def ledger_state(root):
    """One line per layout ledger: bytes, mtime_ns, sha256 prefix and record count, or absent."""
    lines = []
    for rel in LEDGERS:
        path = Path(root) / rel
        try:
            data = path.read_bytes()
            stat = path.stat()
        except OSError:
            lines.append(f'ledgers: {rel} absent')
            continue
        lines.append(f'ledgers: {rel} {len(data)} bytes, mtime_ns {stat.st_mtime_ns}, sha256 '
                     f'{hashlib.sha256(data).hexdigest()[:12]}, {sum(1 for l in data.splitlines() if l.strip())} records')
    return lines


def records(path):
    try:
        return [json.loads(l) for l in path.read_text().splitlines() if l.strip()]
    except (OSError, ValueError):
        return None


def shared_paths(root):
    """[(path, [(row, has inline record)])] for each path several layout rows name, in ledger order."""
    layout = records(Path(root) / 'ledger/layout.jsonl') or []
    inline = {r.get('member_id') for r in records(Path(root) / 'ledger/layout_inline.jsonl') or []}
    rows = collections.OrderedDict()
    for record in layout:
        rows.setdefault(record.get('path'), []).append(record.get('id'))
    return [(path, [(rid, rid in inline) for rid in ids]) for path, ids in rows.items() if len(ids) > 1]


def fresh_read(root):
    """'passes' or 'fails: <message>' for a read of the layout with the reader's caches cleared."""
    sys.path.insert(0, str(TOOLS))
    try:
        from gate import source_layout as layout
        for cache in (layout._load, layout._registry):
            cache.cache_clear()
        layout.mapping(Path(root))
        return 'passes'
    except Exception as exc:  # noqa: BLE001 - reported, never passed
        return f'fails: {exc}'


def report(root):
    lines = ledger_state(root)
    shared = shared_paths(root)
    lacking = [(path, members) for path, members in shared if not all(has for _, has in members)]
    lines.append(f'shared: {len(shared)} paths named by several layout rows; {len(lacking)} lack an inline member record')
    for path, members in lacking[:10]:
        lines.append(f'shared: {path}: ' + ', '.join(f'{rid} inline {"yes" if has else "no"}' for rid, has in members))
    lines.append(f're-read: {fresh_read(root)}')
    return lines


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--root', type=Path, default=TOOLS.parent)
    args = parser.parse_args(argv)
    for line in report(args.root.resolve()):
        print(line)
    return 0


if __name__ == '__main__':
    sys.exit(main())
