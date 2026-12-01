#!/usr/bin/env python3
"""Remove named struct typedefs with no references outside their definitions."""

import argparse
from collections import Counter, defaultdict
import csv
from pathlib import Path
import re
import shutil
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'readability'))
import score


def typedef_ranges(text, views):
    tokens = score.lex(text)
    pairs, warnings = score.pairs_of(tokens)
    if warnings:
        raise ValueError('unbalanced source')

    spans = defaultdict(list)
    for index, token in enumerate(tokens):
        if token.value not in views or index < 2 or index + 1 == len(tokens):
            continue
        if [t.value for t in tokens[index - 2:index]] != ['typedef', 'struct']:
            continue
        opening = index + 1
        if tokens[opening].value != '{':
            continue
        close = pairs[opening]
        if [t.value for t in tokens[close + 1:close + 3]] != [token.value, ';']:
            continue
        start = text.rfind('\n', 0, tokens[index - 2].pos) + 1
        end = text.find('\n', tokens[close + 2].pos)
        end = len(text) if end == -1 else end
        if text[start:tokens[index - 2].pos].strip():
            continue
        if re.search(r'^\s*#', text[start:end], re.MULTILINE):
            continue
        if not re.fullmatch(r'\s*(?:/\*.*?\*/\s*|//.*)?', text[tokens[close + 2].pos + 1:end]):
            continue
        spans[token.value].append((start, min(end + 1, len(text))))
    return spans


def count_occurrences(root, pattern):
    """Count every match of pattern in the C sources and headers under src/ and include/.

    ripgrep does the scan when it is installed; without it the same files are read here, so the
    tool and its tests do not depend on a search program being present.
    """
    if shutil.which('rg'):
        hits = subprocess.run(
            ['rg', '--max-filesize', '4M', '--no-ignore', '--hidden', '--no-filename', '--only-matching',
             '--glob', '*.[ch]', pattern, 'src', 'include'],
            cwd=root, capture_output=True, text=True, check=False,
        )
        if hits.returncode not in (0, 1):
            raise ValueError(hits.stderr.strip())
        return Counter(hits.stdout.splitlines())
    expression = re.compile(pattern)
    occurrences = Counter()
    for top in ('src', 'include'):
        for path in sorted((root / top).rglob('*.[ch]')):
            if not path.is_file() or path.stat().st_size > 4 * 1024 * 1024:
                continue
            occurrences.update(expression.findall(path.read_text(errors='replace')))
    return occurrences


def planned_edits(root, requests):
    names = set().union(*requests.values())
    if not names:
        return {}, 0
    alternatives = '|'.join(sorted(map(re.escape, names)))
    occurrences = count_occurrences(root, rf'\b(?:{alternatives})\b')

    edits = {}
    removed = 0
    for file, views in sorted(requests.items()):
        text = (root / file).read_text()
        spans = typedef_ranges(text, views)
        changes = []
        for view in sorted(views):
            if occurrences[view] == 0 and not spans[view]:
                continue
            if occurrences[view] != 2 or len(spans[view]) != 1:
                raise ValueError(f'{file}::{view} needs one tagged typedef and no other references')
            changes.extend(spans[view])
        for start, end in sorted(changes, reverse=True):
            text = text[:start] + text[end:]
        if changes:
            edits[file] = text
            removed += len(changes)
    return edits, removed


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=Path('.'))
    parser.add_argument('--requests', required=True, type=Path, help='TSV with file and view columns')
    parser.add_argument('--apply', action='store_true')
    options = parser.parse_args()
    requests = defaultdict(set)
    try:
        with options.requests.open(newline='') as stream:
            for row in csv.DictReader(stream, delimiter='\t'):
                file, view = Path(row['file']), row['view']
                if (file.is_absolute() or '..' in file.parts or file.parts[:1] not in (('src',), ('include',))
                        or file.suffix not in ('.c', '.h') or not view.isidentifier()):
                    raise ValueError(f'invalid file or view: {file}::{view}')
                requests[file].add(view)
        edits, removed = planned_edits(options.root, requests)
    except (KeyError, OSError, ValueError) as error:
        parser.exit(1, f'Unused view retirement refused: {error}\n')
    if options.apply:
        for file, text in edits.items():
            (options.root / file).write_text(text)
    action = 'Removed' if options.apply else 'Can remove'
    print(f'{action} {removed} unused views across {len(edits)} files')


if __name__ == '__main__':
    main()
