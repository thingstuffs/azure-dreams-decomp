# ACCURACY 233

ACCURACY 233: docs refresh and the remaining-work measure change, adds no C (16 files changed before the landing regenerates its accounting files; none added or deleted)

## At a glance

| measure | before | after |
|---|---:|---:|
| pointer casts | 5,071 | 5,071 |
| prototypes | 1,684 | 1,684 |
| record types | 1,080 | 1,080 |
| unions | 114 | 114 |
| data types | 2,161 | 2,161 |
| together | 10,110 | 10,110 |
| unclassed disc bytes | 197,385 | 197,385 |

Checks the account states: every image checked against the disc; link graph recaptured and valid; native lint: no new warning group against master; no goto, volatile, asm or union definition added.

---

- the physical census is the same at both ends, bytes with C 7,973,717, checked 42,696,530, declared 84,560, unclassed 197,385

## files

- 16 project documentation pages

## the remaining-work measure changed from v6 to v7.1 at master, with no change to the tree

- prototypes 2,068 -> 1,684, pointer casts 5,140 -> 5,071, data types 2,159 -> 2,161, together 10,561 -> 10,110 by the measure alone
- beside it, not summed: routines installed by data and counted as prototyped (observed 31 -> 33, family 261 -> 290, prefix observed 24 -> 217, prefix family 65 -> 146)
- the script census the new measure reads, tools/fixtures/script_returns/sites.tsv at master, holds 2,154 decoded call sites in 71 town blocks (47 scene event files and 7 scene images), 2 dungeon segments and 2 resident blocks
- callback handlers installed only by data are accepted at the generic body position under ruling 36 (a holder given unrelated record kinds stays generic), not by observation: the handler's own declaration names its body record, and nothing checks that record against the routine that creates the object
- script calls in the dungeon boss segments are matched to an inferred image, the one that holds the most of their call targets, because no loader record names it: some routines the measure now counts as prototyped rest only on call sites in those segments
- pointer casts from an actor record to the player record count as typed where the cast line names a player global, or a local loaded only from one, under decision 73
- the script census covers decoded blocks only, not every script: a routine's result counts as unused when every decoded call site overwrites it before anything else happens, so a read in a block that is not decoded would not show
- a return, a call to another script, a choice table, a jump out of the block or the end of a message counts as a possible read of a result

## remaining work, by the project's own measure of what is not done (a cast stays open until its source is typed)

- pointer casts 5,071 at both ends, prototypes 1,684 at both ends, record types 1,080 at both ends, unions 114 at both ends, data types 2,161 at both ends, together 10,110 at both ends
- beside it, not summed: untried BYTES sites 109 at both ends, casts on them 95 at both ends, routine slots 34 at both ends

## records by identity

- generated layouts 473 at both ends, unk_ member tokens 8,373 at both ends

## declarations

- the declaration check finds no new disagreement
- no routine loses its last declaration
- local externs 1,940 at both ends
- names with several signatures 185 at both ends (1,362 at both ends sites)
- bare declarations 121 at both ends sites of 64 at both ends names
- disagreeing declaration sites 318 at both ends (names 118 at both ends)

## formals

- weak formals 854 at both ends
- 0 routines retyped (definition signature types changed, lexical)

## casts

- pointer casts 5,502 at both ends
- header-macro casts 6,670 at both ends
- fixed-width copies (an upper bound of pun carriers) 130 at both ends
- BYTES sites 634 at both ends
- integer casts of pointers (a lower bound) 860 at both ends
- header-macro casts by macro: NODE_HEADER 2,664 at both ends, NODE_BODY 3,108 at both ends, other header macros 898 at both ends
- node accessor uses (lexical) 4,252 at both ends
- casts to a byte or void * view (lexical, tree-wide) 1,853 at both ends

## sign views 764 at both ends

- two-sign 163 at both ends, other width 566 at both ends, named 17 at both ends, as-signedness 18 at both ends

## unions

- definitions 183 at both ends, 0 added
- signedness unions 10 at both ends
- union ledger rows retired 2,189 at both ends
- the union baseline file counts 184 at both ends

## growth

- no debt ceiling is exceeded
- native lint: no new warning group vs master

## what stays open

- the byte count is not closed: unclassed in 3 disc files (town 121,716, dungeon 75,527, main 142)
- held items 1,465 at both ends (0 added, 0 gone)
- parameter families no run has observed (hold rows of the never-run class, both spellings) 12 at both ends
- prototype-floor rows 120 at both ends
- the declaration check lists no stale void * declaration
- disagreeing declaration sites no floor row or hold covers 54 at both ends
- bare declarations of 64 at both ends names
- exit-check findings the work accepted itself, each with a reason, 0

## checks

- the link graph is recaptured and valid
- every image is checked against the disc
- make decoded-images passes
- no goto, volatile, asm or union definition added (volatile sites 48 at both ends, goto 223 at both ends, m2c macros 217 at both ends)

## About this file

The sections above are the landing's full account, laid out from the one line of text every guard of the landing checked (each "## heading" is the text before its first colon, each list item one part between semicolons, each rule a part without a heading); "At a glance" repeats numbers stated below. The file counts leave out the docs/landings/ account files.
