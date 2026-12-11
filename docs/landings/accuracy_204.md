# ACCURACY 204

ACCURACY 204: record and typing work in the town folders, adds no C (173 files changed before the landing regenerates its accounting files; none added or deleted)

## At a glance

| measure | before | after |
|---|---:|---:|
| pointer casts | 9,590 | 9,508 |
| prototypes | 2,625 | 2,590 |
| record types | 2,694 | 2,641 |
| unions | 263 | 258 |
| data types | 2,583 | 2,577 |
| together | 17,755 | 17,574 |
| unclassed disc bytes | 356,789 | 356,789 |

Checks the account states: every image checked against the disc; link graph recaptured and valid; native lint: no new warning group against master; no goto, volatile, asm or union definition added.

---

- the physical census is the same at both ends, bytes with C 7,973,717, checked 42,537,126, declared 84,560, unclassed 356,789

## outside the town folders, six files

- declarations following their town definitions in the dungeon object header and the shared handler header, the town routine's declaration and call in two engine sources by the engine owner's patch, the item menu record's members by its owner's patch, four bytes named in the padding of the town object record (owned by the town folders since 10 Dec)

## remaining work, by the project's own measure of what is not done (a cast stays open until its source is typed)

- pointer casts 9,590 -> 9,508, prototypes 2,625 -> 2,590, record types 2,694 -> 2,641, unions 263 -> 258, data types 2,583 -> 2,577, together 17,755 -> 17,574
- beside it, not summed: untried BYTES sites 636 -> 637, casts on them 576 -> 579, routine slots 122 -> 118

## bare declarations

- 11 take their definitions' prototypes (sites 229 -> 218, none added)
- four prototype-floor rows dropped as unified (three by the floors tool's probes, one by a static proof: one definition, its declarations equal to it, no site the probe could compile)

## slots

- one slot type's parameter, an integer that every observed call passed a pointer through, is declared void *, with its two pass-through formals

## records by identity

- 58 replaced (59 definitions: 53 on evidence of the object, 6 static only, none on shape alone), eight redefined in place
- eight new, each defined once
- generated layouts 2,073 -> 1,989, unk_ member tokens 15,495 -> 15,225
- 26 of the 59 identity rows cite evidence rows written in older trees

## record members

- one record's three coordinate words folded into the shared integer vector record, two extended past their end, others named or retyped

## declarations

- no routine loses its last declaration and the declaration check finds no new disagreement
- local externs 2,710 at both ends
- names with several signatures 332 -> 325 (1,993 -> 1,974 sites)
- stale void * declarations: 197's one, 199's two, 200's seven, 201's 24, 202's one and 203's 32 remain, 189's seven -> five, one added
- rechecks by name list three more, each on a later list

## formals

- weak formals 1,548 -> 1,505
- 63 routines retyped, 13 never run in either capture

## casts

- pointer casts 9,976 -> 9,894: of the casts on changed lines (lexical) 61 removed where a source was typed
- 22 casts to a byte or void * view, five into receivers that stay untyped
- nine into accessors (an upper bound), one added at calls of retyped formals: movement, not removal
- eleven other conversions spelled
- two more leave the count outside the split (three on BYTES statements, one not decomposed)
- header-macro casts rise 6,121 -> 6,145 (node accessor uses: movement)
- fixed-width copies (an upper bound of pun carriers) 106 at both ends
- BYTES sites rise 679 -> 680 (one tag added: one node removal flag update; trial rows one per site)

## sign views rise 1,120 -> 1,123 (two-sign 481 -> 484)

- one fewer in a src/town/event/state routine whose generated view the record table replaces
- four more by name

## unions

- definitions 273 -> 268, none added

## growth

- 18 debt ceilings are exceeded, by reason: one union view's word read becomes one pointer cast (a trade)
- the pointer pool's buffer slot and result spelled 2
- spelled void * conversions 4
- a named signed union view 6
- void * values into node records 2
- implicit conversions spelled 2
- tree-wide 1
- native lint: no new warning group vs master

## what stays open

- the byte count is not closed: unclassed in three disc files (town 201,030, dungeon 154,717, main 1,042), no reader of the image lists traced
- ACCURACY 203's open list stands but for: gone: the shop header's integer-parameter allocator declaration
- changed: 45 casts, twelve integer casts kept at allocator calls
- call arguments converted without a cast 243 -> 242 in the seven earlier scopes, 5 -> 3 in this landing's, none new
- parameter families no run has observed 30 -> 34
- formals left untyped where callers pass other views 2 -> 0
- bare declarations of 112 -> 105 names (46 held)
- disagreeing declaration sites uncovered 189 -> 184
- added: the item-menu entry callbacks' own formals not yet read against their slot
- the union baseline file is stale: 284, master 273, tree 268
- three declarations this landing edits disagree with their routines' prototypes: stale, listed (install_actor_interaction_handler, init_unchanged_action_fallback, init_display_blocks_at_position)
- the link graph is recaptured and valid
- every image is checked against the disc
- make decoded-images passes
- no goto, volatile, asm or union definition added (volatile sites 48, goto 223 and m2c macros 257 at both ends)

## About this file

The sections above are the landing's full account, laid out from the one line of text every guard of the landing checked (each "## heading" is the text before its first colon, each list item one part between semicolons, each rule a part without a heading); "At a glance" repeats numbers stated below. The file counts leave out the docs/landings/ account files.
