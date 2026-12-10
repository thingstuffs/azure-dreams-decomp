# ACCURACY 198

ACCURACY 198: this landing is record, typing and declaration work and adds no C (241 files changed before the landing regenerates its accounting files)

## At a glance

| measure | before | after |
|---|---:|---:|
| pointer casts | 11,069 | 10,996 |
| prototypes | 3,289 | 3,252 |
| record types | 3,800 | 3,660 |
| unions | 296 | 296 |
| data types | 2,621 | 2,620 |
| together | 21,075 | 20,824 |
| unclassed disc bytes | 18,657,340 | 18,657,340 |

Checks the account states: every image checked against the disc; link graph recaptured and valid; native lint: no new warning group against master; no goto, volatile, asm or union definition added.

---

- the physical census is the same at both ends, bytes with C 7,973,717, checked 24,236,575, declared 84,560, unclassed 18,657,340

## remaining work, by the project's own measure of what is not done (a cast stays open until its source is typed)

- pointer casts 11,069 -> 10,996, prototypes 3,289 -> 3,252, record types 3,800 -> 3,660, unions 296 at both ends, data types 2,621 -> 2,620, together 21,075 -> 20,824
- beside it, not summed: untried BYTES sites 588 and their casts 515 at both ends, routine slots 162 at both ends

## records

- struct typedefs in .c files 2,151 -> 2,065 (copies of duplicate bodies 804 -> 762 of 222 -> 209; names with several bodies 103 -> 92), views of two fields or fewer 1,258 -> 1,211, generated layouts 2,744 -> 2,715, address-named types 789 -> 753, unk_ member tokens 19,480 -> 19,294
- 96 record names deleted where nothing used them (117 definitions; 19 still defined elsewhere)
- 24 replaced by other types where they were used (30 definitions), six redefined in place
- two new, each defined once
- two one-routine headers deleted

## declarations

- sites 18,658 -> 18,594 (9,321 names; in several places 7,067 -> 7,065)
- 41 routines declared in several places now have one declaration, in their folder's header (local copies 8 -> 3)
- 19 definitions newly see their prototype there
- no routine loses its last declaration and the declaration check finds no new disagreement
- names in several headers: data 154 at both ends, functions 309 -> 276
- local externs 2,781 -> 2,775
- names with several signatures 358 -> 349 (2,128 -> 2,093 sites)
- floor rows 153 -> 156 (seven added, four dropped, three restored by hand)
- stale void * declarations: 189's seven and 197's three remain, 195's one gone, none added

## formals

- weak formals 1,963 -> 1,948
- 17 routines retyped, two never run in either capture (static evidence only)
- two take the one record that replaces their file-local copies
- of the 16 formals newly typed, none on offsets alone (callers' types, callee formals, observed calls)
- four integer words typed as pointers, pointers in every use

## fixed addresses

- 16 sites named where the code matches but for the address operand and the image proof holds (eleven by game-state member: movement; two through two module import rows added)
- eleven keep the literal and a tag (a per-site trial changed the code)

## casts

- pointer casts 11,462 -> 11,394: of the casts on changed lines (lexical, compiler-typed) 35 were removed where a source was typed
- 19 were casts to a byte or void * view (ten through a source typed here: typing too), none into receivers that stay untyped
- 11 went with fixed addresses named (four, seven more through the game-state accessor: movement)
- 11 removed into accessors (an upper bound) and four added at calls of retyped formals: movement, not removal
- twelve other conversions spelled
- eight more leave the count on BYTES statements
- header-macro casts rise 5,436 -> 5,467 (accessor uses: movement)
- file-local macro casts 19 and fixed-width copies (an upper bound of pun carriers) 106 at both ends
- BYTES sites rise 622 -> 631 (eleven tags added, two gone with their literals)

---

- sign views 1,136 (two-sign 531), union definitions 309 and signedness unions 19 at both ends

## growth

- eleven pointer-cast debt ceilings are exceeded, by reason: calls into newly typed formals (movement) 5
- void * values spelled into retyped locals 2
- SDK packet locals (spelled conversions, one-word colour stores) 4
- the debt baseline is rewritten to the tree (57 rows lowered, 7 raised, 14 added, 112 removed; class totals equal the tree's)
- the native lint finds no new warning group against master

## what stays open

- the byte count is not closed
- call arguments converted without a cast 40 -> 39, and 31 -> 29 at the routines whose declarations change here, none new
- eight folder-header includes held
- 18 names awaiting the prototype-floor tool
- 114 fixed-address sites held for a name or a member (87 newly listed), one for a module import row
- the catalog display objects' records
- signs: by compile trial only, the trail halves', one undecided tie
- names: three town object members, emitter angle, action slot, in-block addresses, 185 held offers, weak applied names
- byte changes held: 33 files' member reads, status-effect calls, the player setup prefix
- fixed-width copies (no typed trial) and the nine BYTES tags ACCURACY 193 added, without a recorded trial
- installer-only typings
- six declarations of three routines lagging formals ACCURACY 195 typed
- advance_player_state's record conversion (TownObjectRecord in all 460 observed calls)
- integer-to-pointer casts 57 -> 56 (icon, selected-item and slot words, a menu range formal, a person context, a cache table, one position)
- begin_actor_spell_action's next_state and two data names cast into the map slot
- six formals left untyped where callers pass other views
- two record types for one object (sprite, camera work, map cell)
- per-image declaration headers, stale evidence imports
- routine aliases (19 addresses, 40 under data names)
- town callbacks, flag table and minigame receivers
- untyped routine pointers (11 action-slot locals, five map input stores, the drawer)
- the terrain and height queries' 42 and 22 declarations (two return types each)
- the dungeon copy of the town player setup
- per-handler actor scratch records
- three copies of the corridor walk
- two comments left uncorrected
- held: camera operands, transform parent, carried-object record, mixed throw receiver, town sprite carrier, eleven parameter families no run has observed
- ACCURACY 190's items not re-examined
- the link graph is recaptured and validates
- every image of the tree is checked against the disc
- make decoded-images passes
- no goto, volatile, asm or union definition added (volatile sites 48, goto 223 and m2c macros 260 at both ends)

## About this file

The sections above are the landing's full account, laid out from the one line of text every guard of the landing checked (each "## heading" is the text before its first colon, each list item one part between semicolons, each rule a part without a heading); "At a glance" repeats numbers stated below. The file counts leave out the docs/landings/ account files.
