# ACCURACY 197

ACCURACY 197: this landing is declaration, typing and naming work and adds no C (682 files changed before the landing regenerates its accounting files)

## At a glance

| measure | before | after |
|---|---:|---:|
| pointer casts | 11,236 | 11,069 |
| prototypes | 3,612 | 3,289 |
| record types | 3,835 | 3,800 |
| unions | 299 | 296 |
| data types | 2,620 | 2,621 |
| together | 21,602 | 21,075 |
| unclassed disc bytes | 18,657,340 | 18,657,340 |

Checks the account states: every image checked against the disc; link graph recaptured and valid; native lint: no new warning group against master; no goto, volatile, asm or union definition added.

---

- the physical census is the same at both ends, bytes with C 7,973,717, checked 24,236,575, declared 84,560, unclassed 18,657,340

## remaining work, by the project's own measure of what is not done (a cast stays open until its source is typed)

- pointer casts 11,236 -> 11,069, prototypes 3,612 -> 3,289, record types 3,835 -> 3,800, unions 299 -> 296, data types 2,620 -> 2,621, together 21,602 -> 21,075
- beside it, not summed: untried BYTES sites 598 -> 588, casts on them 525 -> 515, routine slots 163 -> 162

## declarations

- sites 18,984 -> 18,658 (9,321 names; in several places 7,067 at both ends)
- 232 routines declared in several places now have one declaration, 225 in their folder's header
- 68 definitions newly see their prototype there
- local declarations of these routines 184 -> 77
- no routine loses its last declaration and the declaration check finds no new disagreement
- names in several headers: data 154 at both ends, functions 508 -> 309
- local externs 2,894 -> 2,781
- disagreeing data types 60 at both ends
- names with several signatures 368 -> 358 (2,240 -> 2,128 sites)
- floor rows 155 -> 153 (two dropped)
- stale void * declarations: 189's 16 -> 7, 195's one remains, three added

## formals

- weak formals 2,076 -> 1,963 (void * 1,119 -> 1,020), byte-pointer formals 242 -> 239
- 104 routines retyped, 27 never run in either capture (static evidence only)
- of 118 new types 50 on observed calls, 65 on callers passing the record, 3 on an installer, none on offsets alone

## fixed addresses

- 32 sites named where the code matches but for the address operand and the image proof holds, eight read by game-state member (movement)
- 20 keep the literal and a tag (a per-site trial changed the code), two more (the module's import list lacks the name)
- seven dead page-base stores removed

## casts

- pointer casts 11,630 -> 11,462: of the casts on changed lines (lexical, compiler-typed) 71 were removed where a source was typed
- 21 were casts to a byte or void * view: ten through a source typed here (typing too; two into receivers that stay untyped), nine byte-offset views of typed records, two integer round trips
- 58 went with fixed addresses named (46, five more through the game-state accessor: movement) or dead stores removed (seven)
- 17 removed into accessors (an upper bound) and four added at calls of retyped formals: movement, not removal
- nine other conversions spelled
- 14 more leave the count outside the split (13 on BYTES statements, one in accessor arguments)
- header-macro casts rise 5,407 -> 5,436 (accessor uses: movement, not removal)
- file-local macro casts 19 and fixed-width copies (an upper bound of pun carriers) 106 at both ends
- BYTES sites rise 607 -> 622 (22 tags added, seven gone with their literals)

---

- sign views rise 1,130 -> 1,136 (two-sign 531 at both ends, other width 533 -> 539)

## unions

- definitions 312 -> 309, none added
- tools/lint/union_baseline.json now holds the tree's count (312 -> 309)
- signedness unions 19 at both ends

## records

- generated layouts 2,795 -> 2,744
- 36 record definitions deleted, five added
- unk_ member tokens 19,617 -> 19,480
- no function renamed

## growth

- 12 debt ceilings are exceeded (9 pointer-cast, 3 sign-view keys), by reason: calls into newly typed formals (movement) 7
- a scratch half by name 2
- a record view of a retyped result 2
- tree-wide 1
- the debt baseline is rewritten to the tree (242 rows lowered, 6 raised, 0 added, 490 removed; class totals equal the tree's)
- the native lint finds no new warning group against master

## what stays open

- the byte count is not closed
- 40 call arguments converted without a cast, none new
- ten folder-header includes held (conflicts, a unit change, wider reach)
- 24 names awaiting the prototype-floor tool
- 38 fixed-address sites held for a name or a member, two for a module import row
- signs: by compile trial only, the trail halves', one undecided tie
- names: three town object members of per-kind use, emitter angle, action slot, in-block address names, 185 held offers, weak applied names
- byte changes held: 33 files of member reads, status-effect calls, the player setup prefix
- fixed-width copies (no typed trial) and the nine BYTES tags ACCURACY 193 added, without a recorded trial
- installer-only typings
- six declarations of three routines lagging formals ACCURACY 195 typed
- advance_player_state's record conversion (a TownObjectRecord in all 460 observed calls)
- integer-to-pointer casts 57 at both ends (item icon and selected-item words, menu range formal, slots, update_person_object's context, resource cache table, a position in one file)
- begin_actor_spell_action's next_state and two data names cast into the map slot
- six formals left untyped where callers pass other views
- two record types for one object (sprite, camera work, map cell)
- per-image declaration headers
- stale docs/evidence imports
- routine aliases (19 doubly named addresses, 40 routines under data names)
- town callback signatures, flag table and minigame receivers
- untyped routine pointers (11 action-slot locals, handle_town_map_input on five lines, the drawer)
- sample_terrain_surface_height's 42 and get_actor_height_difference's 22 declarations (two return types each)
- the dungeon copy of the town player setup
- per-handler actor scratch records
- three copies of the corridor walk
- two comments left uncorrected
- held: camera operands, transform parent, carried-object record, mixed throw receiver and town sprite carrier, ten parameter families no run has observed
- not re-examined: elemental damage and trap lookup receivers, display builders, ACCURACY 190's earlier items
- the link graph is recaptured and validates
- every image of the tree is checked against the disc
- make decoded-images passes
- no goto, volatile, asm or union definition added (volatile sites 48, goto 223 and m2c macros 260 at both ends)

## About this file

The sections above are the landing's full account, laid out from the one line of text every guard of the landing checked (each "## heading" is the text before its first colon, each list item one part between semicolons, each rule a part without a heading); "At a glance" repeats numbers stated below. The file counts leave out the docs/landings/ account files.
