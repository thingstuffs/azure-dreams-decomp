# Proof and source quality

The goal is readable C that rebuilds the retail game's exact bytes. Byte equality,
coverage, historical provenance and source quality are separate claims. The
[generated status page](../STATUS.md) reports their measured state; this page
defines the terms without duplicating changing totals.

## What is checked

| Check | Scope and limit |
|---|---|
| Per-row verification (`tools/verify.py`) | Ordinary SLUS rows compare pinned objects; overlay rows compare retail slices. Grouped SLUS candidates use their module/partition image context. This is the candidate feedback step. |
| SLUS image gate | Rebuilds the executable and checks its retail SHA-1. It also reports whether the build recipe still equals the pinned copy. |
| `make check` | Builds and compares every selected image and extra recipe layout with the disc. Current content-bound receipts identify compiled rows; native TUs use the canonical genuine ASPSX comparison when provisioned. |
| Byte-map census | Accounts for physical container extents, including code outside registered C, library code, data and unresolved spans. It does not turn a data label into compiled C. |

A row that matches by itself can still be linked at the wrong place or refer to the wrong
target. That is why an overlay change needs the image check, not only the row check.
Certificates of single modules, which older notes ask for, are no longer used.

Use [the source resolver](LAYOUT.md#find-the-file-of-a-row) to resolve row IDs to the editable TU.
Use [link lists](LINK_LISTS.md) to understand multiple placements of that TU.
Code sharing and compilation boundaries need evidence; adjacency alone does not
prove a historical source file.

## Quality levels

These levels accumulate requirements. `tools/levels.py` implements the exact
predicates and writes `ledger/levels.jsonl`; `tools/status.py` presents them.
The labels describe recorded, verified work, rather than a subjective reading
of a source file.

| Level | Additional requirement |
|---|---|
| L0 | Recorded byte-exact baseline at the registered recipe; a row without one gets -1. L0 alone says little about readability. |
| L1 | No decompiler boilerplate or blocking fidelity spelling; pin erasure has been attempted where pins remain. Whole functions emitted as assembly remain blocking. |
| L2 | Typed access replaces raw `M2C_FIELD`/`FIELD` access. Partial types may retain unknown fields. |
| L3 | A recorded source refinement is present, and every tail-jump dependency has an acceptable split audit. Unresolved or intra-function pseudo-call boundaries block it. |
| L4 | Byte-exact in a current make-checked image, in a registered module with a shared header, no pins or tail-jump dependencies, and no source-driven assembler imitation or contradictory compiler-cell fingerprint. The module is a modern grouping, not a claim about an original file. |
| L5 | No remaining blocking fidelity site, computed goto, inline assembly, `NON_MATCHING` guard or recorded compiler-model dependency. |

A byte-verified real `jal` call with no assembler rewrite can be excluded from
the tail-jump count when its split audit establishes that fact. A real call to
a non-returning function is not automatically a pseudo-call. The evaluator also
distinguishes a source-dependent assembler workaround from dependence on a model
of the toolchain; no row needs either now. The recipes are all recorded; of one compiler, 2.6.3, we hold no original: see
[FIDELITY.md](FIDELITY.md#compiler-and-assembler-evidence).

L4 and L5 are not a measure of readability. Both require a registered module,
and the modules and source files are a modern grouping. Most source files with
several functions of one image do not hold neighbours. The build links every piece at its known address, so a matching
image does not test which functions shared an original file. A low L4 figure
mostly means that few functions have been put into registered modules.

The machine-readable `l4_residue` and `l5_residue` fields say what keeps a row from L4
and L5. For a lower level look at the baseline and the table above. A matching image alone grants neither L4 nor L5, and
an exact C row does not prove that all other code in its container is decompiled.

## Making a change

Explain the evidence for the name, type, source shape or module boundary.
Compare the candidate at the registered recipe, then run `make -j4` and `make check`.
The landing regenerates the levels and the status page. A header change can
affect multiple containers; a shared TU can affect multiple placements.
[One change from start to finish](WORKED_EXAMPLE.md) shows the steps, and
[type consolidation](TYPE_CONSOLIDATION.md) covers shared types.

Preserve measured failures as explicit limits. An address, successful link or
passing byte comparison cannot by itself establish a type's meaning, a source
filename, a runtime load path or unreachable code.

The [decisions](DECISIONS.md) that still hold are on one page; the [record](history/decisions.md) has all.
Earlier entries can describe superseded tooling and totals; use the current
guides and generated status when checking a contribution.
