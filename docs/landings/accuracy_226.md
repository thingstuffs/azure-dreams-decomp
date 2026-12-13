# ACCURACY 226

ACCURACY 226: disc byte census counts only independently supported bytes, adds no C (5 files changed before the landing regenerates its accounting files; none added or deleted)

## At a glance

| measure | before | after |
|---|---:|---:|
| pointer casts | 6,465 | 6,465 |
| prototypes | 2,262 | 2,262 |
| record types | 1,544 | 1,544 |
| unions | 212 | 212 |
| data types | 2,208 | 2,208 |
| together | 12,691 | 12,691 |
| unclassed disc bytes | 314,246 | 197,385 |

Checks the account states: every image checked against the disc; link graph recaptured and valid; native lint: no new warning group against master; no goto, volatile, asm or union definition added.

## the physical census

- bytes with C 7,973,717 at both ends, checked 42,579,669 -> 42,696,530, declared 84,560 at both ends, unclassed 314,246 -> 197,385
- classes that move: ability label ending 0 -> 2, card background packets 0 -> 40, card dialog layout 0 -> 208, card file parameters 0 -> 70, card header template 0 -> 269, card panel indices 0 -> 65, card slot labels 0 -> 132, copy of checked sector 0 -> 1,822, directory remainders 0 -> 21, draft symbol table 0 -> 6,042, empty floor spawn record 0 -> 65, exit home cache read 0 -> 279, familiar spell module read 0 -> 23,786, game state image 0 -> 5,055, home side room read 0 -> 286, image list sprite frames 0 -> 7,190, image page alignment 0 -> 238, indexed scene files 0 -> 100, linked card entry 0 -> 4, linked spell sprites 0 -> 689, matched palette pack 0 -> 4,690, monster factory slot read 0 -> 786, moved script section 0 -> 49, numbered scene programs 0 -> 20, object set cache payload 0 -> 5,671, paired card cursors 0 -> 112, paired page palette 0 -> 128, palette upload list 0 -> 9,823, polygon type records 0 -> 1,459, relative script sector 0 -> 1,394, relinked dispatch words 0 -> 16, relinked factory data 0 -> 2,044, room script map change 0 -> 1,829, same offset copy 0 -> 1,783, scene reporter copy 0 -> 36, sequence alignment 0 -> 3, single image directory 0 -> 50, status portrait payload 0 -> 31,452, town hut scene read 0 -> 4,353, town state template 0 -> 4,800

## files

- 1 ledger and evidence tables
- 2 descriptions of the census classes
- 2 tool files (1 programs, 1 tests, 0 tests added)

## remaining work, by the project's own measure of what is not done (a cast stays open until its source is typed)

- pointer casts 6,465 at both ends, prototypes 2,262 at both ends, record types 1,544 at both ends, unions 212 at both ends, data types 2,208 at both ends, together 12,691 at both ends
- beside it, not summed: untried BYTES sites 97 at both ends, casts on them 95 at both ends, routine slots 46 at both ends

## records by identity

- generated layouts 802 at both ends, unk_ member tokens 10,645 at both ends

## declarations

- the declaration check finds no new disagreement
- no routine loses its last declaration
- local externs 2,345 at both ends
- names with several signatures 239 at both ends (1,570 at both ends sites)
- bare declarations 138 at both ends sites of 73 at both ends names
- disagreeing declaration sites 370 at both ends (names 146 at both ends)

## formals

- weak formals 1,015 at both ends
- 0 routines retyped (definition signature types changed, lexical)

## casts

- pointer casts 6,845 at both ends
- header-macro casts 6,545 at both ends
- fixed-width copies (an upper bound of pun carriers) 117 at both ends
- BYTES sites 658 at both ends
- integer casts of pointers (a lower bound) 930 at both ends
- header-macro casts by macro: NODE_HEADER 2,622 at both ends, NODE_BODY 3,046 at both ends, other header macros 877 at both ends
- node accessor uses (lexical) 4,189 at both ends
- casts to a byte or void * view (lexical, tree-wide) 2,411 at both ends

## sign views 969 at both ends

- two-sign 337 at both ends, other width 569 at both ends, named 44 at both ends, as-signedness 19 at both ends

## unions

- definitions 222 at both ends, 0 added
- signedness unions 14 at both ends
- union ledger rows retired 2,150 at both ends
- the union baseline file counts 267 at both ends

## growth

- no debt ceiling is exceeded
- native lint: no new warning group vs master

## what stays open

- the byte count is not closed: unclassed in 3 disc files (town 121,716, dungeon 75,527, main 142)
- held items 2,042 at both ends (0 added, 0 gone)
- parameter families no run has observed (hold rows of the never-run class, both spellings) 43 at both ends
- prototype-floor rows 141 at both ends
- the declaration check lists no stale void * declaration
- disagreeing declaration sites no floor row or hold covers 65 at both ends
- bare declarations of 73 at both ends names
- exit-check findings the work accepted itself, each with a reason, 0
- disc byte census figures: newly supported 116,861 bytes (checked classes 42,579,669 -> 42,696,530), of which 84,037 are opaque checked reads
- structural evidence only 194,410 bytes (not counted as checked)
- unclassed 314,246 -> 197,385 bytes. The census table and README row are the census tool's own output, and its check passes on this tree (README.md:28, docs/evidence/physical_coverage.md:351)

## checks

- the link graph is recaptured and valid
- every image is checked against the disc
- make decoded-images passes
- no goto, volatile, asm or union definition added (volatile sites 48 at both ends, goto 223 at both ends, m2c macros 238 at both ends)

## About this file

The sections above are the landing's full account, laid out from the one line of text every guard of the landing checked (each "## heading" is the text before its first colon, each list item one part between semicolons, each rule a part without a heading); "At a glance" repeats numbers stated below. The file counts leave out the docs/landings/ account files.
