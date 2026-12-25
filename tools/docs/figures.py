#!/usr/bin/env python3
"""Write the measured figures of the public pages.

    python3 tools/docs/figures.py            report the blocks whose figures are old (exit 0)
    python3 tools/docs/figures.py --write    write them

A page marks a place for figures with a pair of comments:

    <!-- generated:NAME -->
    <!-- /generated -->

NAME is `status` (from STATUS.md), `remaining-work` (from the newest account under docs/landings/) or
`source-census` (counted in src/ by tools/readability/score.py). Everything between the comments is replaced. Each block
names the landing it follows: a landing writes STATUS.md and its account last, so the pages show the landing before.
An old block is reported and never refused. `source-census` means reading all of src/, so without --write only the landing it
names is compared, not its counts. A block that cannot be written (unknown name, missing figure, missing
end comment) is an error, exit 1.
"""
from __future__ import annotations

import argparse
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
BLOCK = re.compile(r'<!-- generated:([a-z-]+) -->\n(.*?)<!-- /generated -->', re.S)
OPEN = re.compile(r'^<!-- generated:', re.M)
ADDRESS_NAME = re.compile(r'(?:func_|w_|sub_)[0-9A-Fa-f]{8}(?:_.*)?')
PAGES = ('README.md', 'CONTRIBUTING.md', 'docs/*.md', 'docs/guide/*.md', 'docs/guide/mechanics/*.md')
MEASURES = ('pointer casts', 'prototypes', 'record types', 'unions', 'data types', 'casts in macros', 'together',
            'unclassed disc bytes')


class Missing(Exception):
    """A figure is not where it is read from."""


def accounts(root):
    found = {}
    for path in (root / 'docs/landings').glob('accuracy_*.md'):
        number = path.stem.rsplit('_', 1)[1]
        if number.isdigit():
            found[int(number)] = path
    if not found:
        raise Missing('docs/landings/ holds no account')
    return found


def newest(root):
    return max(accounts(root))


def find(pattern, text, what):
    match = re.search(pattern, text, re.M)
    if not match:
        raise Missing(what)
    return match


def status(root):
    text = (root / 'STATUS.md').read_text()
    rows, size = find(r'\*\*Matched\*\* \| ([\d,]+) functions and data rows, ([\d,]+) bytes', text, 'STATUS.md: Matched').groups()
    slus = [cell.strip() for cell in find(r'^\| `slus` \(SLUS_006\.14\) \|(.*)\|$', text, 'STATUS.md: slus').group(1).split('|')]
    code = [cell.strip() for cell in find(r'^\| \*\*total\*\* \|(.*)\|$', text, 'STATUS.md: total').group(1).split('|')]
    level = find(r'\*\*Readability\*\* \| L3 ([\d.]+%)', text, 'STATUS.md: Readability').group(1)
    menu = find(r'^\| `dungeon/menu_cache` \| [\d,]+ \| ([\d,]+) \|', text, 'STATUS.md: menu_cache').group(1)
    return (f'As of landing {newest(root)}, from [STATUS.md]({{up}}STATUS.md):\n\n'
            '| Measurement | Result |\n| --- | --- |\n'
            f'| Registered functions and data rows | {rows}, together {size} bytes; `make check` compares all of them with the disc |\n'
            f'| Code | {code[0]} bytes, of which {code[1]} ({code[2]}) are C and {code[5]} are Sony library code kept as assembler |\n'
            f'| The executable alone | {slus[0]} bytes of code, {slus[1]} of them C and {slus[5]} library code |\n'
            f'| Compressed menu program | {menu} bytes built from C and compared after unpacking |\n'
            f'| [Quality level](docs/PLAN.md#quality-levels) L3 or better | {level} of the registered bytes |\n')


def remaining_work(root):
    number = newest(root)
    text = accounts(root)[number].read_text()
    table = dict(re.findall(r'^\| ([^|]+?) \| [\d,]+ \| ([\d,]+) \|$', text, re.M))
    missing = [name for name in MEASURES if name not in table]
    if missing:
        raise Missing(f'the account of landing {number}: ' + ', '.join(missing))
    lines = [f'As of landing {number}, from [its account]({{up}}docs/landings/accuracy_{number}.md):\n',
             '| What is open | Count |', '| --- | ---: |']
    for name in MEASURES:
        label = 'Together' if name == 'together' else name[0].upper() + name[1:]
        value = f'**{table[name]}**' if name == 'together' else table[name]
        lines.append(f'| {label} | {value} |')
    return '\n'.join(lines) + '\n'


def source_census(root):
    sys.path.insert(0, str(ROOT / 'tools/readability'))
    import score
    sources, functions = score.scan(root, 4)[:2]
    files = sum(source.path.endswith('.c') for source in sources)
    named = sum(not ADDRESS_NAME.fullmatch(function.symbol) for function in functions)
    share = 100 * named / len(functions) if functions else 0
    return (f'Counted in the tree that follows landing {newest(root)}: {files:,} C files and {len(sources) - files:,} local\n'
            f'headers with {len(functions):,} function definitions, of which {named:,} ({share:.1f}%) are named.\n')


BLOCKS = {'status': status, 'remaining-work': remaining_work, 'source-census': source_census}


def pages(root):
    return [path for pattern in PAGES for path in sorted(root.glob(pattern)) if path.is_file()]


def run(root, write=False):
    """Return (old, errors): lists of 'page: block' texts."""
    old, errors, made = [], [], {}
    for path in pages(root):
        text = path.read_text()
        name = path.relative_to(root).as_posix()
        if len(OPEN.findall(text)) != len(BLOCK.findall(text)):
            errors.append(f'{name}: a generated block has no end comment')
            continue

        def fill(match):
            block = match.group(1)
            if block not in BLOCKS:
                errors.append(f'{name}: no block is called {block}')
                return match.group(0)
            try:
                if block == 'source-census' and not write and f'landing {newest(root)}:' in match.group(2):
                    return match.group(0)
                if block == 'source-census' and not write:
                    old.append(f'{name}: {block}')
                    return match.group(0)
                if block not in made:
                    made[block] = BLOCKS[block](root)
            except Missing as why:
                errors.append(f'{name}: {block}: not found: {why}')
                return match.group(0)
            up = '../' * name.count('/')
            body = made[block].replace('{up}', up).replace('](docs/', f']({up}docs/')
            if body != match.group(2):
                old.append(f'{name}: {block}')
            return f'<!-- generated:{block} -->\n{body}<!-- /generated -->'

        new = BLOCK.sub(fill, text)
        if write and new != text:
            path.write_text(new)
    return old, errors


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--root', type=Path, default=ROOT)
    parser.add_argument('--write', action='store_true')
    args = parser.parse_args(argv)
    old, errors = run(args.root.resolve(), args.write)
    for line in old:
        print(('written: ' if args.write else 'OLD (run tools/docs/figures.py --write): ') + line)
    for line in errors:
        print('ERROR: ' + line)
    print(f'figures: {len(old)} {"written" if args.write else "old"}, {len(errors)} errors')
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main())
