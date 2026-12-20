#!/usr/bin/env python3
"""The source-set stamp: which source files exist, never what they hold.

    python3 tools/source_set.py [--root DIR] [--stamp PATH] [--print]

Lists the relative path of every .c, .h, .inc, .s and .S file under src/ and include/ (sorted, one per line) and
rewrites the stamp (default build/.state/source-set.txt) only when that list differs from the stamp's, atomically.
Its mtime is therefore the last time a source file was added, deleted or renamed; an edit never changes it.

The Makefile runs this while it reads itself and lists the stamp as a prerequisite of build/build.mk. A deletion or a
rename changes no surviving file's mtime, so without the stamp a root whose generated plan predates the change (every
seeded root after a TU or header was deleted or moved, and any root that deleted one after its last configure) kept
the old plan: `make check` then failed in asm-check ("preprocessor failed on src/...: No such file or directory") or
in a compile rule ("No rule to make target 'include/...h'"), and the workaround was a manual `make configure`. Now the
next make regenerates the plan itself (the same `mkbuild.py generate`, which runs bootstrap first) and acknowledges it.
Exit 0 always: a stamp it cannot write is reported on stderr and left missing, which make treats as remade (the plan is
regenerated), so a read-only build directory never blocks a build.
"""
from __future__ import annotations

import argparse
import os
from pathlib import Path
import sys

ROOTS = ('src', 'include')
SUFFIXES = ('.c', '.h', '.inc', '.s', '.S')
STAMP = 'build/.state/source-set.txt'


def source_set(root):
    """Sorted relative paths of the source files under src/ and include/ (symlinks listed, never followed)."""
    root = Path(root)
    names = []
    for top in ROOTS:
        base = root / top
        for parent, dirs, files in os.walk(base):
            dirs[:] = sorted(d for d in dirs if d != '__pycache__' and not d.startswith('.'))
            rel = Path(parent).relative_to(root).as_posix()
            names.extend(rel + '/' + f for f in files if f.endswith(SUFFIXES) and not f.startswith('.'))
    return sorted(names)


def update(root, stamp=STAMP):
    """Write the stamp when the set changed. Returns True when it was (re)written."""
    root = Path(root)
    path = Path(stamp) if Path(stamp).is_absolute() else root / stamp
    text = ''.join(n + '\n' for n in source_set(root))
    try:
        if path.read_text() == text:
            return False
    except (OSError, UnicodeDecodeError):
        pass
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(path.name + '.%d.tmp' % os.getpid())
    temporary.write_text(text)
    os.replace(temporary, path)
    return True


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--root', default='.')
    ap.add_argument('--stamp', default=STAMP)
    ap.add_argument('--print', action='store_true', help='say whether the stamp was rewritten')
    a = ap.parse_args(argv)
    try:
        changed = update(a.root, a.stamp)
    except OSError as e:
        print('source_set: cannot write %s (%s): the build plan will be regenerated' % (a.stamp, e), file=sys.stderr)
        return 0
    if a.print:
        print('source set %s' % ('changed: stamp rewritten' if changed else 'unchanged'))
    return 0


if __name__ == '__main__':
    sys.exit(main())
