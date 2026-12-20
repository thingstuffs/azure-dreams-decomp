# ACCURACY 278

ACCURACY 278: homing and runtime query tools, build plan follows deleted files, adds no C (15 files changed before the landing regenerates its accounting files; 12 other files added, none deleted)

## At a glance

| measure | before | after |
|---|---:|---:|
| pointer casts | 3,844 | 3,844 |
| prototypes | 1,264 | 1,264 |
| record types | 732 | 732 |
| unions | 26 | 26 |
| data types | 1,172 | 1,172 |
| together | 7,038 | 7,038 |
| unclassed disc bytes | 197,385 | 197,385 |

Checks the account states: every image checked against the disc; link graph recaptured and valid; native lint: no new warning group against master; no goto, volatile, asm or union definition added.

---

- the physical census is the same at both ends, bytes with C 7,973,717, checked 42,696,530, declared 84,560, unclassed 197,385

## files

- 1 descriptions of the census classes
- 1 build file whose only change adds a stamp prerequisite that a tracked tool keeps, with its rule and touch lines
- 13 tool files (7 programs, 6 tests, 6 tests added)

## the remaining-work measure changed from v9 to v10 at master, with no change to the tree

- prototypes 1,273 -> 1,264, pointer casts 3,877 -> 3,844, together 7,080 -> 7,038 by the measure alone
- beside it, not summed: counted as typed with a recorded reason, each on a list for the owner to check (byte trial upheld 0 -> 14, holders kept generic under ruling 36 0 -> 28)
- the script census the new measure reads, tools/fixtures/script_returns/sites.tsv at master, holds 2,154 decoded call sites in 71 town blocks (47 scene event files and 7 scene images), 2 dungeon segments and 2 resident blocks
- a pointer cast or prototype whose holder the owner ruled stays generic, since that one slot is given two unrelated kinds and no record leads every kind, counts as typed with that reason, each site on a list for the owner to check
- a byte trial upheld on a statement that carries no BYTES tag counts the casts in that statement as typed with the trial as the reason, and those casts stay in the pointer cast census
- a data declaration that one unit keeps of its own, registered in ledger/sized_declarations.tsv with an upheld byte trial for that unit, counts as typed with that reason only when a differing declaration is its one open reason, and no register row meets that at master
- routines the old measure counted as installed by data, which the disc reaches by a direct call under another name, are judged by the ordinary prototype rules with that caller, which moves no count
- casts of a record member's address to another width are classed by the width of the access apart from data declaration problems, which moves no count

## remaining work, by the project's own measure of what is not done (a cast stays open until its source is typed)

- pointer casts 3,844 at both ends, prototypes 1,264 at both ends, record types 732 at both ends, unions 26 at both ends, data types 1,172 at both ends, together 7,038 at both ends
- beside it, not summed: untried BYTES sites 60 at both ends, casts on them 51 at both ends, routine slots 33 at both ends

## records by identity

- generated layouts 335 at both ends, unk_ member tokens 7,566 at both ends

## declarations

- the declaration check finds no new disagreement
- no routine loses its last declaration
- local externs 1,037 at both ends
- names with several signatures 155 at both ends (1,182 at both ends sites)
- bare declarations 103 at both ends sites of 54 at both ends names
- disagreeing declaration sites 277 at both ends (names 100 at both ends)

## formals

- weak formals 658 at both ends
- 0 routines retyped (definition signature types changed, lexical)

## casts

- pointer casts 4,620 at both ends
- header-macro casts 6,956 at both ends
- fixed-width copies (an upper bound of pun carriers) 135 at both ends
- BYTES sites 611 at both ends
- integer casts of pointers (a lower bound) 760 at both ends
- header-macro casts by macro: NODE_HEADER 2,687 at both ends, NODE_BODY 3,116 at both ends, other header macros 1,153 at both ends
- node accessor uses (lexical) 4,278 at both ends
- casts to a byte or void * view (lexical, tree-wide) 1,534 at both ends

## sign views 721 at both ends

- two-sign 126 at both ends, other width 564 at both ends, named 15 at both ends, as-signedness 16 at both ends

## unions

- definitions 137 at both ends, 0 added
- signedness unions 4 at both ends
- union ledger rows retired 2,235 at both ends
- the union baseline file counts 144 at both ends

## growth

- no debt ceiling is exceeded
- native lint: no new warning group vs master

## what stays open

- the byte count is not closed: unclassed in 3 disc files (town 121,716, dungeon 75,527, main 142)
- held items 1,880 -> 1,879 (0 added, 1 gone)
- held items gone by kind: 1 shared record
- parameter families no run has observed (hold rows of the never-run class, both spellings) 20 at both ends
- prototype-floor rows 111 at both ends
- the declaration check lists no stale void * declaration
- disagreeing declaration sites no floor row or hold covers 44 at both ends
- bare declarations of 54 at both ends names
- exit-check findings the work accepted itself, each with a reason, 0

## checks

- the link graph is recaptured and valid
- every image is checked against the disc
- make decoded-images passes
- no goto, volatile, asm or union definition added (volatile sites 47 at both ends, goto 223 at both ends, m2c macros 55 at both ends)

## About this file

The sections above are the landing's full account, laid out from the one line of text every guard of the landing checked (each "## heading" is the text before its first colon, each list item one part between semicolons, each rule a part without a heading); "At a glance" repeats numbers stated below. The file counts leave out the docs/landings/ account files.
