# Preflight: one check for a tree before it is proven, reviewed or landed

`tools/preflight.py` runs, in one command and cheapest first, the checks that can run before a build, and
stops at the first failure with one line that has the step and the reason. The landing also builds the tree, compares the
images and runs its tests. The same command is meant for a
contributor's working tree, an integration tree that merges several changes, a remote worker's copy and the landing
itself, so a tree that passes it seldom fails the landing on a check that could have run earlier.

```sh
python3 tools/preflight.py --base BASE                     # BASE: the commit the changes are measured against
python3 tools/preflight.py --base BASE --regenerate        # rewrite stale generated files (then review and commit)
python3 tools/preflight.py --base BASE --keep-going        # report every failure, not only the first
python3 tools/preflight.py --list                          # the steps in order
```

## Steps

| kind | steps | why it is here |
|---|---|---|
| pre | `git`, `clean`, `build-file` | BASE must be an ancestor of HEAD; no change or untracked file may sit in the landing paths (the lander refuses a dirty tree only after it starts); a generated `build/build.mk` that names a config or ledger file the tree deleted stops every make target with "No rule to make target" until `make configure` regenerates it |
| regen | `registry`, `layout-inline`, `module-graph`, `link-graph`, `ledger-refresh`, `source-index` | the landing regenerates `ledger/rows.jsonl` from `ledger/splits/`, the module graph and the source indexes, and checks the inline layout extents; each step here must leave the tree unchanged. A fact written only into a generated file passes every check of that tree and is overwritten by the landing, so the step fails, names the file and restores it. The link graph is captured into `build/preflight/logs/` and compared with `config/link_graph`. `--regenerate` keeps the rewrites instead and puts a changed graph in place (exit 3) |
| gate | `scrub`, `new-ledgers`, `added-tokens`, `bridges`, `evidence-values`, `names-paths`, `source-layout`, `format`, `debt-scan`, `unions`, `ledger-public`, `debt`, `publish-scan`, `retail-text`, `slot-names`, `slot-copies`, `bare-ids`, `one-form`, `bound-names`, `callback-names`, `address-calls`, `bare-blocks`, `decl-agreement`, `decl-coverage`, `header-declarations`, `copy-links`, `docs`, `prototypes`, `integrity`, `extra-gates`, `row-db` | the lander's privacy scrub and debt counter (against BASE); new ledger files need `--allow-ledger`; work-local tokens on added lines; bridge rows (any stderr line is a refusal); readability debt, where every refusal must be a row of `--accept-rises` (file, function, class, before, after, reason), and a new union that only holds two pointer types passes when its live row in `ledger/unions.jsonl` states a selector and `tools/lint/selected_unions.py` finds two functions that read different members by it, which the step then names, or when an accepted row in `config/lint/union_exceptions.tsv` holds for it; the publish scan of every changed file against BASE's version of it; the layout of every changed C file (`tools/format/format.py --check`); the ledger and lint checks; `--extra-gates` runs commands kept outside the tree (JSON list of `{"name", "argv"}`; `{root}`, `{base}` and `{tmp}` are substituted) |
| tests | `unit` | the lander's unit modules together, and each changed tool's tests in a process of its own |
| build | `census`, `ownership` | only with a current `build/check.json` (`make check` of exactly this tree): the physical census check and the ownership report (`tools/lint/closure.py batch`, written to `build/closure/`). `--build auto` (default) records SKIP without a build, `--build require` fails, `--build skip` leaves them to a separate whole-tree check |

Private inputs never enter the tree: the scrub reads `.scrub_patterns` or `AZURE_SCRUB_PATTERNS`, the publish scan
`PREPUBLISH_EXTRA_PATTERNS`, and anything else comes in through `--extra-gates`.

The step `copy-links` (`tools/link/check_copy_links.py`, about 20 seconds) asks two things of the whole tree, because a change
that moves or splits the home of a routine can break a caller whose files it leaves alone. Every record of
`config/link/copy_links.json` must pass the rule that the build applies when it links the caller. And every address that a
routine calls on the disc must be one that a name in its source leads to; where only a copy of the named routine stands there,
the step prints the record that is missing. It needs the disc containers and is skipped without them.

The step `docs` checks the public pages: links, paths, names of routines and records, commands and their options, and
that some page links to each page (`tools/docs/docs_check.py`). It checks that things exist, not that a sentence is true.
A name that is meant to be old or invented goes into `tools/docs/docs_check_allow.tsv` with a reason. Figures stand only in
blocks that `python3 tools/docs/figures.py --write` fills; the step reports blocks that are old and does not refuse
them. `python3 tools/docs/docs_check.py --policy` lists counts that were written by hand elsewhere. The step has about 5 seconds of work, but on a machine whose disk is busy it can take minutes. It has two parts, and each gives up
only after ten minutes: it prints `NOT RUN` and the result is `INCOMPLETE`.

## All tool tests

`tools/tests/run_all.sh` runs the tool tests of the whole tree, not only those of changed tools and without those in `tools/maspsx/aspsx/`, in two to three minutes
with six to eight jobs. Run it on the tree before a landing. It prints one line per failing file with up to three of its errors, one per accepted failure
(`tools/tests/known_failures.tsv`: file, kind, reason, owner) and one per missing input that a skipped test names, with the number of files
whose tests skipped for it, so a run without the toolchain or the disc is not mistaken for a full one.

## Receipt

`build/preflight/receipt.json`, with `--regenerate` `receipt.regenerate.json` (or `--receipt FILE`): every step's status, seconds and reason, BASE, HEAD, HEAD's tree
id and `content_id`: sha256 over the mode, type, blob id and path of the files in the landing paths, with the files the landing itself writes
(`STATUS.md`, `ledger/levels.jsonl`, `src/*/INDEX.md`, `tools/lint/debt_baseline.json`) left out. Two checkouts that
hold the same tree have the same content id whatever else their repositories track, so a receipt made on one names
the tree landed from another. Result `PASS` only when every step ran and passed (the build steps may be skipped);
`PARTIAL` when the steps passed but do not count for a landing: some were chosen with `--only`/`--skip`, BASE is HEAD, or
`--regenerate` found nothing to rewrite (exit 0); `REGENERATED` after `--regenerate` rewrote files; `INCOMPLETE`
when a step lacked an input (no private scrub pattern file, no `--extra-gates`); `FAIL`. Exit 0 for `PASS` and
`PARTIAL`, 1 for `FAIL`/`INCOMPLETE`, 3 after `--regenerate` rewrote files.

## Gate list for a change

Before calling a change done, in its own checkout:

1. `python3 tools/preflight.py --base BASE [--accept-rises RISES.tsv]` passes (run `--regenerate` first if it names a
   stale generated file, review and commit the result). A full `PASS` also needs the maintainers' private pattern file
   and `--extra-gates FILE`; without them the best result is `INCOMPLETE`.
2. A scoped image proof of the changed files (`bash tools/lanes/prove_scope.sh FILES...`), or, for a tree that merges
   several changes, `make check` of the whole tree, after which the preflight is run once more with `--build require`.
3. The landing (`tools/land_make.sh`) then refreshes the generated files, repeats the main checks, builds and checks
   the tree it commits and runs its tests.
