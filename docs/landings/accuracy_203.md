# ACCURACY 203

ACCURACY 203: record and typing work in the monster folders, adds no C (240 files changed before the landing regenerates its accounting files; four record headers added, none deleted)

## At a glance

| measure | before | after |
|---|---:|---:|
| pointer casts | 10,050 | 9,590 |
| prototypes | 2,680 | 2,625 |
| record types | 2,768 | 2,694 |
| unions | 274 | 263 |
| data types | 2,598 | 2,583 |
| together | 18,370 | 17,755 |
| unclassed disc bytes | 356,789 | 356,789 |

Checks the account states: every image checked against the disc; link graph recaptured and valid; native lint: no new warning group against master; no goto, volatile, asm or union definition added.

---

- the physical census is the same at both ends, bytes with C 7,973,717, checked 42,537,126, declared 84,560, unclassed 356,789

## remaining work, by the project's own measure of what is not done (a cast stays open until its source is typed)

- pointer casts 10,050 -> 9,590, prototypes 2,680 -> 2,625, record types 2,768 -> 2,694, unions 274 -> 263, data types 2,598 -> 2,583, together 18,370 -> 17,755
- beside it, not summed: untried BYTES sites 636 and their casts 576 at both ends, routine slots 126 -> 122

## bare declarations

- 27 take their definitions' prototypes
- 31 bare declarations take the folder's void * prototype: stale, listed (sites 287 -> 229, none added)

## records by identity

- 79 replaced (82 definitions: 48 on evidence of the object, 34 static only, none on shape alone), three redefined in place
- 13 new, each defined once
- generated layouts 2,165 -> 2,073, unk_ member tokens 16,327 -> 15,495
- 28 of the 82 identity rows cite evidence rows written in older trees

## record members

- 13 named or retyped

## declarations

- no routine loses its last declaration and the declaration check finds no new disagreement
- local externs 2,712 -> 2,710
- names with several signatures 338 -> 332 (2,020 -> 1,993 sites)
- stale void * declarations: 189's seven, 197's one, 199's two, 201's 24 and 202's one remain, 200's eight -> seven, one older listed, 31 added
- rechecks by name list three more, each on a later list

## formals

- weak formals 1,629 -> 1,548
- 72 routines retyped, 22 never run in either capture

## casts

- pointer casts 10,436 -> 9,976: of the casts on changed lines (lexical) 192 removed where a source was typed
- 266 casts to a byte or void * view, 42 into receivers that stay untyped
- 32 into accessors (an upper bound): movement, not removal
- 30 other conversions spelled
- header-macro casts rise 6,017 -> 6,121 (node accessor uses: movement)
- fixed-width copies (an upper bound of pun carriers) 106 and BYTES sites 679 at both ends

## sign views 1,120 at both ends (two-sign 487 -> 481)

- two fewer in a beldo_large routine and four fewer in a golem routine whose generated view the record table replaces
- other width 564 -> 570: scratch halves read by name, cyclone two, weadog four

## unions

- definitions 284 -> 273, none added
- signedness unions 17 -> 16

## growth

- 9 debt ceilings are exceeded, by reason: a read in a retyped routine 2
- a scratch half by name 6
- tree-wide 1
- other report-only rises: generic index views 227 -> 228
- native lint: no new warning group vs master

## what stays open

- the byte count is not closed: unclassed in three disc files (town 201,030, dungeon 154,717, main 1,042), no reader of the image lists traced
- ACCURACY 202's open list stands but for: changed: 49 casts, twelve integer casts kept at allocator calls
- 22 node composites (one gone)
- call arguments converted without a cast 246 -> 243 in the six earlier scopes, 2 -> 0 in this landing's, none new
- parameter families no run has observed 29 -> 30
- bare declarations of 119 -> 112 names (30 held)
- disagreeing declaration sites uncovered 198 -> 189
- added: the golem line effect's z half, read unsigned at master and through the signed integer half now (no trial recorded)
- the link graph is recaptured and valid
- every image is checked against the disc
- make decoded-images passes
- no goto, volatile, asm or union definition added (volatile sites 48, goto 223 at both ends), m2c macros 258 -> 257

## About this file

The sections above are the landing's full account, laid out from the one line of text every guard of the landing checked (each "## heading" is the text before its first colon, each list item one part between semicolons, each rule a part without a heading); "At a glance" repeats numbers stated below. The file counts leave out the docs/landings/ account files.
