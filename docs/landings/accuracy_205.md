# ACCURACY 205

ACCURACY 205: record and typing work in the dungeon folders, adds no C (322 files changed before the landing regenerates its accounting files; one record header added, none deleted)

## At a glance

| measure | before | after |
|---|---:|---:|
| pointer casts | 9,508 | 9,120 |
| prototypes | 2,590 | 2,512 |
| record types | 2,641 | 2,490 |
| unions | 258 | 257 |
| data types | 2,577 | 2,575 |
| together | 17,574 | 16,954 |
| unclassed disc bytes | 356,789 | 356,789 |

Checks the account states: every image checked against the disc; link graph recaptured and valid; native lint: no new warning group against master; no goto, volatile, asm or union definition added.

---

- the physical census is the same at both ends, bytes with C 7,973,717, checked 42,537,126, declared 84,560, unclassed 356,789

## outside the dungeon folders, 26 files

- declarations following their dungeon definitions in 19 module headers, the jump-table header and three town sources
- four module headers include the grow-then-shrink effect record's new header in place of their copies
- two module headers lose generated records nothing used
- the shared projectile views lose their records to the effect folder's headers and type one member

## remaining work, by the project's own measure of what is not done (a cast stays open until its source is typed)

- pointer casts 9,508 -> 9,120, prototypes 2,590 -> 2,512, record types 2,641 -> 2,490, unions 258 -> 257, data types 2,577 -> 2,575, together 17,574 -> 16,954
- beside it, not summed: untried BYTES sites 637 and their casts 579 at both ends, routine slots 118 -> 111

## bare declarations

- 58 take their definitions' prototypes (sites 218 -> 160, none added)

## records by identity

- 161 replaced (166 definitions: 96 on evidence of the object, 70 static only, none on shape alone), 32 redefined in place
- 28 new, each defined once
- generated layouts 1,989 -> 1,875, unk_ member tokens 15,225 -> 14,402
- 90 of the 166 identity rows cite evidence rows written in older trees

## record members

- three records' leading members folded into an embedded header record, three extended past their end, others named or retyped

## declarations

- no routine loses its last declaration and the declaration check finds no new disagreement
- local externs 2,710 -> 2,701
- names with several signatures 325 -> 302 (1,974 -> 1,827 sites)
- stale void * declarations: 189's five, 199's two, 200's seven, 201's 24, 202's one and 204's one remain, 197's one gone, 203's 32 -> 31, two older listed, two added
- rechecks by name list five more, each on a later list

## formals

- weak formals 1,505 -> 1,380
- 155 routines retyped, 45 never run in either capture

## casts

- pointer casts 9,894 -> 9,506: of the casts on changed lines (lexical) 246 removed where a source was typed
- 179 casts to a byte or void * view, 56 into receivers that stay untyped
- 40 into accessors (an upper bound), two added at calls of retyped formals: movement, not removal
- 73 other conversions spelled
- two more enter the count outside the split (two in accessor arguments)
- header-macro casts rise 6,145 -> 6,209 (node accessor uses: movement)
- fixed-width copies (an upper bound of pun carriers) 106 and BYTES sites 680 at both ends

## sign views fall 1,123 -> 1,115 (two-sign 484 -> 477)

- five fewer in two src/dungeon/effect/motion routines that now read a new record in place of a generated view (still defined)
- two fewer in a src/dungeon/effect/particle routine whose records the record table replaces (one read now through a word cast)
- one fewer in a src/dungeon/player/position routine whose generated view the record table replaces

## unions

- definitions 268 -> 267, none added

## growth

- 15 debt ceilings are exceeded, by reason: spelled void * conversions 4
- void * into retyped locals 1 (one of them with the actor record's 8.8 turn halfword read as one halfword, the idiom master already uses in that file)
- void * values into node records 2
- another prototype now visible at calls 5
- implicit conversions spelled 2
- a typed formal passed on 1
- other report-only rises: duplicate #include lines 282 -> 284 (45 -> 45 files)
- native lint: no new warning group vs master

## what stays open

- the byte count is not closed: unclassed in three disc files (town 201,030, dungeon 154,717, main 1,042), no reader of the image lists traced
- ACCURACY 204's open list stands but for: gone: the union baseline file is stale, a file-local view holding a page base
- changed: 39 casts, twelve integer casts kept at allocator calls
- call arguments converted without a cast 245 -> 243 in the eight earlier scopes (two with the operand respelled), 49 -> 14 in this landing's: nine rows keyed new, none held: five keep master's own conversion of the same argument into the retyped formal (standing at both ends; two accepted with the typing), four convert from void * where the typed prototype is now visible (one accepted with the typing, three open)
- one more retarget of master's conversion outside these scopes: the item entry passed to the item reveal text writer (accepted)
- parameter families no run has observed 34 -> 31
- integer-to-pointer casts 53 -> 52 (the integer position cast back gone)
- bare declarations of 105 -> 91 names (47 held)
- disagreeing declaration sites uncovered 184 -> 143
- five declarations of two routines lagging formals ACCURACY 195 typed
- added: the attached effect body's channel_flags name (its one creator stores none of the bits it names)
- the tile actor search's void * return (the object it finds is an actor record)
- the player height step's first formal and its one caller's (both the actor record where the player record is meant)
- the turn routine's sprite_or_root local (two objects in one local)
- four casts without a recorded reason: the tile classifier's turn fraction halfword, the status retire byte, the text editor's byte view, the spawn loader's callback word
- the link graph is recaptured and valid
- every image is checked against the disc
- make decoded-images passes
- no goto, volatile, asm or union definition added (volatile sites 48, goto 223 and m2c macros 257 at both ends)

## About this file

The sections above are the landing's full account, laid out from the one line of text every guard of the landing checked (each "## heading" is the text before its first colon, each list item one part between semicolons, each rule a part without a heading); "At a glance" repeats numbers stated below. The file counts leave out the docs/landings/ account files.
