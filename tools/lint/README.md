# Checks of the source and the tables

Each check is one program in this folder. The [preflight](../../docs/PREFLIGHT.md) runs the ones that a change must
pass. The sections below explain the larger ones:

| You want to | Section |
|---|---|
| Compile the C with a modern compiler and see new warnings | [Native C lint](#native-c-lint) |
| Know why a cast, `goto` or union is refused | [Readability debt](#readability-debt-ratchet), [union ledger](#union-ledger-integrity) |
| Keep the tables right after a rename | [Ledger refresh](#ledger-refresh-after-renames) |
| Compare declarations | [Declaration agreement](#declaration-agreement), [prototypes](#prototype-consistency) |
| Check callbacks | [Callbacks](#callback-and-cross-unit-soundness) |

These have no section; their `--help` or first lines say more:

| Program | What it checks or does |
|---|---|
| `closure_detect.py`, `closure_asm.py`, `closure_v6.py`, `closure_bootstrap.py` | Parts of the [ownership check](../../docs/CLOSURE.md) |
| `comment_words.py` | Words in comments that only make sense beside a listing or a tool |
| `evidence_values.py` | Evidence text that quotes values from the disc |
| `names_paths.py` | That every source file that `config/names.tsv` cites exists, and that the records, routines and data that ledger rows name stand in the files they give |
| `clone_sources.py`, `clone_maps.py` | Several copies of one function that are kept as one source, and their symbol tables |
| `placed_copies.py` | That one function placed at several addresses has one name |
| `name_scope_check.py` | The `scope` column of `config/names.tsv` |
| `label_renames.py`, `ledger_rekey.py`, `exact_moves.py` | Table rows that follow a renamed member, symbol or file |
| `proto_check.py` | Prototypes that disagree with their definition |
| `row_layout_state.py` | What the row layout was made from |
| `selected_unions.py` | A union of record pointers that a member of the same record selects |

## Native C lint

Requires Python 3.10+, modern GCC with **both** 32-bit and 64-bit development
headers (`gcc-multilib` on Debian/Ubuntu), and a private port clone. `--port`
points to the directory of the clone that holds its build program and its
`include/` (usually `port/`). The tool reads that clone without changing it.
No disc, port executable, generated adapters or MIPS build is needed.

From the game repository:

```sh
JOBS=4 nice -n 10 python3 tools/lint/lint_build.py --port "$PORT" --summary --check
```

`--root` defaults to this repository; `--out` defaults to `work/lint`, relative
to the working directory. Jobs are capped at four and each compiler runs at
niceness 10. Both widths always run a syntax pass and an `-O1 -S -o /dev/null`
pass: GCC needs optimization/code generation to diagnose many uninitialized
reads and bounds errors; `-fsyntax-only` alone cannot do that. Nothing is linked.
Every invocation recompiles its selected units; no previous census is trusted.

The TU list follows the port builder: `source_layout.registry` and
`row_relative`, existing physical homes, deduplicated, skipping `source_row`
placements. Flags are extracted from its top-level `CFLAGS` assignment and
appends without importing or executing the builder. Conditional coverage flags
are excluded. `-w` and the fixed pointer width are removed; the generated
header include path is replaced with the original game `include/` path.
Other flags/include order are preserved and `-O1` is enforced. No port source
or header repairs are applied. Diagnostics use the C locale.

Checks: pointer/integer conversions and casts, incompatible pointers, return
values, shadowing, uninitialized reads, implicit function declarations, array
bounds, suspicious `sizeof(pointer)` memory operations and unsequenced modification
and access of one object in an expression (`-Wsequence-point`). These are warning
detectors, not a proof of correct types, callback arity, table extents or retail
byte identity. Findings still need source/retail triage before changing C.

Outputs:

- `lint_units.tsv`: selected TUs and registry rows.
- `lint_findings.tsv`: stable IDs, locations/messages, widths, phases and TU counts; `site_messages`
  holds each site's own messages (JSON `{site: [message, ...]}`).
- `lint_counts.tsv`: per-class/per-subsystem counts, also printed by `--summary`.
- `lint_summary.json`: all counts, compiler, normalized flags and census metadata.
- `lint_compile_failures.tsv` and `failed_logs/`: every failed job, including
  failures outside game headers. Logs replace checkout paths with `$ROOT`/`$PORT`.
  Only logs named in the current failure TSV belong to the current census.

Warnings the compiler prints with no option tag (GCC's `pointer type mismatch in conditional
expression`, `comparison of distinct pointer types lacks a cast`, `comparison between pointer and
integer`) are not dropped: each is a finding of its own class `untagged: <message head>`, where the head is
the message with quoted names and numbers replaced, so one function with one such site is one group.
They count in `lint_closure.py` like any other group (a new site fails; sites BASE already has do not) and
are listed under `untagged_by_class` in `lint_summary.json` and by `--summary`. They are not part of
`by_class` or the baseline's class check; a baseline that records `untagged_by_class` is also checked
against it. Tagged warnings outside the list above are only counted, in one report-only line
(`report-only: N sites in M unlisted warning classes (...)`), so the list can be widened on purpose.
A `--full --base-census` run against a census written before this change skips untagged groups (a note says so).

A finding is one **(file, function, warning class)** group, unioned across TUs,
pointer widths and phases. Global declarations use `<global>`; a header belongs
to its path's subsystem. `count` counts distinct observations, not finding groups.
Repeated syntax/flow observations are counted once. Width counts overlap.
`--summary` prints the subsystem columns and their totals, including zero classes.

`--baseline FILE` selects a baseline (default: the bundled `baseline.json`).
`--check` exits 1 if **any class's group count increases**, or if compiler jobs
fail. It also rejects changed compiler versions, flags or census size, since
those can conceal warnings. Reductions in one class cannot offset another's
increase. Ordinary runs also exit 1 on compiler failures; argument/input errors
exit 2. A successful run with existing warnings exits 0.

For a focused diagnosis, pass `--only src/subsystem/file.c` (multiple paths are
accepted). Partial runs are marked and cannot check or write a baseline.
To update the baseline after reviewing fixes, compiler upgrades or TU changes:

```sh
nice -n 10 python3 tools/lint/lint_build.py --port "$PORT" --summary \
  --baseline tools/lint/baseline.json --write-baseline
python3 -m unittest discover -s tools/tests -p 'test_lint_build.py' -v
```

Only a complete, failure-free run may write a baseline, unless `--record-failures`
is given with `--write-baseline`: the baseline then records each failed compiler
job (unit, mode, phase, first error) under `known_failures`, and `--check` fails
only on a job it does not record that way (a new failing job, or a recorded one
failing with another first error). Use it when a registered unit does not compile
on the host and its source is not this change's to fix. Review its diff before
committing; do not raise counts just to silence a regression. The bundled
baseline was measured with the compiler/flags recorded in that file.

### Change closure lint (pre-landing)

Linting only the touched TUs misses a retyped prototype in a header making an
untouched caller pass an incompatible pointer. `lint_closure.py` lints every TU a
change can affect, on BASE and on HEAD, and fails on any new warning site:

```sh
nice -n 10 python3 tools/lint/lint_closure.py BASE [HEAD] --port "$PORT" --plan   # closure only
nice -n 10 python3 tools/lint/lint_closure.py BASE [HEAD] --port "$PORT" --jobs 2
```

The closure is: changed registered TUs (and the TUs that `#include` a changed `.c`
fragment); TUs that include a changed header, transitively (one scan of `src/` and
`include/`); and TUs that reference (call, install, take the address of) any function
whose declaration or definition text changed, including users of header macros or
inline bodies that name it. A header whose include closure is larger than `--cap`
(default 300) contributes only the includers that reference an identifier its
changed lines declare (function, field, typedef or macro name); the output says
which headers were capped, and `--full` covers the rest. HEAD defaults to the
`--root` working tree; a named HEAD revision that differs from it is extracted with
`git archive` (only `src/` and `include/`), as BASE always is. The TU list comes from
the `--root` registry, and renamed files are compared under their new names.

Both sides compile the same closure with `lint_build.py`'s flags. Findings group by
(file, function, warning class) as above; the gate compares the number of distinct
warning **sites** in each group, so a header warning seen through one more including
TU is not a regression, while one more bad argument in the same function is. Exit 1
lists each group with new sites, and any compiler failure HEAD has that BASE did not.
Renaming a function moves its warnings to a new group, so a rename also fails; the
output then prints a `hint: possibly OLD renamed` line when a BASE group of the same
file, class and site count vanished; a confirmed rename is not a regression.
The gate itself passes a hinted group when `config/names.tsv` records both names at one
address and the BASE sites, carried through unchanged lines of `git diff -U0 BASE` (and
from the BASE path of a file renamed since BASE), are the HEAD sites.

**m64-only pointer/integer casts** are reported, not failed: a rising `-Wpointer-to-int-cast` or
`-Wint-to-pointer-cast` group whose every site the census saw only in the m64 mode (its `modes` column is
exactly `m64`) prints as `REPORTED (m64 only, ...)` and does not fail the closure. The native port builds
`-m32` only, where a pointer and an `int` are both 32 bits and the conversion is lossless. A group of those
classes with any m32 site still fails, and every other class (`-Wint-conversion` included) is gated in
either mode as before.

A change that adopts a stricter contract on purpose (the typed Psy-Q prototypes in `include/sdk`)
records the warning groups it raises in `tools/lint/accepted_warning_sites.tsv` with `--write-accepted`
(one row per class, file and function with the site count accepted, and the callees the messages name).
The file is a ratchet, not a mute:

- Against BASE's copy a change may only lower or drop rows. An added row or a raised count fails the
  closure (`ACCEPTED ROW REFUSED`) unless the file carries the stamp `--write-accepted` writes for this
  BASE (`# BASE copy sha256: <sha256 of BASE's copy, or none>`). Adding rows therefore takes a
  deliberate `--write-accepted` run whose diff a review sees; the stamp expires at the next landing,
  whose BASE copy differs.
- A stamped added or raised row honours only `-Wincompatible-pointer-types` sites whose every message is
  `passing argument N of 'f' from incompatible pointer type` with `f` declared in `include/sdk`. The
  group is accepted only when its sites with any other message (an assignment, initialization or return
  incompatibility, or a non-SDK callee) do not outnumber BASE's, so the honoured rise is at most its SDK
  sites. Per-site messages come from lint_build's `site_messages` column; against a BASE census written
  before that column, BASE's other-message sites are bounded by its site count less its SDK message kinds
  (a note is printed).
- `-Wreturn-type` is accepted only by a row written by hand, for a routine whose original sets no result on one path: no
  spelling in C is free of the warning there. The row accepts one site and gives its reason in a sixth column (leave
  `callees` empty); a `--write-accepted` run then stamps it and never makes one itself. It is honoured only when the
  message is `control reaches end of non-void function`, the routine says it in a `BUG:` comment, and no C reads
  the result: every other mention of the routine in `src` and `include` is a declaration or a call that stands as a
  statement of its own (a macro, an address taken or a call inside an expression refuses it). The reason names the
  callers that have no C.
- Rows BASE already has, or that a change lowers, honour nothing: they record an earlier landing, and
  every later landing compares against a census that already has those sites.

`--write-accepted` writes the stamped file: the rising groups that meet the SDK rule, BASE's rows kept, and
rows the change wrote earlier whose group no longer rises dropped. Write the rows from an uncapped run
(`--cap 100000`) or a `--full` run so no includer is left out, and review them in the diff like a baseline.

`--full --base-census DIR` runs the complete census on the `--root` checkout instead
and compares it with a saved BASE census (the `lint_findings.tsv` and
`lint_summary.json` of an earlier run; compiler, flags, modes and phases must
match). `--save-census DIR` stores this run's census when it passes, as the base
for the next landing. A full census takes about four minutes at four jobs.

### Union ledger integrity

`ledger_integrity.py BASE` checks `ledger/unions.jsonl` against BASE:

- **loads** (always gating): the number of rows with non-zero per-member `loads`
  must not drop, and no row with non-zero loads on BASE may become all-zero (what a
  regeneration that drops the field does). A missing field counts as zero.
- **retired_to_cast sites**, over the whole ledger: each `path:line[,n] CAST ...`
  entry must name an existing line that contains CAST (whitespace ignored). CAST is
  the first cast spelling after the location: `(s16)`, `(u16 *)`, `(S_x *)` or
  `*(u8 *)&`. `,n` with n greater than the line is a second line, which must hold
  CAST too; a smaller n is a span of n lines from the line. `{site, cast}` objects are
  checked the same way. Entries without `path:line` (`path (former member sites)`,
  `path (u16) (cast gone)`) are notes; `path:line` without a cast only needs the
  line.
- **field rule**, on every entry that holds its cast: the cited span (the line or
  lines, the `,n` lines, plus the next line after a pointer cast or a cast that ends
  its line) must reference the row's field, `->field` or `.field` for the last
  component of the row's path. Accepted classes: `field`; `alias` (a named member of
  the row such as GridPoint `x`/`y`, or a field in the same declarator list as the
  row's, `u16 angle_x, angle_y, angle_z;`); `named` (the entry's own text names the
  referenced member: `(u16) value cast of y`, `(s16)effect->ticks_left`, a dict
  entry's `to`); `renamed` (the path is `unk_XX`/`field_XX` and the cast applies to a
  member that a record of the cited file, per clang record layouts, places at offset
  XX); `typedef` (a typedef or variable row, path == owner, whose span names the
  owner or a member declared with that type). Reported only: `renamed?` (a
  differently named member whose offset could not be checked), `typedef?`, `nofield`
  (the cast applies to a local, an array element or a call). Failing: `wrong`, a cast
  of another member stands on the line, the row's field and its aliases are nowhere
  in the span, and no rename is possible (every cast is on an `unk_XX` member, the
  owner's record in the row's file still declares the field, or the layouts place
  the member elsewhere). When the owner's record is gone from the row's file (deleted,
  or its object folded into another record), a cast of a differently named member is
  `renamed?`: no layout can say where the deleted record's field was. `--no-layouts` skips clang; renames are then `renamed?`.
- `--fail-new` fails on entries stale or `wrong` on HEAD that were neither on BASE
  (same entry, BASE text, HEAD's record layouts); `--fail-all` fails on every stale
  or `wrong` entry; with neither, sites are reported only. `--list` also prints the
  report-only classes.
- **weak evidence** (report only): retired rows with load data, by how many mapped
  loads (lb, lbu, lh, lhu, lw; stores never vote) they rest on: fewer than 5, and
  exactly 1, for the whole ledger and for rows newly retired since BASE.

`--rederive` proposes current lines for stale and `wrong` entries: it follows each
file's history from the newest commit where the entry held (cast and field), through
the diff to the current text, or else takes the nearest line holding that cast; a
line that fails the field rule is never chosen, and with a history anchor neither is a line whose
cast applies to another object (the operand's pointer or variable as spelled: a same-text cast of a
same-named member reached through another pointer is another object's cast; when only such lines pass
the field rule the entry is `held`: left stale and reported, neither moved nor marked gone). When no such line is left (for
example a retype removed the cast), the line number is dropped and the entry ends
`(cast gone)`. Each proposal is labelled (`history`, `history-renamed` when the line
passes only through a proven rename, `history+field`, `field`, `gone`) for review;
`--write` applies them. Only `retired_to_cast` changes.

A retired row whose casts were kept while their operand was respelled (the record that held the field
replaced by a declared record) is re-cited by `tools/typing/union_view_retire.py --mode recite --since BASE`:
each BASE site that held the cast on the row's field is carried through the diff onto the cast with the same
text on the same object, whose member must sit at the field's offset with its width (clang layouts); the
entry is written `path:N CAST value cast of <members>` (`named`) and the retirement stays.  A cast that is
gone, or stands on another object or member, refuses the row.

- **prototype-floor blocking spellings**: each `blocking` entry of
  `ledger/prototype_floors.jsonl` must still be declared at its file (`declaration`, else
  `path`) with that signature, compared after `decl_agreement.py` normalisation (parameter
  names, whitespace, struct keywords and scalar typedef aliases do not matter; `()` matches
  only an unprototyped declaration). `--fail-new` fails an entry stale on HEAD that was not
  stale on BASE (a respelled or removed declaration the row still cites); `--fail-all`
  fails every stale entry. The floor is then obsolete or must be re-solved.
- **public ledgers** (audit rule R12, `ledger_public.py`): a public file that differs
  from BASE (`ledger/*.jsonl|json`, `tools/**/*baseline*.json`, `config/*.tsv`) must not
  gain a lane-local string: a `work/` or `out/` path, a home or session scratch path, or
  a lane name (`r1NNw_x`, `rNN_x`, `cNNN_x`, `opus_x` and the other model prefixes,
  `batchACN`). `--fail-new` and `--fail-all` fail on a new one. Cite evidence by
  repo-relative path, function name or landing (`r121 B21`, `ACCURACY 145`) instead.
  `ledger_public.py census` counts the strings already there (the pin-campaign
  journals keep theirs); `ledger_public.py scrub --write` rewrites them in the review
  ledgers it lists, in place and idempotently, so it can be re-run after a merge.
  A `"tree"` commit hash must be a full hash in public history (or null): an abbreviated
  (7-39 hex) one always fails, and in a lane root (it has `SCRATCH_HEAD`) HEAD and the
  local master are the lane's own commits, so pass the master commit as `--public-ref`.
  A BASE that `git diff` cannot read fails the check instead of comparing nothing.

- **developer symbols** (docs/EVIDENCE.md: keep an original developer identifier): a BASE
  `config/names.tsv` function row whose name is a developer identifier (the name, `FNO_<name>`
  or `S_<name>` is #defined in `include/script_symbols.h`, a `..._script_flag_<x>` setter's
  flag `F<x>` is, the name is a Psy-Q function `include/sdk` declares, or the evidence cites a
  symbol dump or a developer symbol/name/identifier) must keep its name on HEAD.  A row whose
  address HEAD names differently and no longer with the BASE name fails `--fail-new` and
  `--fail-all`, unless the HEAD row's evidence records the owner's decision as
  `owner decision <id>: developer symbol renamed ...`.  A per-image row added beside the
  developer name is not a rename.

```sh
python3 tools/lint/ledger_integrity.py BASE --fail-new
python3 tools/lint/ledger_integrity.py BASE --rederive          # review, then --write
python3 tools/lint/ledger_public.py census                       # lane-local strings per public file
python3 -m unittest tools.lint.test_lint_closure tools.lint.test_ledger_integrity tools.lint.test_ledger_public \
    tools.lint.test_ledger_refresh
```

### Ledger refresh after renames

`ledger_refresh.py` re-derives every stored path, line number, caller, function name and
spelling in the public ledgers from the tree, `config/names.tsv` (all of its revisions:
`(renamed from X)` rows, per-image rows, and per revision the address whose row lost one
name and gained another) and git's rename history: `config/names.tsv` evidence,
`ledger/prototype_floors.jsonl` (name, definition, blocking spellings, arity call lines),
`ledger/prototype_identities.jsonl`, `ledger/bridge_casts.jsonl` (file, function, site id),
`ledger/unions.jsonl` (cited sites and prose; a union id renamed with its header moves in
`union_baseline.json` and `debt_baseline.json` `bad_label_sites` too; stale `retired_to_cast`
lines through `ledger_integrity`'s re-derivation), `accepted_warning_sites.tsv` rows (never
the stamp line), the debt, prototype and soundness baseline keys, `ledger/layout_inline.jsonl`
(through `tools/typing/refresh_layout_inline.py`) and the path table of
`tools/typing/union_census.py`.  A missing path follows the row registry
(`tools/source_layout.py`: the physical row files before the layout moves), the merged-TU
records, git renames, and for a deleted file the one file its functions are defined in now; a
cited line moves when it is unchanged or cited a function's definition, else it is dropped.
With `--base BASE` (the batch start), a `config/names.tsv` line citation of a file that still
exists but was edited since BASE, and that the row has cited unchanged since BASE (or holds
what a refresh at BASE derives from its BASE citation of a path already gone then), follows the
file's BASE-to-current line diff the same way; a citation the row rewrote since BASE is left
alone, so a `--write` is a fixpoint.
A floor's arity call line is re-derived from its caller's calls in order (equal counts only),
and a blocking entry whose file no longer declares its spelling takes the one file that does
(a declaration moved to its owner header).
A stale name resolves through the recorded renames; several candidates (an old name that now
names two functions) are narrowed to the ones a file the same record cites defines.  Text that
records an old name on purpose (`(renamed from X)`, also `(renamed from X, earlier Y)`, and
`previously X`) and identity fields
(`func_<addr>` symbols, layout_inline `tu_old`/`member`, bridge `legacy_line`) are never
rewritten.  A debt by_file row of a file that no longer exists moves to a git-renamed file
without a row, else it is dropped and `by_class` lowered by its counts.  What cannot be
re-derived uniquely is listed as UNRESOLVED and never guessed.

```sh
python3 tools/lint/ledger_refresh.py --check [--base BASE] [--list]   # exit 1 if anything would change
python3 tools/lint/ledger_refresh.py --write [--base BASE]            # apply, review the diff, commit
```

Run it in the batch finalize after the layout-inline refresh and before the debt check, with
the gate "refresh changes nothing"; about 30 s on the full history.  In a root seeded from one
commit, history covers seed..HEAD, which is the staleness the batch itself introduced.

### Recommended landing order

1. In the batch finalize step, after the layout, debt and union checks: run
   `lint_closure.py BASE --port "$PORT"` on the batch root (BASE = the master commit
   the batch lands on), then `ledger_integrity.py BASE --fail-new` (it replaces a
   check limited to the rows a batch changed, and also guards `loads`). Re-derive
   stale lines with `--rederive` on the batch tree; line numbers recorded on a branch do not
   survive merges.
2. After each landing (or batch of landings): `lint_closure.py BASE --full
   --base-census PREV --save-census NEXT --port "$PORT" --jobs 4`, which catches
   anything a capped closure skipped and leaves the base for the next landing.
3. `lint_build.py --check` against `baseline.json` is the long-term ratchet. It
   fails until a reviewed `--write-baseline` records the current counts; until then
   the per-landing no-increase gates above are what stop warning growth.

## Compiler-dependent semantics (report only)

Byte-exact matching proves the C compiles to retail's bytes under gcc 2.x; it cannot see C whose meaning another
compiler may choose differently (argument evaluation order, stack frame layout, plain `char` signedness,
undefined shifts or reads). The native port compiles the same sources with a modern compiler at `-m32`, so these
lints look for that C. They live in `tools/semantics/`, are report only (no landing gate runs them), and each has a
committed baseline in `tools/semantics/baselines/`. Baseline rows are keyed without line numbers (class, file,
function and the site's text) with a site count, so moving a site does not fail `--check`; a key whose count
rises, or a new key, does. Outputs go to `--out` (default `work/semantics/<lint>`). Review a new site, fix it or
comment it (`BUG:`/`NOTE:`), then re-record with `--write-baseline` and review the baseline diff.

| Lint | Catches | Run time |
| --- | --- | --- |
| `clang_pass.py` | `clang -fsyntax-only -m32` with the census flags and a semantic warning set: unsequenced side effects, tautological bitwise compares (`(f \| 0x2000) != 0` meant `&`), uninitialized and conditionally uninitialized reads, constant conversion, shifts out of range, division by zero, array bounds, missing returns, comma operators, null dereference. Every class clang prints is kept except those the gcc census or other ratchets own (`COVERED`: pointer/integer conversions, incompatible pointers, K&R prototypes, pointer sign and similar), so subgroup tags such as `-Wtautological-bitwise-compare` are never lost. A TU clang cannot compile is a `compile-failure` row. | about 1 min at 8 jobs |
| `seq_scan.py` | An out-parameter read in the same full expression without a sequence point: `create_label(select_item(&info), info)`. The callee writes `info`, and C does not order the evaluation of the arguments. Lexical: `&&`, `\|\|`, `?:`, a comma operator and a plain `=` target sequence; argument commas do not. gcc's `-Wsequence-point` (now in `lint_build.WARNINGS`) cannot see a write inside a callee. | about 10 s |
| `frame_ptr.py` | Cast address arithmetic off an object, `(u8 *)&obj - 0x24`, `((u8 *)&obj)[-4]`, `(unsigned long)&obj - 0x3C`, `(u8 *)&obj + idx - 0x28`, `(s8 *)&obj + i * 4`. Each site is classed as `local`/`local-part` (stack frame), `global`/`global-part` (data) or `member` (through `->`). The object's `sizeof` is measured by a clang probe of the TU. `outside` (a negative offset, or an offset at or past the size) and `unknown` (a variable term, or no size) are baselined; `inside` is listed only. A frame walk depends on how the compiler laid out the stack; a data walk depends on the link order. | about 15 s |
| `char_diff.py` | Functions whose code changes between `-fsigned-char` and `-funsigned-char` (clang `-m32 -O1 -S`, hashed per function), i.e. plain `char` reads whose meaning depends on the host's char signedness (ARM/PowerPC hosts make it unsigned). Granularity is (TU, function). | several minutes at 8 jobs (about 12,000 compiles) |

```sh
# PORT: the private port clone's directory holding tools/build.py and include/ (as for lint_build.py)
nice -n 10 python3 tools/semantics/clang_pass.py --check
nice -n 10 python3 tools/semantics/seq_scan.py --check
nice -n 10 python3 tools/semantics/frame_ptr.py --check
nice -n 10 python3 tools/semantics/char_diff.py --check
python3 -m unittest tools.semantics.test_semantics
```

`--only FILE ...` narrows a run (it cannot check or write a baseline), `--jobs N` sets the compile pool
(default 8), and `--write-baseline` records the current sites. `seq_scan.py` needs no port. The others take the
census flags from the port builder exactly as `lint_build.py` does, minus its gcc `-W` selection.
The static analyzer pass of the audit (`clang --analyze`, about 18 CPU-minutes, mostly null-dereference false
positives) is not one of these tools; run it occasionally by hand.

## Readability debt ratchet

`debt_check.py` is a dependency-free lexical census of every physical
`src/**/*.c` file, including merged translation units and unregistered source
fragments. It shares the function, token and pointer-cast recognizers from
`tools/readability/score.py`; it does not compile or preprocess C. Header
ownership and layout equivalence still require review.

```sh
nice -n 10 python3 tools/lint/debt_check.py --summary --check
python3 -m unittest discover -s tools/tests -p 'test_debt_check.py' -v
```

Each `(file, definition symbol, occurrence)` has a separate record. File-scope
code uses `<global>`. The classes are:

| Class | Unit |
| --- | --- |
| `local_externs` | Explicit `extern` declarations in C files, including block scope, plus bare file-scope function prototypes. Each declaration counts once; static prototypes, typedefs and definitions do not. These are decision-74 folder-header ownership candidates. |
| `generated_layouts` | Distinct `S_XXXXXXXX` or `S_XXXXXXXX_suffix` names per scope, including `S_func_XXXXXXXX` variants. A struct tag and typedef alias for the same view count once in that scope. |
| `m2c_macros` | `M2C_` identifier occurrences, plus actual `#define M2C_...` directives. |
| `goto` | `goto` tokens. |
| `volatile` | `volatile` tokens. |
| `pointer_casts` | Spelled pointer casts recognized by the existing readability lexer. |
| `sign_views` | Lexical source member accesses named `s`, `u`, `as_s8/u8/s16/u16/s32/u32`, `whole`, `signed_whole`, `signed_byte`, `halves`, or `signed_bytes`. These are candidates; a member name alone does not prove a signedness pun. |

Comments and quoted contents do not count. Cast density is the ratio of
pointer casts to nonexempt C tokens. The TSV prints casts per 1,000 tokens for
inspection; density never fails a check. Removing declarations or other tokens
may increase density while the absolute cast count stays constant or decreases.

`--summary` also reports pointer casts contributed by file-local macro bodies
and by macros from reachable `include/` headers, beside the lexical
`pointer_casts` class. `--macro-casts` requests the same two reports without
printing all class totals. `debt_macro_casts.tsv` and
`debt_header_macro_casts.tsv` give the use sites. Header includes are followed
transitively; conditional `#if` branches are not evaluated, so these are
lexical exposure counts. A local redefinition or `#undef` masks a header
macro at later sites. Both macro totals are recorded in `report_counts` in
the baseline, but remain report-only: `--check` does not ratchet them. Do not
add the three counts into a single debt number.

The summary splits `sign_views` into `s_u`, `as_signedness`, and
`other_width_views`. It also reports unions in `src/` and `include/` with
immediate signed and unsigned integer members of the same width. The union
count and the total of all braced union definitions are no-growth ratchets in
`--check`. `debt_signedness_unions.tsv` lists the signedness sites.
`debt_bad_label_unions.tsv` lists simple union members with an unsigned `s`,
a signed `u`, a pointer or function pointer given an `s` or `u` label without
matching pointee signedness, two distinct pointer member types, or duplicate
declared types. The baseline records those site
identities; `--check` rejects a new bad-label site while allowing a known one
to be repaired. A site is keyed by file, trailing union field name, and its
ordinal among that file's same-named unions. Inspect the finding before
relabeling: lexical types and labels do not establish the original data model.
For a batch that changes a union member access, run
`python3 tools/typing/union_relabel_check.py --base HEAD` before committing.
It reports old member spellings left elsewhere in each edited file for a
whole-file audit. For two-way `s`/`u` swaps, it checks unchanged access lines;
an inline union declaration swap without a corresponding use-site edit is
also reported.

The `local_externs split` line divides the `local_externs` sites by the symbol
each declares: `named_data` and `named_functions` wait on owner headers,
`D_data` and `func_functions` (address-named `D_`/`func_<addr>` symbols) wait
on naming, and `mixed` is a statement declaring several kinds. The split sums
to `local_externs`; it is report-only and not in the baseline.
`tools/typing/extern_trial.py` moves the named part one name at a time.

The summary inventories braced struct/union typedef aliases as well. It counts
unique non-`S_` aliases containing an eight-digit hexadecimal address across
`src/` and `include/`, and named non-address typedef declarations in `.c`
files used by exactly one function in that file. `debt_view_inventory.tsv`
shows each source typedef and its function users. These report-only counts
do not judge whether a named local view is appropriate.

### Readability and prototype-gap counts (report only)

`debt_check.py --summary` also prints report-only lines computed by
`tools/lint/readcounts.py`. They have no baseline and `--check` never fails on
them; they say how far the tree is from one canonical signature per function
and from code a reader can follow. Comments and string contents never count.
Per-file facts and the whole aggregate are cached under the report cache
(`readcounts/`), keyed by content hashes of every `src/**/*.[ch]` and
`include/**/*.h` file plus the two tool files, so an unchanged tree costs one
read-and-hash pass. The item lists land in `build/readcounts/` (or
`--readcounts-out DIR`), never in the tracked tree or `work/`:

| Summary line | Meaning | List |
| --- | --- | --- |
| `prototype names multi-signature` | Declared function names (non-static, every prototype, block-scope extern and definition in `src/` and `include/`) with more than one distinct signature after `decl_agreement` normalisation (`()` is skipped, as it agrees with anything); the declaration sites of those names; how many also disagree beyond `()` and `void *`. | `signature_conflicts.tsv` |
| `declaration sites per declared name` | Mean declaration-plus-definition sites per name, names in more than one site, and the top five names. | `signature_conflicts.tsv` |
| `duplicate function definitions` | Non-static names defined more than once, split into identical bodies (same normalised head and body text) and differing bodies. Placed copies in different overlays are legitimate; the differing count is the one to triage. | `duplicate_definitions.tsv` |
| `address-named tokens` | `func_8xxxxxxx` and `D_8xxxxxxx` identifier tokens in code (and distinct names), plus how many more sit in comments. | `address_func_tokens.tsv`, `address_data_tokens.tsv` |
| `unk_/pad_ member tokens` | Identifier tokens starting `unk_` and `pad_`. | `unk_tokens_by_file.tsv`, `pad_tokens_by_file.tsv` |
| `struct typedefs in .c files` | `typedef struct [tag] { ... } Name;` in `.c` files, copies sharing an exactly equal body, and type names carrying several different bodies. | `struct_duplicate_bodies.tsv`, `struct_names_with_several_bodies.tsv` |
| `local views with <=2 non-pad fields` | Those `.c` struct typedefs whose top-level members, other than `pad*`/`reserved*` names and unnamed bit-fields, number at most two (an anonymous union member counts once): casts spelled as structs, which go away when their base is typed. Split by field count, and the copies among exact-duplicate bodies. | `struct_duplicate_bodies.tsv` |
| `duplicate #include lines` | Extra copies of the same `#include` within one file. | `duplicate_includes.tsv` |
| `stale tool comments` | Comments carrying lane or tool stamps (`cfail-repair`/`tf7-phase`, evidence banners, tool-written header notes, cohort/group ids, lane receipts, review pending, `MECHANISM:`); a comment counts once per tag. | `stale_tool_comments.tsv` |
| `placeholder identifiers` | `argN`, `var_*` and `temp_*` identifier tokens in code, and how many are named only in comments. | `placeholder_identifiers_by_file.tsv` |
| `weak parameter types` | Signature quality: parameters of `.c` function definitions (prototype-style lists) declared `void *`, a generated view (`tools/typing/caller_types.py`'s generated-name pattern), a struct typedef of the same file, or a byte pointer, by kind, and how many definitions have one. | `weak_parameters.tsv` |
| `m2c artifacts` (five lines) | What an m2c import leaves behind that no counter above sees, all in code except the `/* extern */` comments: `M2C_` tokens in `src/` and in `include/` (with the files holding them); `#include "m2c_compat.h"` lines by what the including file uses from it (nothing, only `NULL`, anything else; the header is retired since, so any such line is new); m2c-numbered labels (`loop_N:`, `block_N:`, `caseN:`) and the gotos to them; `/* extern */` comments; `unkNN` (no underscore) and `field_XX` tokens. A report only: no baseline, no gate. | `m2c_compat_includers.tsv` |

Unit tests: `python3 -m unittest tools/lint/test_readcounts.py`.

### Bridge-cast ledger (decision 75)

`ledger/bridge_casts.jsonl` began with 264 rows from four older TSV
layouts. Each row has a stable `site_id`, physical `file`, `function`,
`cast_text`, same-text `ordinal` in that function, `reason`, `evidence`,
`status` (`open` or `retired`), and `retired_by`. Run
`python3 tools/lint/debt_check.py --bridges` to verify that every open literal
still occurs in the named function at least as many times as its ordinal.
This check is independent of the full debt census.

All 293 rows are retired: no bridge cast is open, and decision 75 excuses no cast
any more. The file is kept as history and so that a returning cast is recognised.

Decision 75 retires a *cast site* when the spelling is absent from its current
function; the row stays in the ledger with a reason. A missing spelling does
not prove its underlying type or callback contract was repaired. The import
marks these rows `retirement_kind: literal_absence` and
`semantic_status: unresolved`. Legacy rows that explicitly described an
initializer mismatch with no cast are retained as
`retirement_kind: conceptual_no_cast`; they also leave the semantic question
unresolved. A later owner may change `semantic_status` only with source and
byte evidence. The original line and status remain as historical fields, not
as current-line assertions. A new bridge is `open` until its exact text is
removed; retirement keeps its row and records what removed it. Retire rows
with `python3 tools/lint/bridge_check.py retire --site SITE_ID [--site ...]
--retired-by TEXT`: it refuses a row that is not open or whose literal is still
present, writes `retirement_kind: literal_absence` and `semantic_status:
unresolved`, and changes nothing unless every named row qualifies. The ledger
is not edited by hand.

### Prototype consistency

`python3 tools/lint/debt_check.py --prototypes --check --out OUT_DIR` reports each
uniquely defined function with a declaration that disagrees in canonical
return type or explicit arity. The scan uses the header planner's typedef
visibility and container binding, so `s16`/`short`, `s32`/`int`, and
`struct X *`/`X *` aliases compare equally. Unprototyped `()` declarations
do not assert an arity. `include/modules/`, `include/sdk/`, and names already
recorded in `ledger/prototype_floors.jsonl` are excluded. The separate
`proto_baseline.json` records known site IDs; `--check` rejects a new one, and
a known one that is no longer found.
`--prototypes --write-baseline` updates the known set after a reviewed change. The report
also inventories names with multiple definitions. Equal canonical signatures
and equal masked bodies are marked `same_body_copies`; different signatures
are `different_contracts`; equal signatures with different bodies remain
`identity_review` until creator/caller evidence can classify them. Counts are
triage leads, not permission to change a call ABI without byte proof.

`--baseline FILE` defaults to `tools/lint/debt_baseline.json`. `--check` fails
on any increased class total, file class count, or function class count.
Improvements in another class, file or
function cannot pay for new debt. New scopes start at zero debt; removed scopes
are allowed. A definition/file rename retaining debt needs an explicitly reviewed
baseline key migration. The sparse baseline records only files and scopes with
nonzero debt. An absent file, function or class count means zero. The TSV census
still includes every file and function. Invalid baseline records, unmatched
delimiters and malformed markers fail closed.

Baseline schema 3 groups `by_file` by directory, then filename. A file record is
`[total_tokens, scopes]`; each scope is `[tokens, counts...]` in the order listed
in `classes`, with trailing zero counts omitted. File class counts are the sum
of its retained scopes; `by_class` retains the totals for all seven classes.
Zero-debt scopes (including `<global>`) need no record, but their tokens remain
in `total_tokens` to preserve the census denominators. Keys are sorted,
with one physical file per line and no source line numbers. `bad_label_sites`
stores the existing union findings, and `report_counts` stores macro casts,
signedness-union totals, the all-union total, and view inventory totals. The
two union totals are ratcheted.
The packed scopes avoid storing paths and file/scope totals twice.

A comment of the exact form `/* BYTES: <one-line reason> */` exempts its adjacent
code site. A leading marker covers the following statement, declaration or
braced control arm; a trailing marker on a statement's line covers that
statement. A marked `do { ... } while (0);` exempts the wrapper shell; its body remains
measured so ordinary debt inside a recorded scheduling fence stays visible.
The enclosing function remains checked; a marker on a whole definition is
refused. Only add markers where recorded retail
evidence supplies the reason; the marker itself does not establish evidence.
Exempt tokens are removed from both cast numerator and density denominator.

`--root` defaults to the repository; `--out` defaults to `work/debt`. Outputs
are `debt_functions.tsv` (per-function PASS/FAIL with `--check`),
`debt_files.tsv`, and `debt_summary.json`. `--only src/path.c ...` is a focused
census and cannot check or write a baseline. Source reads are capped at 4 MiB
and source symlinks are refused. No work directory is scanned.

After reviewing reductions or an intentional baseline key migration:

```sh
nice -n 10 python3 tools/lint/debt_check.py --summary \
  --baseline tools/lint/debt_baseline.json --write-baseline
```

Only a complete census without parse/marker errors may write a baseline.
Review its diff; raising a count to silence a failure defeats the ratchet.

`tools/land_make.sh` runs this complete baseline check after applying patches
and the existing changed-source debt scan, before layout checks and configure.
Failures leave the applied tree and `build/landing/debt-baseline.log` for review;
no build or commit follows a failed check.

## Callback and cross-unit soundness

`soundness_check.py` shares this tool's TU census and original-header flag
extraction. It never imports the private builder or repairs game source.
Use a private port checkout at the version recorded with your baseline:

```sh
nice -n 10 python3 tools/lint/soundness_check.py --port "$PORT" \
  --out work/soundness-gcc --mode callbacks --cc gcc
nice -n 10 python3 tools/lint/soundness_check.py --port "$PORT" \
  --out work/soundness-clang --mode callbacks --cc clang
nice -n 10 python3 tools/lint/soundness_check.py --port "$PORT" \
  --out work/soundness-lto --mode lto --cc gcc
```

Both modes use 32-bit pointers, `-fwrapv`, at most four compiler workers and
niceness 10. GCC enables `-Wcast-function-type`; Clang additionally enables
`-Wincompatible-function-pointer-types` and `-Wcast-function-type-strict`.
LTO compiles every selected unit and materializes a relocatable GCC LTO link
with `-Wlto-type-mismatch -Wodr`. Undefined externals may remain unresolved;
duplicate definitions and compilation/link failures fail the run. Overlay
namespace conflicts require triage; the tool never suppresses them. This is
a type diagnostic link, not a runnable port or proof of retail byte identity.

Each run writes findings, failures, sanitized logs and a summary. Keep the
output ignored and private: it includes objects. `--only PATH...` is diagnostic
and cannot check or establish a baseline. Add `--baseline FILE --check` to
ratchet a reviewed full run; use `--write-baseline` to record it. Failed runs
cannot write a baseline. Baselines pin compiler, flags and selected TU paths;
every new diagnostic identity fails even if the total count stays equal. Schema 2
also pins occurrence counts for each identity, so another identical bad cast in
the same function fails. Reductions remain allowed.
A missing baseline is an error, never an implicit clean starting point.
Run `python3 -m unittest discover -s tools/tests -p test_soundness_check.py -v`
for ratchet and real 32-bit LTO detection tests.

Clang uses explicit `-Wno-error=` settings for the pre-existing GCC diagnostic
classes (integer/pointer conversions, implicit declarations and return types).
Those warnings remain in logs; the existing lint census owns their ratchet.
Callback warnings remain enabled. Other Clang errors still fail the census.
Clang function ownership is recovered with the existing C declaration scanner,
so identical warnings in different functions retain separate identities.
`lto-symbol-kind` also records GCC errors that redeclare a function as data or
vice versa. Raw logs are preserved in full beneath the ignored output directory.
The header-group manifest also records eight reviewed code-address aliases.
The native compilers require each target to be a function and each alias to have
a compatible function type, catching arity, return and parameter regressions even
when both names are unused. `test_header_types.py` exercises valid pairs and
wrong arity, return, parameter and function/data pairs with GCC and Clang.

The flag reader accepts both legacy literal `CFLAGS` lists and the shared
`native_units.cflags` API. It selects GCC or Clang flags for the requested compiler,
with O1, sanitizers off and coverage off; pointer-width and diagnostic options
remain owned by the lint commands. Only the flag function is evaluated: builder
startup, module startup and disc extraction are not executed. Compiler, flags,
TU selection and diagnostic occurrence pins remain enforced by the existing baseline.
Run `python3 -m unittest discover -s tools/tests -p test_native_flag_api.py -v`
for compatibility and startup-side-effect regression checks.

The bundled `soundness_gcc_baseline.json` records the reviewed 6,013-TU GCC
callback census (24 diagnostic groups, 29 occurrences); it is not an LTO or Clang baseline.


### Aggregate header type checks

Run `python3 tools/lint/header_types.py --out build/header_types.json` to compile
reviewed owner headers together with their imported data declarations under both
32-bit GCC and Clang. Every group in `header_type_groups.json` must compile with
zero errors; the reviewed baseline is a clean group list, not an allowlist of
conflicting declarations. The first group joins resident window, message, menu and VM
owners with `slus/data.h`. It guards eleven repaired function-as-data declarations,
including three unused extern conflicts that the LTO census did not emit.
Existing owner prototypes supply all types; this tool synthesizes no prototypes.
Warnings remain the responsibility of `lint_build.py` and the callback census.
This check covers the listed aggregates, not every declaration in the game.

Run `python3 -m unittest discover -s tools/tests -p test_header_types.py -v` for a
real-compiler regression that rejects an unused function/data disagreement and
accepts a separate data symbol. New groups must first compile cleanly under both
compilers. Do not add a conflicting declaration to an exception baseline.

The `town_callback_owners` group joins the map, person and player callback
owners, including five registered code-address aliases. Each alias has the
same prototype as its registered handler; no data object is implied by an
address spelling. The LTO link honors `--jobs` as well as the compile phase,
with a maximum of four workers.

The `audio_command_owners` group joins the command FIFO feature with its audio
and entity imports. The owner declares one count halfword and 32 payload
halfwords. `test_resident_bit_return.py` compiles a real result-using caller
with GCC O0, GCC O2 and Clang O2 to guard the resident-bit query return contract.

## Declaration agreement

`tools/lint/decl_agreement.py BASE [HEAD] --fail-new` compares every declaration of
each function whose declaration or definition changed (file-scope prototypes, block-scope
`extern` lines, other headers) with the HEAD definition, after normalising whitespace,
parameter names, `struct` tags, scalar typedefs and array parameters. A disagreement that
did not exist on BASE fails; a return type of another width passes when a row of
`ledger/prototype_floors.jsonl` records that name, file and type with the reason `return_width`. The warning census cannot catch this case: a stale local
prototype leaves the same GCC diagnostic at the same site. `lint_closure.py` runs the check
after its warning gate (`--no-decl-check` skips it). Tests: `python3 -m unittest
tools.lint.test_decl_agreement`.

`decl_agreement.py --headers` checks the headers of the whole tree. Two headers that declare one
routine differently produce no message when no unit includes both. It compares each prototype under
`include/` with the definition in the header's own image. A routine without a C definition is
compared with its SDK header, or with its most frequent prototype. It exits 1 for a difference
that is not in `config/lint/header_declarations.tsv`, or that has grown since its row was written.
That list only gets shorter: include the owning header, then remove the row.

Data objects get the same pass. Every `extern` object declaration (file scope and block
scope) and every non-static file-scope definition of a name under `src/` and `include/` is
grouped by name; raw address names (`D_80123456`) group per overlay directory because every
overlay reuses the addresses. Element type and dimensions compare after the same
normalisation (`T x[]` agrees with `T x[N]`, qualifiers and `struct` tags do not matter, an
extent that is an expression is not evaluated). Classes: `incompatible type` (different
element, pointer against array, different rank), `size mismatch` (same element, different
known extent, or an extent that differs from the size in `config/slus_006.14.symbols.txt`,
the only per-object size source: other objects have no recorded size, so only declarations
are compared with each other) and `element type only` (same width, opposite sign). A name
fails `--fail-new` (and `lint_closure.py`) when it disagrees on HEAD and did not on BASE, or
gained a declared type BASE lacked; `--no-data` skips the pass. `decl_agreement.py
--data-census` lists every disagreeing name in the checkout, writes `build/decl_data.tsv`
(name, address from `config/names.tsv`, class, then every declaration site, definition and
symbol size with its type) and prints the top names; `debt_check.py --summary` prints the
count as the report-only `data_decl_disagreements` line.

Address-named symbols (`D_80123456`) are compared per load region, not per top directory, because an address is
reused by every image loaded over it (town scene images, the 0x80024000 effect slots, the species banks). A
declaration's region is the loaded image (a record of `ledger/instance_load_regions.jsonl`) that holds the declaring
file's code (disc offsets of its translation units in `config/link_graph/tus.*.jsonl`) and covers the address; a
file placed in several images joins them. The engines (town and dungeon at 0x80088760), the 0x800F6000 and 0x80170800 banks and the MAIN.BIN image come from the link graph's views where the ledger has no record. An address no image is loaded over is `resident` (compared across programs) below 0x80088760 and the program's own (`program/town`) above it; executable code outside every overlay declaring an engine address attaches to the engine images like a header; four dungeon/bank_d0a0 files that are byte-identical placed copies of town engine bodies count as the town engine. A header declaration is
compared in the regions of the files that include it by name and use the symbol. Named symbols keep the whole-tree comparison. The
region is printed with each disagreement (`[region town/0x6f4800]`, `resident`) and is the last column of
`build/decl_data.tsv`. Without the instance ledger the old top-directory key applies.

Tool notes (landing-review gaps): `debt_check.py --summary` keeps its report cache under
`build/debt_report_cache` (or `$XDG_CACHE_HOME/debt_check/...`, or `--cache-dir`), never `out/`, and `/out/` is
git-ignored so a stray `out/` cannot fail the lander's clean-worktree check.  Sign-view counting includes named
`unsigned_*`/`signed_*` member views (`unsigned_parts`, `signed_halves`, ...) as `named_sign_views`.
`decl_agreement.py` reports `void_pointer_stale` (a `void *` declaration of a record-pointer definition) and fails on
it only with `--fail-void`; `lint_closure.py` reuses its BASE tree for the check.  K&R (identifier-list)
definitions are definitions: their reference signature is the promoted one (s8/u8/s16/u16 -> int, float -> double),
the only prototype C allows in their scope.  A prototype that spells the promoted type where the formal is narrower
gets the report-only kind `knr_promotion` (the calling convention agrees, the types do not; `--fail-knr` fails a new
one, `lint_closure.py` always passes it, and `static_unified_proof` refuses it); a prototype spelling the narrow type itself agrees (GNU C lets it
override the old-style definition: cdk `c-decl.c` store_parm_decls); any other type is a `parameter N` disagreement.  `--knr-census` lists every K&R definition and its declarations.  `ledger_integrity.py --rederive`
moves lines by `git diff` hunk offsets before any text search.

Sign decisions (R17): raw lbu/lhu counts are a biased vote because a signed field also compiles to lbu/lhu in
increments, masks, same-width copies and shifts.  `tools/typing/sign_trial.py include/x.h::Record.field` flips the
declared sign, strips the casts to the new type on that field and recompiles the users through the recipe's
compiler cell, reporting per function identical or differs plus the recommendation (FLIP_CLEAN, FLIP_BETTER, TIE,
KEEP); `--check-removal` removes each minority cast alone and lists the NO-OP ones (`--identity` adds casts to the
declared type itself, `--stores` casts on the whole stored value of a plain store).  Casts are found on any base the
resolver can type, including cast chains `(s16)((T *)p)->field` and stacked casts `(u16) (s16)r->field`, and a field
spec may name a member of nested anonymous structs and unions (`Record.word.parts.high`).  `--place` counts the casts
the opposite declaration needs: it flips the field, strips every 8/16-bit cast on it, restores the old meaning in each
function whose code differs (uncast reads take a cast to the old type) and prunes those casts one at a time while the
code stays identical (`--apply` leaves the flipped tree written when every function is identical); compare its count
with the casts `--check-removal` keeps under the current declaration.  Run it in a private clone with
`--build-root` pointing at a tree that holds build/.state and toolchain/ (a run takes minutes on a busy box).
`union_census.load_check` now votes per access width (a byte view's lbu no longer counts for a halfword) and reports
`biased` when an unsigned declaration's lead rests on lbu/lhu loads with no unsigned-only consumer (access_sites.tsv
gains a `compound` column).  `ledger_integrity.py --list` shows evidence prose load numbers that differ from the row's `loads`.

## Retail text

Run `python3 tools/lint/retail_text.py` to check C sources and headers. The
scanner recognizes adjacent string literals and simple integer initializers
with ASCII, UTF-8 or Shift-JIS content. It reports paths, line numbers and
hashes. The exceptions in `config/lint/retail_text.allow` are scoped to both
the path and the exact payload hash.

Arrays of record types, preprocessor-built initializers and text assembled
through byte stores require other evidence. The scanner also skips comments
and preprocessor include filenames.

## Scene slot numbers

`python3 tools/lint/slot_names.py` compares the slot that each call of `register_object_slot_with_tables` registers
(a number or a name of `enum TownPersonId`) with the number in the name of the routine, in the name of its file and in the comment above it, and exits 1 on a
difference. Digits in a name are decimal: a file init_actor_slot_30.c that registers slot 0x30 (48) is refused.
The preflight runs it as `slot-names`; `test_slot_names.py` has passing and failing cases.

## One source for a routine of a monster

`python3 tools/lint/slot_copies.py` finds a routine of a monster that has more than one source. DUNGEON.BIN has the program of
each of the 45 ordinary monsters seven times, once for each slot of a floor, and the seven copies are the same code linked at
other addresses. One source stands for all of them; the other slots are entries of the link lists that name it as their home.
Two sources for routines that end at the same offset of the same monster are refused (exit 1), unless
`slot_copies_known.tsv` names them. That list may only shrink: a source in it that is no second source any more is refused too.
`--list` prints the present places as rows of the list.
The preflight runs it as `slot-copies`; `test_slot_copies.py` has passing and failing cases.

## Bare numbers of items, people and buildings

`python3 tools/lint/bare_ids.py` finds a number that stands where the source has a name: at a parameter called
`item_kind`, `item_id`, `person_id`, `building_id` or `lot`, beside a local of such a name or in a `switch` over it, beside
the members `subtype` and `kind` of an item, and in an item that is put together one byte at a time. The names are in
`include/shared/item_ids.h`, `monster_ids.h`, `town_person_ids.h` and `town_building_ids.h`. A place that has to stay is a
row of `bare_ids_known.tsv` with its reason; the check exits 1 on any other. `--write-known` only drops rows, and `--base REV` refuses a
list that grew since that revision (a row follows a new name only when the old one is gone and the new one did not stand there). The preflight runs it as `bare-ids` with its BASE; `test_bare_ids.py` has passing and failing cases.

## One written form for one thing

`python3 tools/lint/one_form.py` finds a 0 that stands for a null pointer, a hex shift count, a position (in a texture too), size or time in hex, an
enum with one enumerator, a callback whose parameters are not called `body`, `position`, `sprite`, `actor`, an opening brace on a
line of its own and two empty lines in a row. Masks, flags, addresses, angles, scales, speeds and colours stay hex. The text of the
program's help says exactly what each class takes in and what it does not see: it reads text without types and is a guard for new code,
not a count of the tree. A place that has to stay is counted in `one_form_known.tsv` by class, file and routine or enum, with its reason;
the check exits 1 on more, on a row that lists more than there are, and on a doubled row or an empty reason. `--write-known` only lowers and
drops rows, `--summary` prints the number of each class, and `--base REV` refuses a list that grew since that revision.
The preflight runs it as `one-form` with its BASE; `test_one_form.py` has passing and failing cases.

## The name of a routine at each of its places

One source can be linked at several places, and a place can bind another routine than the source names. `python3
tools/lint/bound_names.py` reads the link lists and refuses a name in `config/names.tsv` that repeats the name of the source at
such a place. `python3 tools/lint/callback_names.py` reads the tables of callbacks of the monsters from the disc
(`work/disc/containers`, or `--disc FILE`): the index is the role, and the name has to say it (`update_X_attack` at 0x11). A name
that has to stay is a row of `bound_names_known.tsv` or `callback_names_known.tsv` with its reason. Both exit 1 on any other,
`--write-known` only drops rows, and `--base REV` refuses a list that grew. Without the disc the second says NOT ASKED and
exits 0, or 3 with `--need-disc`. The preflight runs them as `bound-names` and `callback-names`, with its BASE and with the disc
required; `test_place_names.py` has passing and failing cases.

## Routines called by their address

`python3 tools/lint/address_calls.py` refuses an address symbol (`func_XXXXXXXX`) in the code of `src/` or `include/` when the routine
has a name in `config/names.tsv`, when only declarations of it are left, and when it has no name and no reason is given.
`address_calls_known.tsv` lists what stays: symbol, class, every file that uses the symbol and every file that declares it, each with
the count, and the reason, so a further call or prototype of a listed symbol is refused too, also in place of another one. The check
exits 1 on any other use and on a row that no longer fits, and 2 when a folder, `names.tsv`, the list or the base could not be read;
`--write-known` only drops rows and lowers counts, and `--base REV` refuses a list that grew and shows a changed class or reason. A
file that git shows as renamed between `REV` and `HEAD` keeps its counts, so a move has to be committed first. The check does not see
another caller in the same file under the same count, it does not look for a call through a number, and it does not check what a call
reaches at each of its places. The preflight runs it as `address-calls` with its BASE;
`test_address_calls.py` has passing and failing cases.

## One file for each spell

The game loads a spell of the dungeon as one bank of 0x6000 bytes, and `python3 tools/lint/spell_files.py` refuses a bank whose rows belong
to more than one source, that has a row without a source of its own or that has no row, a row in one of the six banks without a spell, and a
folder below `src/dungeon/spell` that holds the one file of a spell. `spell_files_known.tsv` lists the banks that have to stay apart: bank,
number of rows without a source, sources, reason. The check exits 1 on any other bank and on a row that no longer fits. It exits 2 and
decides nothing when a table, the list or the base could not be read, when the banks of the loader's table are other ones, when an id stands
twice or a row crosses the edge of a bank, and when a source is no tracked C file. `--write-known` only drops rows and lowers them, and
writes after everything was read; `--base REV` refuses a new bank or source in the list and shows a changed reason. A base without the list
is exit 2, unless it has no `spell_files.py` either. The check does not judge which file is the right one for a bank, and a source outside
`src/dungeon/spell` may be it. A caller that lost its prototype when a header went is found by the two compiler checks, as a new implicit
declaration. The preflight runs it as `spell-files` with its BASE; `test_spell_files.py` has passing and failing cases.

## Bare blocks

`python3 tools/lint/bare_blocks.py --check` refuses a brace block that stands alone as a statement in `src/` or `include/`: the
declaration goes to the top of the routine or of the block around it, and a step that several places share becomes a macro or an
inline function. The body of a `case` may keep its braces when it declares something. A block that the compiled bytes need is
counted in `bare_blocks_known.tsv` by class, file and routine, with its reason; a comment beside the block does not excuse it.
The check exits 1 on more blocks than listed, on a row that lists more than there are, and on a doubled row or an empty reason;
`--write-known` only lowers and drops rows, and `--base REV` refuses a list that grew since that revision, and every row when that
revision has no list. The preflight runs it as `bare-blocks` with its BASE; `test_bare_blocks.py` has passing and failing cases. The program reads tokens and expands no macro, so
it does not see braces after a macro call that has no semicolon, nor a `do { ... } while (0)` that is written out.

`python3 tools/lint/bare_blocks.py --summary` lists the brace blocks in `src/` function bodies that are not the
body of a function, `if`/`else`/`for`/`while`/`do`/`switch`, a struct/union/enum or an initializer: a C89
compound statement opened where a statement may open, often only to declare a temporary in the middle of a
function. Each is one row (`--tsv OUT` writes them all) of class `scoped_temp` (declares a temporary and uses it),
`case_block` (the whole arm after a `case`/`default` label, `case_plain` when it declares nothing), `expression` (`({ ... })`), `macro_expansion` (the written-out body of a
block-bodied macro in `include/` or the file, which should be used instead) or `other`; the shape column
normalizes the block (temporaries t0, t1, ...; any run without one collapses to E) so repeated devices group.
`--summary` also counts, report-only, pointer temporaries that only ever hold a member's address and are only
used as `*t`, inside and outside bare blocks.

Monitor: `python3 tools/lint/bare_blocks.py --base MASTER [--head REV]` exits 1 when HEAD adds a `scoped_temp` or
`other` block that has no adjacent `/* SCOPE: <one-line reason> */` comment (before its `{`, or first inside it).
A BYTES marker does not count: debt_check exempts the whole site a BYTES marker names, so before a `{` it would
also hide the block's casts. Rows are counted per function (case blocks apart), so moved code, renamed files and edits inside an
existing block are not new, and a named macro use is never a row. `--rev REV` scans a revision through `git archive` without touching the
working tree.

On master a777e706b9 removing the braces (declarations moved to the head of the enclosing block) compiled to the
same assembly for 2,560 of the 2,565 blocks whose variant compiled: the braces themselves are almost never what
the compiler needs. When a temporary is needed, it is usually a pointer to a member, used as `*t`: a store or
read through it is a memory reference gcc does not mark as a structure member, and its scheduler treats such a
reference differently against a fixed-address scalar (`true_dependence` in sched.c). Sometimes the real cause is a
read elsewhere spelled through a scalar alias of a member: in update_keima_view_actor_facing_and_frames.c the
camera angle read as the GameWork member let the plain frame-table stores match. That was not the cause for the
object flag word (`D_800814A0` is a small-data scalar in those units) nor for set_scene_position_triple (an int
array view of the position record matches); check each case.

## Source readers

`python3 tools/lint/source_readers.py` reads the plan that `make configure` wrote and fails on a `.c` or `.inc` file under
`src/` that no unit compiles or includes, on a module member with its own file that its unit does not include, and on a
routine that has a body in both. `make check` runs it. `unread_sources.tsv` holds the accepted files with a reason each; a
line that no longer hits is an error, and the list may only get shorter (`ALLOWED` in the tool goes down with it). `--list`
prints the accepted hits too. Tests: `python3 -m unittest tools.lint.test_source_readers`.
