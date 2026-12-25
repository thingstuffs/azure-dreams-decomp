# Fidelity limitations

Matching bytes and recovering natural source are separate goals. A function
can match while relying on register pins, pseudo-calls or assembler rewrites.
The [quality levels](PLAN.md) and
[generated status](../STATUS.md) keep these dependencies visible.

## What to examine

| Residue | Question to resolve |
|---|---|
| Register, keep or scheduling pin | Which real source lifetime, dependency or declaration explains the required emission? |
| Call spelling used for a jump | Is it a real call, an inter-image transfer or a mis-split block inside one function? |
| Empty argument list | Which argument registers does the callee actually read? Caller-side register liveness alone is not a signature. |
| Address/page constant | Is the declared storage, compiler recipe and aggregate base supported by retail address formation? |
| Assembler compatibility pass | Does genuine ASPSX produce this expansion, or is the pass compensating for source/compiler differences? |
| Computed goto, inline assembly or `NON_MATCHING` | What behavior remains to be reconstructed in ordinary C? |

An object that compiles to the right bytes can still be linked at the wrong place or refer to the wrong target.
A change is therefore proven on the linked image, not on the object alone.

Do not add unused computations or false prototypes just to influence register
allocation. A successful scorer result does not prove the inferred signature
or storage owner. Preserve measured limitations until a supported replacement
passes the relevant retail gate.

## Compiler and assembler evidence

`ledger/split_fingerprint_rows.jsonl` records compiler address-formation evidence;
`ledger/maspsx_dependence.jsonl` records compatibility dependencies. The evaluator
distinguishes source-driven imitation (an L4 blocker) from dependence on a model
of the toolchain (an L5 blocker). The dependence record has no open row now.
These are not permissions to call all exact rows fully reconstructed.

Three compilers build the registered rows:

| Recipe | What it is | Evidence |
|---|---|---|
| `2.7.2-cdk` (nearly all game code) | The compiler of the PlayStation SDK 4.1, `cygnus-2.7.2-970404` | On 96 of 96 sampled units the free build writes the same text as Sony's own binary, at `-O1`, `-G0` and `-G8` |
| `2.7.2` (parts of the executable and some tools) | The compiler of the SDK 4.0 | Same text as Sony's own binary on 57 of 57 sampled units |
| `2.6.3` (mostly the memory card tool, development tools and minigames) | Best candidate, not verified | We hold no original binary of this version. The nearest one we hold, 2.6.0, fits 46 of the 48 functions that need 2.6.3 |

The samples tell the two verified compilers apart: exchanging them gives the
same text on only 8 of 96 and 6 of 57 units. An
[earlier case](evidence/fidelity_lost_compiler_case.md) for a later compiler
that nobody holds is closed: no registered row needs one. The
[small-data production transition](evidence/gp_partition_only/production_transition/README.md)
records the completed correction that superseded earlier pending plans.
Neither result proves that every remaining compatibility pass can be removed.

Genuine-assembler measurements require the contributor's own Psy-Q installation;
the current module proof uses the pinned version documented in
[TOOLCHAIN_PSYQ.md](TOOLCHAIN_PSYQ.md). Historical investigations of other
assembler versions are evidence, not additional setup requirements.

To work on a difference, first compile at the registered recipe and find out what differs: the choice or order of
instructions, a relocation target, the owner of data, or a place in the image. If the assembler is in question,
compare the compiler's output through both genuine ASPSX and the free one, each against the disc. Two assemblers
that agree do not show that either agrees with the game. One function that matches says nothing about the others
of its file.

This work needs the tools that `tools/setup.sh` installs, your own disc for every comparison with the game, and
the pinned assembler of [TOOLCHAIN_PSYQ.md](TOOLCHAIN_PSYQ.md) for the genuine comparison.

## Tail transfers and split audits

A jump to an address-named symbol does not automatically prove a separate
function. `ledger/split_audit.jsonl` records the reviewed boundary. Unresolved
or intra-function pseudo-call dependencies block L3. L4 requires no remaining
tail-jump scaffolding. A byte-verified real `jal` with no assembler rewrite may
be counted as a real call when its audit supports that conclusion.

For a proposed repair, state the source mechanism, compile at the evidenced
recipe, compare the affected object/retail bytes and run its window or image
gate. Recheck shared TU siblings and placements. Current residue fields and
status supply the counts; historical pilot yields are not current coverage.
