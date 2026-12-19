# ACCURACY 270

ACCURACY 270: uncompiled copies beside the measured total, resident casts classed, adds no C (2 files changed before the landing regenerates its accounting files; none added or deleted)

## At a glance

| measure | before | after |
|---|---:|---:|
| pointer casts | 4,011 | 4,011 |
| prototypes | 1,388 | 1,388 |
| record types | 809 | 810 |
| unions | 107 | 107 |
| data types | 1,255 | 1,255 |
| together | 7,570 | 7,571 |
| unclassed disc bytes | 197,385 | 197,385 |

Checks the account states: every image checked against the disc; link graph recaptured and valid; native lint: no new warning group against master; no goto, volatile, asm or union definition added.

---

- the physical census is the same at both ends, bytes with C 7,973,717, checked 42,696,530, declared 84,560, unclassed 197,385

## files

- 2 tool files (2 programs, 0 tests, 0 tests added)

## the remaining-work measure changed from v8 to v9 at master, with no change to the tree

- prototypes 1,390 -> 1,388, pointer casts 4,218 -> 4,011, data types 1,254 -> 1,255, together 7,778 -> 7,570 by the measure alone
- beside it, not summed: casts of uncompiled module copies equal to their compiled twins, beside the total 0 -> 75, routines installed by data and counted as prototyped (prefix observed 219 -> 221)
- the script census the new measure reads, tools/fixtures/script_returns/sites.tsv at master, holds 2,154 decoded call sites in 71 town blocks (47 scene event files and 7 scene images), 2 dungeon segments and 2 resident blocks
- casts in an uncompiled copy of an overlay module member whose text is its compiled twin's, or in a jump table whose entries all point into one compiled routine that switches, are reported beside the total and not in it, so the pointer cast total falls with no change to the code: the counted total plus the casts beside it is the lexical census
- the measure now parses the resident module partitions it could not read before, so their casts take the ordinary classes, and one data declaration it now sees used through a weak type counts as not yet typed
- casts the measure now reasons by a rule read against the code keep their place in the cast census, each in a named reason class with its old class on record: whole-word access to the four-byte item record, the store of a display-chain head into the sprite slot of the node its creator allocated, a register local the compiler keeps for two values where splitting or declaring the local was tried and changed the compiled unit, a ring-member view converted to the actor record at a call into the actor list, and an actor pointer passed with bit 29 set as a mark or cleared again
- a routine whose only script reads come from pinned images that resolve the operand to another routine counts as unread when its prototype is checked
- one credit the old measure gave a cast of a register local to a generic parameter type is withdrawn, since that is a parameter conversion and not a second kind

## remaining work, by the project's own measure of what is not done (a cast stays open until its source is typed)

- pointer casts 4,011 at both ends, prototypes 1,388 at both ends, record types 809 -> 810, unions 107 at both ends, data types 1,255 at both ends, together 7,570 -> 7,571
- beside it, not summed: untried BYTES sites 110 at both ends, casts on them 95 at both ends, routine slots 35 at both ends

## records by identity

- generated layouts 373 at both ends, unk_ member tokens 7,778 at both ends
- the code map now types 29 more of the 58 decoded menu cache units, so their records join the record census: 11 of them count as typed shared records and 1 as untyped, CachedElevatorDescription, a file pointer view with no object of its own
- one routine slot, motion_callback of the paged menu cache, changes class and stays open
- the pointer casts are unchanged
- all 58 decoded units type with no error (tools/codemap/typing_facts.py:213)

## declarations

- the declaration check finds no new disagreement
- no routine loses its last declaration
- local externs 1,132 at both ends
- names with several signatures 160 at both ends (1,194 at both ends sites)
- bare declarations 103 at both ends sites of 54 at both ends names
- disagreeing declaration sites 281 at both ends (names 104 at both ends)

## formals

- weak formals 712 at both ends
- 0 routines retyped (definition signature types changed, lexical)

## casts

- pointer casts 4,750 at both ends
- header-macro casts 6,945 at both ends
- fixed-width copies (an upper bound of pun carriers) 135 at both ends
- BYTES sites 627 at both ends
- integer casts of pointers (a lower bound) 784 at both ends
- header-macro casts by macro: NODE_HEADER 2,680 at both ends, NODE_BODY 3,116 at both ends, other header macros 1,149 at both ends
- node accessor uses (lexical) 4,272 at both ends
- casts to a byte or void * view (lexical, tree-wide) 1,606 at both ends

## sign views 762 at both ends

- two-sign 163 at both ends, other width 567 at both ends, named 16 at both ends, as-signedness 16 at both ends

## unions

- definitions 177 at both ends, 0 added
- signedness unions 9 at both ends
- union ledger rows retired 2,195 at both ends
- the union baseline file counts 184 at both ends

## growth

- no debt ceiling is exceeded
- native lint: no new warning group vs master

## what stays open

- the byte count is not closed: unclassed in 3 disc files (town 121,716, dungeon 75,527, main 142)
- held items 1,473 at both ends (0 added, 0 gone)
- parameter families no run has observed (hold rows of the never-run class, both spellings) 3 at both ends
- prototype-floor rows 112 at both ends
- the declaration check lists no stale void * declaration
- disagreeing declaration sites no floor row or hold covers 47 at both ends
- bare declarations of 54 at both ends names
- exit-check findings the work accepted itself, each with a reason, 0

## checks

- the link graph is recaptured and valid
- every image is checked against the disc
- make decoded-images passes
- no goto, volatile, asm or union definition added (volatile sites 47 at both ends, goto 223 at both ends, m2c macros 60 at both ends)

## About this file

The sections above are the landing's full account, laid out from the one line of text every guard of the landing checked (each "## heading" is the text before its first colon, each list item one part between semicolons, each rule a part without a heading); "At a glance" repeats numbers stated below. The file counts leave out the docs/landings/ account files.
