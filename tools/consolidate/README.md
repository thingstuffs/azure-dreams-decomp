# Type consolidation tools

`consolidate.py` finds local record views that repeat a shared type and prepares their replacement:

```sh
python3 tools/consolidate/consolidate.py --root . census --out build/consolidate
python3 tools/consolidate/consolidate.py --root . census --module dungeon/boss_helpers.c --out build/consolidate
python3 tools/consolidate/consolidate.py generate --help
```

`census` reads `src/` and the ledgers and writes `classes.tsv` (groups of equal views), `candidates.jsonl`
(one row per view, with the reason when it is refused) and `summary.json`. A candidate has a fitting layout;
that does not prove that it is the same object. `generate` writes a package with hashes of every file it would
change. The package's `apply.py` changes nothing until it is given `--live`.

Every aggregate, field offset, width, sign and pointer role must agree. The C reader is a restricted one, so
a package still needs the compile proof described in [CONTRIBUTING](../../CONTRIBUTING.md).

The other scripts in this folder drove earlier batches. They are kept because a test and
`tools/gen_records.py` use parts of them. For new work start with
[type consolidation](../../docs/TYPE_CONSOLIDATION.md).
