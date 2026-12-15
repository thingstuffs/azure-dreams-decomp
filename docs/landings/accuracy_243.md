# ACCURACY 243

ACCURACY 243: the remaining-work measure change and typedef casts in the debt census, adds no C (2 files changed before the landing regenerates its accounting files; none added or deleted)

## At a glance

| measure | before | after |
|---|---:|---:|
| pointer casts | 4,633 | 4,633 |
| prototypes | 1,616 | 1,616 |
| record types | 1,013 | 1,013 |
| unions | 113 | 113 |
| data types | 2,157 | 2,157 |
| together | 9,532 | 9,532 |
| unclassed disc bytes | 197,385 | 197,385 |

Checks the account states: every image checked against the disc; link graph recaptured and valid; native lint: no new warning group against master; no goto, volatile, asm or union definition added.

---

- the physical census is the same at both ends, bytes with C 7,973,717, checked 42,696,530, declared 84,560, unclassed 197,385

## files

- 2 tool files (1 programs, 1 tests, 0 tests added)

## the remaining-work measure changed from v7.1 to v8 at master, with no change to the tree

- prototypes 1,658 -> 1,616, pointer casts 4,677 -> 4,633, record types 1,050 -> 1,013, together 9,655 -> 9,532 by the measure alone
- beside it, not summed: routine slots 34 -> 35, routines installed by data and counted as prototyped (observed 33 -> 35, family 290 -> 304, prefix observed 217 -> 219, prefix family 152 -> 177)
- the script census the new measure reads, tools/fixtures/script_returns/sites.tsv at master, holds 2,154 decoded call sites in 71 town blocks (47 scene event files and 7 scene images), 2 dungeon segments and 2 resident blocks
- a cast spelled through a pointer typedef name, of a routine or of an object, now counts as the pointer cast it spells, so the gated pointer cast total rises with no change to the code: a cast respelled through a typedef had left the count, and every such cast enters it as not yet typed
- casts the measure now reasons by rule keep their place in the cast census, each in a named reason class with its old class on record: a cast in a preprocessor arm the console build never compiles when the same cast in the compiled arm is typed, a cast that sets, clears or keeps the tag bit of a node's update callback word or of the dungeon's pending display owner, an actor cast to the player record right after the actor is tested equal to the player global under decision 73, and a cast away from the declared type of a register local the compiler keeps for two values, where splitting the local was tried and changed the compiled unit
- prototypes the measure now reasons by rule move into the ordinary typed classes: a slot whose dispatcher was retyped takes the live dispatcher's argument types where every call passes a typed value, so this credits dispatcher typing already in the tree, and a null pointer neither types nor untypes a position
- a callback formal used only to reach its node header counts as an opaque handle when the routines that create its object were read and name no body record and no caller passes a typed record, and a formal the routine never reads counts as reasoned when the routine is only called directly and always with zero there
- record types fall because a union definition with a live union entry is counted by the unions clause alone: a change of the denominator, not progress
- one routine slot is added for the dungeon's pending display owner, a member that holds a node pointer with a tag in its top bit, and some prototypes count as not yet typed because a typedef-spelled cast stores them into a slot of another type: debt the old count did not show, not new debt

## remaining work, by the project's own measure of what is not done (a cast stays open until its source is typed)

- pointer casts 4,633 at both ends, prototypes 1,616 at both ends, record types 1,013 at both ends, unions 113 at both ends, data types 2,157 at both ends, together 9,532 at both ends
- beside it, not summed: untried BYTES sites 108 at both ends, casts on them 93 at both ends, routine slots 35 at both ends

## records by identity

- generated layouts 451 at both ends, unk_ member tokens 8,244 at both ends

## declarations

- the declaration check finds no new disagreement
- no routine loses its last declaration
- local externs 1,914 at both ends
- names with several signatures 181 at both ends (1,308 at both ends sites)
- bare declarations 106 at both ends sites of 57 at both ends names
- disagreeing declaration sites 294 at both ends (names 112 at both ends)

## formals

- weak formals 824 at both ends
- 0 routines retyped (definition signature types changed, lexical)

## casts

- pointer casts 5,108 -> 5,165
- header-macro casts 6,907 at both ends
- fixed-width copies (an upper bound of pun carriers) 130 at both ends
- BYTES sites 632 at both ends
- integer casts of pointers (a lower bound) 819 at both ends
- header-macro casts by macro: NODE_HEADER 2,666 at both ends, NODE_BODY 3,108 at both ends, other header macros 1,133 at both ends
- node accessor uses (lexical) 4,255 at both ends
- casts to a byte or void * view (lexical, tree-wide) 1,803 at both ends

## sign views 763 at both ends

- two-sign 163 at both ends, other width 566 at both ends, named 17 at both ends, as-signedness 17 at both ends

## unions

- definitions 182 at both ends, 0 added
- signedness unions 10 at both ends
- union ledger rows retired 2,190 at both ends
- the union baseline file counts 184 at both ends

## growth

- 92 debt ceilings are exceeded, each by an accepted row, by reason: casts spelled through a pointer typedef, now counted by the census (no code change) 92
- tree-wide: pointer casts 5,108 -> 5,165
- native lint: no new warning group vs master

## what stays open

- the byte count is not closed: unclassed in 3 disc files (town 121,716, dungeon 75,527, main 142)
- held items 1,433 at both ends (0 added, 0 gone)
- parameter families no run has observed (hold rows of the never-run class, both spellings) 4 at both ends
- prototype-floor rows 113 at both ends
- the declaration check lists no stale void * declaration
- disagreeing declaration sites no floor row or hold covers 54 at both ends
- bare declarations of 57 at both ends names
- exit-check findings the work accepted itself, each with a reason, 0

## checks

- the link graph is recaptured and valid
- every image is checked against the disc
- make decoded-images passes
- no goto, volatile, asm or union definition added (volatile sites 47 at both ends, goto 223 at both ends, m2c macros 217 at both ends)

## About this file

The sections above are the landing's full account, laid out from the one line of text every guard of the landing checked (each "## heading" is the text before its first colon, each list item one part between semicolons, each rule a part without a heading); "At a glance" repeats numbers stated below. The file counts leave out the docs/landings/ account files.
