# ACCURACY 235

ACCURACY 235: tool fixes for K&R visibility, name scopes, ledger refresh, census, adds no C (35 files changed before the landing regenerates its accounting files; 3 other files added, none deleted)

## At a glance

| measure | before | after |
|---|---:|---:|
| pointer casts | 4,990 | 4,990 |
| prototypes | 1,684 | 1,684 |
| record types | 1,079 | 1,079 |
| unions | 114 | 114 |
| data types | 2,161 | 2,161 |
| together | 10,028 | 10,028 |
| unclassed disc bytes | 197,385 | 197,385 |

Checks the account states: every image checked against the disc; link graph recaptured and valid; native lint: no new warning group against master; no goto, volatile, asm or union definition added.

---

- the physical census is the same at both ends, bytes with C 7,973,717, checked 42,696,530, declared 84,560, unclassed 197,385

## files

- 9 ledger and evidence tables
- 1 build file with only comment lines changed
- 25 tool files (16 programs, 9 tests, 2 tests added)

## remaining work, by the project's own measure of what is not done (a cast stays open until its source is typed)

- pointer casts 4,990 at both ends, prototypes 1,684 at both ends, record types 1,079 at both ends, unions 114 at both ends, data types 2,161 at both ends, together 10,028 at both ends
- beside it, not summed: untried BYTES sites 109 at both ends, casts on them 95 at both ends, routine slots 34 at both ends

## records by identity

- generated layouts 471 at both ends, unk_ member tokens 8,370 at both ends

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

- pointer casts 5,421 at both ends
- header-macro casts 6,670 at both ends
- fixed-width copies (an upper bound of pun carriers) 130 at both ends
- BYTES sites 634 at both ends
- integer casts of pointers (a lower bound) 860 at both ends
- header-macro casts by macro: NODE_HEADER 2,664 at both ends, NODE_BODY 3,108 at both ends, other header macros 898 at both ends
- node accessor uses (lexical) 4,252 at both ends
- casts to a byte or void * view (lexical, tree-wide) 1,836 at both ends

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
- held items 1,463 -> 1,461 (0 added, 2 gone)
- held items gone by kind: 2 other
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
- no goto, volatile, asm or union definition added (volatile sites 47 at both ends, goto 223 at both ends, m2c macros 217 at both ends)

## About this file

The sections above are the landing's full account, laid out from the one line of text every guard of the landing checked (each "## heading" is the text before its first colon, each list item one part between semicolons, each rule a part without a heading); "At a glance" repeats numbers stated below. The file counts leave out the docs/landings/ account files.
