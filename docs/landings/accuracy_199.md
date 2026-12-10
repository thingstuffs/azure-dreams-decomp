# ACCURACY 199

ACCURACY 199: this landing is record and typing work and adds no C (414 files changed before the landing regenerates its accounting files; none added or deleted)

## At a glance

| measure | before | after |
|---|---:|---:|
| pointer casts | 10,996 | 10,939 |
| prototypes | 3,252 | 3,241 |
| record types | 3,660 | 3,408 |
| unions | 296 | 292 |
| data types | 2,620 | 2,621 |
| together | 20,824 | 20,501 |
| unclassed disc bytes | 18,657,340 | 18,657,340 |

Checks the account states: every image checked against the disc; link graph recaptured and valid; native lint: no new warning group against master; no goto, volatile, asm or union definition added.

---

- the physical census is the same at both ends, bytes with C 7,973,717, checked 24,236,575, declared 84,560, unclassed 18,657,340

## remaining work, by the project's own measure of what is not done (a cast stays open until its source is typed)

- pointer casts 10,996 -> 10,939, prototypes 3,252 -> 3,241, record types 3,660 -> 3,408, unions 296 -> 292, data types 2,620 -> 2,621, together 20,824 -> 20,501
- beside it, not summed: untried BYTES sites 588 and their casts 515 at both ends, routine slots 162 -> 147

## the sprite record

- the static reference sprite is the 48-byte sprite record (its 64-byte type gone from src/ and include/) and the 12-byte menu item selection record after it (named at 69 -> 98 sites)
- the tile pair is two byte members (643 lines, 150 files)
- its pair read as one halfword by its own name 8 -> 26, 13 more held as spelled reads
- four other declarations folded
- the 47 named sites match but for the address operand (nine jointly per file) and the image proof holds

## records

- generated layouts 2,715 -> 2,669, unk_ member tokens 19,294 -> 19,055
- 111 record names deleted where nothing used them (169 definitions)
- five deleted names are also ordinary words or fixture names in tool text
- 84 replaced by other types where they were used (94 definitions: 85 on evidence of the object (creators, handlers, callees, observed calls, declared members, copies of one name, data addresses), nine on static evidence only, none on shape alone), six redefined in place
- five new, each defined once
- objects passed to SDK routines typed as the SDK's (MATRIX, VECTOR), three voice requests as their callee's voice attribute record

## nodes

- 30 creators hold the node header (37 spelled allocator conversions), 25 reading the body through the accessor (uses 1,221 -> 1,257: movement, not removal)

## declarations

- no routine loses its last declaration and the declaration check finds no new disagreement
- local externs 2,775 -> 2,769
- names with several signatures 349 -> 347 (2,093 -> 2,086 sites)
- floor rows 156 at both ends
- stale void * declarations: 189's seven remain, 197's three -> one, three older listed, none added

## formals

- weak formals 1,948 -> 1,924
- 28 routines retyped, five never run in either capture (static evidence only)
- ten monster handlers take the actor record as first and fourth formal, on observed calls where both are one actor in every entry

## casts

- pointer casts 11,394 -> 11,376: of the casts on changed lines (lexical) 68 removed where a source was typed
- 20 casts to a byte or void * view, eight into receivers that stay untyped
- five with the static's pair named
- two into accessors (an upper bound), ten added at calls of retyped formals: movement, not removal
- 67 other conversions spelled
- header-macro casts rise 5,467 -> 5,541 (accessor uses: movement)
- fixed-width copies (an upper bound of pun carriers) 106 and BYTES sites 631 at both ends

---

- sign views fall 1,136 -> 1,133 (two-sign 531 -> 524, named 40 -> 44)
- depth_bias's sign a decision by compile trial, not an observation: a choice

## unions

- definitions 309 -> 305, none added

## growth

- 62 debt ceilings are exceeded, by reason: spelled void * conversions 4
- held pair halfword reads 4
- allocator results into node records 36
- void * values into node records 2
- the sprite source word spelled 4
- read as an integer 4
- the frame table as bytes 2
- the colour word (movement) 6
- the debt baseline is rewritten to the tree
- the native lint finds no new warning group against master

## what stays open

- the byte count is not closed
- call arguments converted without a cast 39 -> 37, 29 at both ends, none new
- 159 -> 146 at the routines retyped here, one new (master's integer, retargeted, held)
- the tile pair's declaration (the halfword read also on other sprites), four bytes after the selection record named by nothing, the pair's halfword name in nine declarations, 46 import rows with a 64-byte static, two spellings of the request word
- the allocators' void * return
- the scattered particle emitters' node view, the record generator's names table
- eight folder-header includes held
- 18 names awaiting the prototype-floor tool
- 114 fixed-address sites held for a name or a member, one for a module import row
- the catalog display objects' records, seven stale forward declarations
- signs: by compile trial only, the trail halves', one undecided tie
- names: three town object members, emitter angle, action slot, in-block addresses, 185 held offers, weak applied names
- byte changes held: 33 files' member reads, status-effect calls, the player setup prefix
- fixed-width copies (no typed trial) and the nine BYTES tags ACCURACY 193 added, without a recorded trial
- installer-only typings
- six declarations of three routines lagging formals ACCURACY 195 typed
- advance_player_state's record conversion
- integer-to-pointer casts 56 -> 53
- begin_actor_spell_action's next_state and two data names cast into the map slot
- six formals left untyped where callers pass other views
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
- held: camera operands, transform parent, carried-object record, mixed throw receiver, town sprite carrier, 18 parameter families no run has observed
- ACCURACY 190's items not re-examined
- the link graph is recaptured and valid
- every image is checked against the disc
- make decoded-images passes
- no goto, volatile, asm or union definition added (volatile sites 48, goto 223 and m2c macros 260 at both ends)

## About this file

The sections above are the landing's full account, laid out from the one line of text every guard of the landing checked (each "## heading" is the text before its first colon, each list item one part between semicolons, each rule a part without a heading); "At a glance" repeats numbers stated below. The file counts leave out the docs/landings/ account files.
