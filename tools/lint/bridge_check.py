"""Check stable-site bridge-cast ledger rows against current function bodies."""
from __future__ import annotations

from collections import Counter
import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'readability'))
import score


REQUIRED = {'site_id', 'file', 'function', 'cast_text', 'reason', 'evidence',
            'status', 'retired_by', 'ordinal'}


def function_texts(text):
    tokens = score.lex(text)
    pairs = score.pairs_of(tokens)[0]
    result = {}
    for start, name, body, end, _ in score.definitions(tokens, pairs):
        symbol = tokens[name].value
        result.setdefault(symbol, []).append(text[tokens[start].pos:tokens[end].pos + 1])
    return result


def literal_count(root: Path, row, cache=None):
    """Occurrences of an open row's cast text in its function, or None when the function is missing."""
    cache = {} if cache is None else cache
    rel = row['file']
    if (not isinstance(rel, str) or not rel.startswith('src/') or not rel.endswith('.c')
            or any(part in {'', '.', '..'} for part in rel.split('/'))):
        return None
    if rel not in cache:
        path = root / rel
        if not path.is_file() or path.is_symlink() or path.stat().st_size > 4 * 1024 * 1024:
            cache[rel] = None
        else:
            cache[rel] = function_texts(path.read_text())
    functions = cache[rel]
    if functions is None or row['function'] not in functions:
        return None
    return sum(body.count(row['cast_text']) for body in functions[row['function']])


def retire_bridges(root: Path, ledger: Path, sites, retired_by: str):
    """Retire the named open rows whose cast text is gone from their function and rewrite the ledger.

    Only a literal absence is recorded (decision 75): the row keeps its fields, takes `retired_by`,
    `retirement_kind: literal_absence` and `semantic_status: unresolved`. Nothing is written unless
    every named site is an open row whose literal is absent. Returns the retired site ids."""
    if not retired_by.strip():
        raise ValueError('retirement needs a retired_by text')
    rows = [json.loads(line) for line in ledger.read_text().splitlines() if line.strip()]
    by_site = {row.get('site_id'): row for row in rows if isinstance(row, dict)}
    cache, wanted = {}, list(dict.fromkeys(sites))
    for site in wanted:
        row = by_site.get(site)
        if row is None:
            raise ValueError(f'{site}: no such bridge row')
        if row.get('status') != 'open':
            raise ValueError(f'{site}: row is {row.get("status")!r}, not open')
        found = literal_count(root, row, cache)
        if found is None:
            raise ValueError(f'{site}: source function is missing')
        if found >= row['ordinal']:
            raise ValueError(f'{site}: cast still present in function (found {found}, ordinal {row["ordinal"]})')
    for site in wanted:
        row = by_site[site]
        row.update(status='retired', retired_by=retired_by.strip(),
                   retirement_kind='literal_absence', semantic_status='unresolved')
    ledger.write_text(''.join(json.dumps(row, sort_keys=True) + '\n' for row in rows))
    return wanted


def check_bridges(root: Path, ledger: Path):
    """Return (status counts, errors). An absent literal must be explicitly retired."""
    rows = [json.loads(line) for line in ledger.read_text().splitlines() if line.strip()]
    counts, errors, seen, cache = Counter(), [], set(), {}
    for number, row in enumerate(rows, 1):
        label = f'bridge row {number}'
        if not isinstance(row, dict) or not REQUIRED <= row.keys():
            errors.append(f'{label}: missing required fields')
            continue
        site = row['site_id']
        if not isinstance(site, str) or not site or site in seen:
            errors.append(f'{label}: duplicate or invalid site_id')
            continue
        seen.add(site)
        status = row['status']
        if status not in {'open', 'retired'}:
            errors.append(f'{site}: invalid status {status!r}')
            continue
        counts[status] += 1
        rel = row['file']
        if (not isinstance(rel, str) or not rel.startswith('src/') or not rel.endswith('.c')
                or any(part in {'', '.', '..'} for part in rel.split('/'))):
            errors.append(f'{site}: invalid source path')
            continue
        if status == 'retired':
            if not row['reason']:
                errors.append(f'{site}: retirement needs a reason')
            continue
        cast = row['cast_text']
        ordinal = row['ordinal']
        if (not isinstance(cast, str) or not cast
                or type(ordinal) is not int or ordinal < 1):
            errors.append(f'{site}: open row needs a literal cast and positive ordinal')
            continue
        occurrences = literal_count(root, row, cache)
        if occurrences is None:
            errors.append(f'{site}: source function is missing')
            continue
        if occurrences < ordinal:
            errors.append(f'{site}: cast absent in function (found {occurrences}, need {ordinal}): {cast}')
    return counts, errors


def main(argv=None):
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest='command', required=True)
    retire = sub.add_parser('retire', help='retire open rows whose cast text is gone from their function')
    retire.add_argument('--root', type=Path, default=Path('.'))
    retire.add_argument('--site', action='append', required=True, help='site_id of an open row (repeatable)')
    retire.add_argument('--retired-by', required=True, help='what removed the cast (public text)')
    args = parser.parse_args(argv)
    root = args.root.resolve()
    try:
        done = retire_bridges(root, root / 'ledger/bridge_casts.jsonl', args.site, args.retired_by)
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
    for site in done:
        print(f'retired {site}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
