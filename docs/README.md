# Documentation

| You want to | Read |
|---|---|
| Know what the project is | [README](../README.md) |
| Build it and compare it with your disc | [Build](BUILD.md) |
| Find your way in the tree | [Layout](LAYOUT.md) |
| Make a first change | [One change from start to finish](WORKED_EXAMPLE.md), then [contributing](../CONTRIBUTING.md) |
| Look up a word | [Glossary](GLOSSARY.md) |
| Find something to do | [Open work](OPEN_ITEMS.md) |

## The game

| You want to | Read |
|---|---|
| Read the code by feature | [Reader guides](guide/README.md) |
| Know how the game works | [Game mechanics](guide/mechanics/README.md) |
| Read or edit a save file | [Save data](guide/save-data.md) |
| Know what is on the disc but never used | [Unused content](guide/unused-content.md) |
| Know what is strange in the game | [Oddities](guide/oddities.md) |
| Look up a bug of the game | [Known bugs](BUGS.md), with credit to the adrando guide |

## Names, types and proof

| You want to | Read |
|---|---|
| Know what a match proves | [Proof and quality levels](PLAN.md), then [fidelity](FIDELITY.md) |
| Improve a name | [Naming evidence](EVIDENCE.md) |
| Improve a type | [Shared types](TYPE_CONSOLIDATION.md), [unions](union_policy.md), [typing tools](../tools/typing/README.md) |
| See how readable the source is | [Readability score](READABILITY.md) |
| Run the checks before you hand in | [Preflight](PREFLIGHT.md), [lint](../tools/lint/README.md) |
| See what a landing changed | [Landing accounts](landings/) |
| Look up a ruling | [Decisions](DECISIONS.md) |

## For maintainers

| Subject | Read |
|---|---|
| The build: what configure keeps, caches, landing | [Build internals](maintainer/BUILD_INTERNALS.md), [object cache](OBJECT_CACHE.md) |
| Which compiled piece stands where | [Link lists and byte maps](LINK_LISTS.md), [link graph](../tools/link/README.md) |
| Files that hold several rows | [Modules, partitions and placements](MODULES.md) |
| Why the monster banks repeat the same routines | [Common text of the monster banks](MONSTER_BANKS.md) |
| Every byte of the five game files | [Disc census](evidence/physical_coverage.md), [ownership check](CLOSURE.md), [census tools](../tools/census/README.md) |
| The compressed menu program | [Decoded images](DECODED_IMAGES.md) |
| Sony's assembler | [Psy-Q](TOOLCHAIN_PSYQ.md) |
| Prototypes and headers | [Prototype register](../tools/proto/README.md), [header tools](../tools/headers/README.md), [cast routes](../tools/typing/cast_routes/README.md) |
| Calls from scripts | [The script call table](../tools/fixtures/script_returns/README.md) |

[evidence/](evidence/) holds the dated research behind names and decisions, and `history/` the notes of finished
work. Both describe the tree of their day: paths, totals and tools in them can be gone.
