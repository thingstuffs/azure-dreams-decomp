# ACCURACY 263

ACCURACY 263: exact file moves checked by one helper in the landing tools, adds no C (12 files changed before the landing regenerates its accounting files; 2 other files added, none deleted)

## At a glance

| measure | before | after |
|---|---:|---:|
| pointer casts | 4,393 | 4,393 |
| prototypes | 1,475 | 1,475 |
| record types | 813 | 813 |
| unions | 107 | 107 |
| data types | 1,420 | 1,420 |
| together | 8,208 | 8,208 |
| unclassed disc bytes | 197,385 | 197,385 |

Checks the account states: every image checked against the disc; link graph recaptured and valid; native lint: no new warning group against master; no goto, volatile, asm or union definition added.

---

- the physical census is the same at both ends, bytes with C 7,973,717, checked 42,696,530, declared 84,560, unclassed 197,385

## files

- 12 tool files (6 programs, 6 tests, 1 tests added)

## remaining work, by the project's own measure of what is not done (a cast stays open until its source is typed)

- pointer casts 4,393 at both ends, prototypes 1,475 at both ends, record types 813 at both ends, unions 107 at both ends, data types 1,420 at both ends, together 8,208 at both ends
- beside it, not summed: untried BYTES sites 110 at both ends, casts on them 95 at both ends, routine slots 34 at both ends

## records by identity

- generated layouts 377 at both ends, unk_ member tokens 7,781 at both ends

## declarations

- the declaration check finds no new disagreement
- no routine loses its last declaration
- local externs 1,187 at both ends
- names with several signatures 161 at both ends (1,208 at both ends sites)
- bare declarations 104 at both ends sites of 55 at both ends names
- disagreeing declaration sites 285 at both ends (names 104 at both ends)

## formals

- weak formals 719 at both ends
- 0 routines retyped (definition signature types changed, lexical)

## casts

- pointer casts 4,920 at both ends
- header-macro casts 6,920 at both ends
- fixed-width copies (an upper bound of pun carriers) 135 at both ends
- BYTES sites 627 at both ends
- integer casts of pointers (a lower bound) 798 at both ends
- header-macro casts by macro: NODE_HEADER 2,676 at both ends, NODE_BODY 3,110 at both ends, other header macros 1,134 at both ends
- node accessor uses (lexical) 4,265 at both ends
- casts to a byte or void * view (lexical, tree-wide) 1,679 at both ends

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
- held items 1,457 at both ends (0 added, 0 gone)
- parameter families no run has observed (hold rows of the never-run class, both spellings) 3 at both ends
- prototype-floor rows 112 at both ends
- the declaration check lists no stale void * declaration
- disagreeing declaration sites no floor row or hold covers 47 at both ends
- bare declarations of 55 at both ends names
- exit-check findings the work accepted itself, each with a reason, 0

## checks

- the link graph is recaptured and valid
- every image is checked against the disc
- make decoded-images passes
- no goto, volatile, asm or union definition added (volatile sites 47 at both ends, goto 223 at both ends, m2c macros 74 at both ends)

## About this file

The sections above are the landing's full account, laid out from the one line of text every guard of the landing checked (each "## heading" is the text before its first colon, each list item one part between semicolons, each rule a part without a heading); "At a glance" repeats numbers stated below. The file counts leave out the docs/landings/ account files.
