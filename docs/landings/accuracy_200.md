# ACCURACY 200

ACCURACY 200: this landing is record, node and typing work and adds no C (277 files changed before the landing regenerates its accounting files)

## At a glance

| measure | before | after |
|---|---:|---:|
| pointer casts | 10,939 | 10,711 |
| prototypes | 3,241 | 3,216 |
| record types | 3,408 | 3,228 |
| unions | 292 | 288 |
| data types | 2,621 | 2,620 |
| together | 20,501 | 20,063 |
| unclassed disc bytes | 18,657,340 | 18,657,340 |

Checks the account states: every image checked against the disc; link graph recaptured and valid; native lint: no new warning group against master; no goto, volatile, asm or union definition added.

---

- the physical census is the same at both ends, bytes with C 7,973,717, checked 24,236,575, declared 84,560, unclassed 18,657,340

## remaining work, by the project's own measure of what is not done (a cast stays open until its source is typed)

- pointer casts 10,939 -> 10,711, prototypes 3,241 -> 3,216, record types 3,408 -> 3,228, unions 292 -> 288, data types 2,621 -> 2,620, together 20,501 -> 20,063
- beside it, not summed: untried BYTES sites 588 -> 623, casts on them 515 -> 567, routine slots 147 -> 145

## records by identity

- 173 replaced where they were used (181 definitions: 128 on evidence of the object, 53 on static evidence only, none on shape alone), 13 redefined in place
- 18 record names deleted where nothing used them
- three deleted names remain in fixture or names-table evidence text
- eight new names (eleven definitions)
- two record headers deleted, none added
- generated layouts 2,669 -> 2,515, unk_ member tokens 19,055 -> 18,306
- six rectangle records replaced by the SDK's RECT, the attachment vector by its SVECTOR

## record members

- one named from offset names, eight pointer members made record pointers, seven given another type

## nodes

- 18 node composites (header plus body) are gone
- 14 creators hold the node header (27 spelled allocator conversions) and read the body through the accessor (uses 1,257 -> 1,313: movement, not removal)
- removal flag updates: 23 through the header member, nine keep the byte-offset form, BYTES-tagged (per-site trials)

## declarations

- no routine loses its last declaration and the declaration check finds no new disagreement
- local externs 2,769 -> 2,762
- names with several signatures 347 -> 342 (2,086 -> 2,069 sites)
- floor rows 156 -> 159 (five added, two dropped as unified, five re-cited)
- stale void * declarations: 189's seven and 197's one remain, 199's three -> two, three older listed, six added

## formals

- weak formals 1,924 -> 1,870
- 79 routines retyped, 21 never run in either capture (static evidence only)

## casts

- pointer casts 11,376 -> 11,170: of the casts on changed lines (lexical) 137 removed where a source was typed
- 60 casts to a byte or void * view, nine into receivers that stay untyped
- 51 into accessors (an upper bound), eight added at calls of retyped formals: movement, not removal
- 87 other conversions spelled (25 of them allocator results into the node header)
- 53 more leave the count outside the split (52 on BYTES statements, one in a typeof operand)
- header-macro casts rise 5,541 -> 5,731 (accessor uses: movement)
- fixed-width copies (an upper bound of pun carriers) 106 at both ends
- BYTES sites rise 631 -> 666 (35 tags added: 33 node-base statements, one fixed address, one frame table store; trial rows 31 per site, four joint)

---

- sign views rise 1,133 -> 1,135 (two-sign 524 at both ends, other width 539 -> 541)

## unions

- definitions 305 -> 301, none added

## tools

- 15 programs change, 39 tests added (floor, lint, integrity and retire tools; the record generator is retired)
- lint baseline units 6,028 -> 5,941, four failed jobs of one module copy recorded

## growth

- 40 debt ceilings are exceeded, by reason: a read inside a retyped routine 2
- a scratch half by name 4
- allocator results into node records 15
- void * values into node records 8
- the sprite source word spelled 2
- a static node's two slots 2
- vector conversions spelled 2
- a newly typed formal passed on 4
- tree-wide 1
- the native lint finds no new warning group against master

## what stays open

- the byte count is not closed
- call arguments converted without a cast 37 -> 36, 29 at both ends, 146 -> 140 in the three earlier scopes, one retargeted
- 87 -> 51 in this landing's scope, ten new (master's, retargeted, held)
- 37 node composites (two new, a monster effect node on the heap)
- two creators' eight and six tagged node stores
- the allocators' void * return
- four spelled vector conversions
- the movie display environment (24 bytes, SDK 20)
- two floor rows' stale reason text
- the sprite record's five items of ACCURACY 199
- the scattered particle emitters' node view
- eight folder-header includes held
- 13 names awaiting the prototype-floor tool
- 114 fixed-address sites held for a name or a member, one for a module import row
- the catalog display objects' records, seven stale forward declarations
- signs: by compile trial only, the trail halves', one undecided tie
- names: three town object members, emitter angle, action slot, in-block addresses, 185 held offers, weak applied names
- byte changes held: 33 files' member reads, status-effect calls, the player setup prefix
- fixed-width copies (no typed trial) and the nine BYTES tags ACCURACY 193 added, without a recorded trial
- installer-only typings
- six declarations of three routines lagging formals ACCURACY 195 typed
- advance_player_state's record conversion
- integer-to-pointer casts 53 at both ends
- begin_actor_spell_action's next_state and two data names cast into the map slot
- five formals left untyped where callers pass other views
- two record types for one object (camera work, map cell, six node bodies)
- per-image declaration headers, stale evidence imports
- routine aliases
- town callbacks, flag table and minigame receivers
- untyped routine pointers
- the terrain and height queries' declarations (two return types each)
- the dungeon copy of the town player setup
- per-handler actor scratch records
- three copies of the corridor walk
- two comments left uncorrected
- held: camera operands, transform parent, carried-object record, mixed throw receiver, town sprite carrier, 21 parameter families no run has observed
- ACCURACY 190's items not re-examined
- the link graph is recaptured and valid
- every image is checked against the disc
- make decoded-images passes
- no goto, volatile, asm or union definition added (volatile sites 48, goto 223 at both ends), m2c macros 260 -> 258

## About this file

The sections above are the landing's full account, laid out from the one line of text every guard of the landing checked (each "## heading" is the text before its first colon, each list item one part between semicolons, each rule a part without a heading); "At a glance" repeats numbers stated below. The file counts leave out the docs/landings/ account files.
