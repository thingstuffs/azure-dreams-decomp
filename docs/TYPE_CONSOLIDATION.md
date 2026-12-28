# Consolidating shared types

Use one shared definition when evidence identifies the same object across
functions or binaries. Partial views are useful while layout remains unknown;
they should not become competing declarations once the common type is known.
Shared game types live under `include/shared/`. A generated layout that is not
resolved yet has a name of `S_` and an address and stands beside the code that uses it.

## Evidence before replacement

Establish the storage base and extent, field offsets, widths, alignment,
signedness, pointer roles and all known users. Retail address formation is
useful evidence: one aggregate base and several independent symbols can compile
differently even when their addresses coincide. A frequent view is not by
itself proof of the original type.

Examples of shared definitions include `GameWork` in
`include/shared/game_work.h` and the object types documented by the current
headers. Read their comments for supported offsets and unresolved fields.
Use snake_case for new global/function names and PascalCase for types; preserve
proven developer spellings. Do not copy old camelCase examples as a new naming
rule. See [choosing a name](EVIDENCE.md#choosing-a-name).

Resolve overlapping views to a field type when evidence permits. Keep an honest
union, padding or `unk_XX` when it does not. Distinguish the object's real extent
from linker padding and from a larger address range through which a caller
forms a temporary view.

Two tables help to find candidates. `tools/struct_census.py` writes `ledger/struct_census.json` and
`ledger/struct_census_structs.json`: the local views, each with the global, the parameter or the expression it
was read through. `ledger/records.json` lists the generated shared records. Their counts describe the tree they
were made from, and the most common view is not thereby the right one.

Matching offsets and widths support one shared layout only when the views also reach the same object. Look at
overlaps, unions and the real storage where widths differ or one side is a pointer. Sign and qualifier
differences can change the code. Types of unknown width, members whose address is taken, function pointers and
`sizeof` need particular care.

## Verification scope

Type changes can affect loads, stores, aggregate copies, alias assumptions,
register allocation and address formation. Verify every affected row, including
unchanged users of an edited header, then run the corresponding retail windows
or executable image. A shared TU must retain all its siblings; a shared home
can have multiple placements.

Do not force a cast-free spelling when it changes the required bytes. Explain
the remaining view and the measured difference. Do not infer a larger object or
a false prototype solely to make a compiler emit a desired instruction.

## Family consolidation tools

The [tools of this step](../tools/consolidate/README.md) work on one family at a time.
Generated layouts (`S_<addr>...`, counted by `tools/lint/debt_check.py` as `generated_layouts`) are
consolidated one family at a time: the views a census identifies as one real object are respelled through
the shared type, their typedefs are deleted, and the casts the new types make redundant are folded.

1. **Census.** `tools/typing/field_census.py` (flow identity of every access site),
   `tools/typing/field_cast_census.py` (casts applied to untyped members of shared structs) and
   `tools/typing/layout_census.py` (`inventory`, `assign`, `report`) produce `layouts_census.tsv`: one row
   per family (`type:`, `field:`, `derived:`, `new:`, `singletons:`), with views, generated sites, casts,
   the swap planner's readiness and identity evidence, ranked by removed debt per file touched.
2. **Plan.** `tools/typing/layout_swap.py plan --family F.json --out DIR` checks every use of every listed view
   against the shared type (same offset, same access, sizes where a stride is used) and records identity
   evidence: `anchored` (a typed value flows into the view), `conflict`/`mixed` (another record does), or
   `shape` (layout fit only).  `"require_anchor": true` accepts anchored views only.
3. **Apply.** `layout_swap.py apply --family F.json --out DIR` retypes listed struct members first (`"retype_fields"`), then swaps the
   accepted views, folds redundant casts and retypes single-type locals.  It snapshots every touched file,
   measures Clang pointer-conversion warnings per physical TU before and after (any rise restores the
   whole batch) and restores any C file whose per-function debt rises
   (`--keep-on-warning` and `--keep-on-debt` switch this off).  `"hold"` prefixes are never
   edited (files that someone else is changing), except a header that `"retype_fields"` names.
4. **Prove.** `layout_swap.py prove --out DIR` refreshes `ledger/layout_inline.jsonl`, runs
   `tools/build/affected.py prove` over every edited file (rows, modules and placement copies), reverts
   the files whose own recipes are not PASS, and repeats, up to four rounds.  Look for PASS,
   commit, then `make -j8`.

Batch many views into one family file before proving; tidy refusals afterwards.  A view used for two
objects (a reused variable) is refused rather than renamed.  Raw-offset folds (`--raw-fold`) can change
gcc 2.x alias decisions and are left to `cast_wave.py`, which proves them site by site.

## One declaration per data object

A data object has one declaration, in the header of the folder that owns it, typed as its readers use it. Units
that used to carry their own `extern` line (an unsized array over a header scalar, a second extent, a missing
`volatile`) take the header's declaration when a compile trial shows their object is unchanged. Three things can
make a unit's code depend on the declaration: the declared size in units built with the default small-data
threshold, array or record access being loaded again after a store through a pointer where a plain scalar is not,
and `volatile`. `ledger/sized_declarations.tsv` is the register of the exceptions: one row per unit and object that
keeps its own declaration, with the shared declaration, the trial that showed the shared one changes that unit's
code, and the likely cause. A differing declaration without a row there is debt; a row is added only with its trial.

## Object kinds (callback bodies)

Most generated views with no shared type are object bodies that reach their functions as the `void *`
first argument of an update or draw callback (`run_active_node_callbacks` and
`dispatch_registered_draw_callbacks` call `callback(header + 1, header->position, header->sprite)`), so
flow analysis cannot link them.  `tools/typing/object_kinds.py` builds that identity from the object
system instead:

1. `extract` parses every registered physical TU with clang (the `field_census.py` front end) and walks each
   function in source order, rebinding pointer locals at each assignment, so one `object` variable used for
   three allocations stays three objects.
2. `report` finds header roots (allocator results and wrappers that return them, `ObjectNodeHeader *` values,
   arg0 of a known callback at -0x20), callback installs (a function symbol stored at header + 0x10 in any
   spelling, `register_node(header, draw)`, and creator wrappers whose parameter reaches such a store), then
   joins update callbacks into kinds: a callback that installs another on its own body (arg0 - 0x10), or one
   creation site installing several.  A join whose body layouts disagree is refused and the bridging callback
   is reported as `shared`.  Draw callbacks never join kinds; `draw_groups.tsv` lists the kinds drawn by each
   one (every body in a draw chain is read through the draw callback's view of the prefix).
   Output: `kinds.json`, `kinds.tsv` (one row per kind: creators, callbacks, views, merged layout extent and
   conflicts, casts that fold when arg0 / arg1 / arg2 are typed), `draw_groups.tsv`, `installs.json`.
3. Per kind: write `typedef struct { ... } XxxObject;` (the body, without the header; a node type
   `{ ObjectNodeHeader header; XxxObject body; }` only where creators want one) in the folder header that
   declares the callbacks, run `layout_swap.py plan/apply` with the kind's views, then
   `param_retype.py callbacks --spec SPEC.json --out DIR` to retype each callback's parameter (`{"type": "XxxObject *",
   "param": 0, "symbols": [...]}`; `param: 1` with `ObjectPosition *` and `param: 2` with
   `SpriteFrameState *` for the dispatched position and sprite).  Callbacks have no direct callers to vote for
   a type, so the kind supplies it; a direct caller must already pass a compatible value.  Prove with
   `affected.py prove` and a full build as for any family.

## Unused padding

A pooled node has a fixed size. Its position and sprite records, if it has them, stand at the end, and the body has the space before them. A callback may use only a few
fields in that area. Keep the gaps as padding when the object has its own kind and neither source nor
recorded accesses show a reader or writer there. The allocator clears the whole node, so its clear alone
does not establish a field. Check that the same observations include accesses to named fields. For a
static object, check accesses to the object itself.

Mark the definition with a `PAD:` comment and record the inclusive byte offsets and evidence in
`ledger/pad_records.tsv`, keyed by record and defining file. Check casts, aliases and copies that might
extend past a named member. A byte view, an accessed placeholder or a record that overlaps the node's
position or sprite needs further work. Recheck the entry if a new access appears. The evidence establishes
the layout but cannot recover the original declaration.

## Historical experiments

The [pilot design](evidence/type_consolidation_pilot_design.md) and
[pilot report](evidence/type_consolidation_pilot_report.md) preserve the original
method and measured outcomes. Later rulings appear in the
[decision record](DECISIONS.md). These documents include older
names, round identifiers and counts; use the current headers, alias table and
generated status for today's state.

Contributors can propose a bounded type improvement without replaying the old
automation campaigns. Include the evidence, dependent users, verified scope,
remaining conflicts and before/after hashes with the change.
