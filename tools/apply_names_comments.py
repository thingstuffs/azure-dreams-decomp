"""Apply scoped names.tsv-format rows to comments only."""
import csv
import json
from pathlib import Path

import atomic_io
from apply_names_data import inline_plan
from rename_proof import IDENT, Refusal, rewrite_comments


def plan(root, rows, scopes):
    """Validate all paths and token-level changes before writing any file."""
    if not isinstance(scopes, dict) or set(scopes) != {old for _, old, _, _ in rows}:
        raise ValueError('comment reference map must cover exactly the proposed old names')
    files = {}
    for _, old, new, _ in rows:
        if not IDENT.fullmatch(old) or not IDENT.fullmatch(new) or old == new:
            raise ValueError('invalid comment identifier pair: ' + old)
        paths = scopes[old]
        if not isinstance(paths, list) or not paths:
            raise ValueError('comment scope needs a nonempty source list: ' + old)
        for rel in paths:
            path = Path(rel)
            if (not path.parts or path.parts[0] not in ('src', 'include') or '..' in path.parts
                    or path.as_posix() != rel or path.suffix not in ('.c', '.h', '.inc')):
                raise ValueError('invalid comment source path: ' + rel)
            source = root / path
            if not source.is_file() or source.resolve() != source:
                raise ValueError('unknown or redirected comment source: ' + rel)
            names = files.setdefault(source, {})
            if old in names:
                raise ValueError('duplicate comment alias for ' + rel + ': ' + old)
            names[old] = new
    originals, changes = {}, {}
    for path, names in files.items():
        original = path.read_bytes().decode()
        try:
            for old, new in names.items():
                if rewrite_comments(original, {old: new}) == original:
                    raise Refusal('no comment uses ' + old)
            changes[path] = rewrite_comments(original, names)
        except Refusal as exc:
            raise Refusal(f'{path.relative_to(root)}: {exc}') from exc
        originals[path] = original
    metadata, _ = inline_plan(root, originals, changes, None, {}, path_mappings=files,
                              rewrite_fragment=lambda text, _pattern, names: rewrite_comments(text, names))
    return changes, metadata


def main(args, root):
    with Path(args.tsv).open(newline='') as stream:
        rows = [row for row in csv.reader(stream, delimiter='\t') if row and not row[0].startswith('#')]
    scopes = json.loads(args.reference_map.read_text())
    changes, metadata = plan(root, rows, scopes)
    if not args.dry_run:
        for path, text in changes.items():
            atomic_io.write_text(path, text)
        for path, (_, after) in metadata.items():
            atomic_io.write_text(path, after.decode())
    print(f'{len(rows)} rename rows in {len(changes)} files; preprocessing tokens and line numbers identical')
