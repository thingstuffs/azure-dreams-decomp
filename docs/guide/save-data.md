# Save data

[Guide index](README.md) · [Oddities](oddities.md) · [Unused content](unused-content.md) · [Card screens](frontend.md)

This page is for people who write a save editor or read a save file. It
describes the US release. It was written from the code and **was not tried on a
memory card**. Work on a copy of your save. "Inferred" marks a meaning that
follows from the use of a field but is not stated by the game.

All values are little-endian unless the table says otherwise. Offsets are
hexadecimal, sizes are decimal bytes. `u8`, `u16`, `u32` are unsigned, `s16`
and `s32` are signed.

## The file

A save file is a plain copy of one block of memory, the
[`GameState`](../../include/shared/game_state.h) record at `0x80010000`. There
is no packing and no translation, so

```text
offset in the save file = offset in the GameState block = RAM address - 0x80010000
```

The file has 24,576 bytes (`0x6000`), which is three memory card blocks. Five
slots of three blocks fill a card of 15 blocks. An editor that reads a whole
card image must first find the file through the card's own directory. That
format belongs to the console, not to this game, and is not described here.

| File offset | Size | Content |
| --- | ---: | --- |
| `0x0000` | 512 | Card header that the console's card screen reads: a magic word, the title, one palette at `0x60`, three icon pictures at `0x80` |
| `0x0200` | 8 | A marker word and the checksum |
| `0x0208` | 23,164 | The rest of the `GameState` block, up to `0x5C83` |
| `0x5C84` | 892 | Unused tail. It is saved and it counts for the checksum, but nothing uses it |

Sources:
[the writer and the reader](../../src/frontend/card/save_file_updates_g00378.c),
[preparation of the header](../../src/frontend/libcard/card_boot_prepare_save_buffer.c),
[file layout](../../include/frontend/card/save_image.h).

### Checksum

The word at `0x0204` is the exclusive-or (XOR) of the 6,014 words from `0x0208`
to the end of the file. The header, the marker word at `0x0200` and the checksum
itself are not included. There is one checksum and no second copy of the data.

```python
def checksum(data):                      # data: the 0x6000 bytes of the file
    value = 0
    for offset in range(0x208, 0x6000, 4):
        value ^= int.from_bytes(data[offset:offset + 4], "little")
    return value                         # store at 0x204, little-endian
```

The game compares the sum when it loads and when it copies a slot. A wrong sum
makes the load fail; the game does not repair the file.
A sum of this kind does not see two equal changes in the same bit position of
two words, so it is no proof that an edit is sensible.

### The slot screen reads only 128 bytes

The list of saves reads only the 128 bytes from `0x0200`, and it does so without
testing the checksum. What it shows comes from these fields:
[`CardSaveSlot`](../../include/frontend/card/save_slot.h),
[the code that draws it](../../src/frontend/libcard/card_boot_format_saved_slot_details.c).

| Offset | Shown as | Where the value comes from |
| --- | --- | --- |
| `0x0208` | tower save or town save | the kind of save |
| `0x020C` | player's name | same field as in the game |
| `0x021C` | play time: value / 60 seconds, hours stop at 999 | same field as in the game |
| `0x0224` | money | **copy** of `0x2D5C`, made when saving |
| `0x0228` | building total | **computed** from the 34 lots when saving |
| `0x022C` | visits to the tower, shown up to 999 | same field as in the game |
| `0x0230` | eight icons | **computed** from eight event flags when saving |
| `0x0234` | floor, only for a tower save | same field as in the game |

The three fields marked copy or computed do nothing in the game. Change
`0x2D5C`, the lots or the flags instead; the display values correct themselves
at the next save.

### A tower save can be continued once

The game offers a save in the tower only at the elevator, after the ride. The
floor number is then already that of the next floor, and that floor does not
exist yet. Of the floor the save holds only a seed, and loading
[builds the next floor](../../src/dungeon/level/generate.c) from it, always the
same one.

A save made in the tower sets both `0x0208` and `0x020A` to 1. When the game
loads it, it [writes to the card](../../src/frontend/card/save_file_updates_g00378.c):
it clears `0x0208`, computes the checksum again and stores the fifth and then the
first 128-byte unit of the file. Only an error of the second write is reported. In memory the marker is put back, so the visit
continues.

The value at `0x020A` stays 1 on the card. If the same file is loaded a second
time, the game goes to the town, sees `0x020A` and
[deletes the carried items](../../src/engine/object/dispatch_town_transition.c),
as after a lost visit. Set `0x0208` back to 1 to make such a file loadable in
the tower again, or set `0x020A` to 0 to start in the town with the items, and
calculate the checksum again.
(Both follow from the code and are not tested.)

Copying a slot also clears `0x0208` in the copy, so a copied tower save has
already lost its one use.

### Names in the file

The title at `0x0004` is two-byte (Shift-JIS) text for the console's card
screen. The game [builds it again](../../src/frontend/libcard/card_boot_build_save_description.c)
at every save. The player's name at `0x020C` and Kewne's name at `0x0238` have
16 bytes including the closing zero. Creature names have 13 bytes. The naming
screens decide which characters occur; copy the bytes of an existing name
rather than write ASCII without a test.

## Field table

"Set by" names one main place, not all. Fields called **unknown** have no use
that was found in the source. Leave them as they are.

### Header, visit and items

| Offset | Size | Type | Meaning | Limits, writers, traps |
| --- | ---: | --- | --- | --- |
| `0x0000` | 512 | bytes | Card header | Built when saving |
| `0x0200` | 4 | s32 | Slot marker | The game writes 1 here when it updates a loaded file; otherwise not significant. Outside the checksum |
| `0x0204` | 4 | s32 | Checksum | See above |
| `0x0208` | 2 | s16 | Tower save, still unused | 0 or 1 |
| `0x020A` | 2 | s16 | Tower save | 0 or 1; cleared by the punishment described above |
| `0x020C` | 16 | text | Player's name | |
| `0x021C` | 4 | u32 | Play time in 1/60 second | Added to by [the main loop](../../src/engine/scene/main.c) |
| `0x0220` | 4 | | unknown | |
| `0x0224` | 4 | s32 | Money, display copy | Rebuilt when saving |
| `0x0228` | 4 | s32 | Building total, display copy | Rebuilt when saving |
| `0x022C` | 4 | s32 | Visits to the tower | Goes up at [each new visit](../../src/dungeon/level/setup.c). At 0 the next visit is number 1, and visit 1 starts on the [guided first floor](../../src/dungeon/level/generate.c) |
| `0x0230` | 4 | bits | Eight display icons | Rebuilt when saving: seven friendship flags (`Ft_..._love`) and `F_veld_kill`, as the header file states |
| `0x0234` | 4 | u32 | Current tower floor | Kept up to date in the tower; the slot screen shows it for a tower save only, where it is already the next floor. Floor 1 to 99; a save made on leaving floor 99 of the second tower can hold 100, and loading it keeps the 100 |
| `0x0238` | 16 | text | Kewne's name | |
| `0x0248` | 80 | item × 20 | Items carried | See [items](#an-item-4-bytes) |
| `0x0298` | 4 | item | Last item picked up | Working copy |
| `0x029C` | 84 | address × 21 | Order of the carried items | **RAM addresses, not numbers.** Entry = `0x80010248` + 4 × item index. The list must have no gap and must end with 0 |
| `0x02F0` | 1,680 | creature × 20 | Creatures that are carried | 84 bytes each, see [creatures](#a-creature-84-bytes) |
| `0x0980` | 256 | item × 64 | Item records of the monster hut | Kind 19 for a familiar |
| `0x0A80` | 5,376 | creature × 64 | Creatures of the monster hut | Entry *n* belongs to item record *n* |
| `0x1F80` | 256 | item × 64 | Stored items | |
| `0x2080` | 12 | record | Recording header of the last floor | Same layout as `0x3710` |
| `0x208C` | 4 | s32 | Ending scene requested | Working value, reset in town |
| `0x2090` | 4 | s32 | Kind of tower visit | 0 normal, 1 guided first visit, 2 second tower. Reset in town |
| `0x2094` | 4 | u16 × 2 | Direction setting of the two familiars | Start value 5 for the first |
| `0x2098` | 4 | u16 × 2 | Behaviour setting of the two familiars | Start value 2 for the first |
| `0x209C` | 2 | u16 | Fruit counter at the start of the floor | See `0x209E` |
| `0x209E` | 2 | u16 | Fruit counter | [Grows by 51 to 54 a floor](../../src/dungeon/level/spawn.c), but not on a floor whose items are prepared; from 257 on, one floor in four is due to get a fruit |
| `0x20A0` | 2 | s16 | Camera distance in the tower | 0 to 3 |
| `0x20A2` | 2 | s16 | Camera angle in the tower | 0 to 3 |
| `0x20A4` | 2 | u16 | unknown | Set to 0 in a new game |
| `0x20A6` | 238 | | unknown | |
| `0x2194` | 3,016 | record | State at the start of the floor | See [the floor copy](#the-floor-copy) |

### Money, flags and settings

| Offset | Size | Type | Meaning | Limits, writers, traps |
| --- | ---: | --- | --- | --- |
| `0x2D5C` | 4 | **u32** | Money | The game limits it to 1,000,000,000, but [only when you come back from the tower](../../src/engine/runtime/refresh_items_and_add_counter.c). Prices compare it without a sign, so a "negative" value is a very large sum |
| `0x2D60` | 4 | u32 | Deepest floor reached | Up to 99. Town talk [reads it](../../src/town/player/get_linked_record_field.c) |
| `0x2D64` | 4 | | unknown | |
| `0x2D68` | 4 | u32 | An amount that Koh's home compares with 10,000 and 20,000 | Only the reset to 0 was found, no code that adds to it; see [Oddities](oddities.md) |
| `0x2D6C` | 2 | u8 × 2 | Two state bytes of the familiar slots | The first is 1 in a new game |
| `0x2D6E` | 1 | u8 | Speed of the text | Two places set it to 0; the third only puts the old value back |
| `0x2D6F` | 1 | | padding | |
| `0x2D70` | 1,040 | bits | Event flags | See [flags](#event-flags) |
| `0x3180` | 4 | u32 | Window colour | Three channels of 0 to 255 |
| `0x3184` | 1 | u8 | Shade setting | 0, 32, 64 or 96 |
| `0x3185` | 1 | u8 | Drawing setting | 1 after a reset |
| `0x3186` | 1 | bits | Option bits | Bit 0 is the opposite of the first option row |
| `0x3187` | 1 | | padding | |
| `0x3188` | 528 | 8 bytes × 66 | One progress record for each town scene | Each scene has its own layout ([the variants](../../include/shared/town_pointees.h)). One scene keeps the **RAM address of a routine** here. Do not edit without reading the scene |
| `0x3398` | 4 | | unknown | |
| `0x339C` | 2 | s16 | **not used** by the released game | Record of the mole game in an older build, see [Unused content](unused-content.md) |
| `0x339E` | 2 | s16 | **not used** by the released game | Record of the tako game in the older build |
| `0x33A0` | 4 | s32 | Display style of the tower screen | 0, 1 or 2; changed in the tower with Triangle + R2 ([code](../../src/dungeon/menu/callback_position_updates_g00373.c)) |

The volume settings are **not** in the save file. They live in the program and
last until the console is switched off.

### Town, records and lists

| Offset | Size | Type | Meaning | Limits, writers, traps |
| --- | ---: | --- | --- | --- |
| `0x33A4` | 68 | u8 pairs × 34 | Buildings on the 34 lots | See [buildings](#buildings) |
| `0x33E8` | 380 | 19 bytes × 20 | Names given to unknown items | Used together with the next field |
| `0x3564` | 80 | s16 pairs × 20 | The item of each such name: kind, number | (0, 0) is a free entry |
| `0x35B4` | 4 | s32 | Best lap time of the race | In 1/30 second. **Lower is better.** 0 becomes 600 (20 seconds) when the race starts. From 30,000 on the screen shows an overflow text |
| `0x35B8` | 4 | | unknown | |
| `0x35BC` | 2 | s16 | Best score, mole game (`high_display_best_score` in the source) | Raised to 20 by its scene |
| `0x35BE` | 2 | s16 | Best score, tako game | Raised to 40 by its scene; talk tests for 51 |
| `0x35C0` | 2 | s16 | Best score, snowball | Raised to 30 by its scene; 64 is a perfect game |
| `0x35C2` | 2 | s16 | Best score, gym | Raised to 20 when the game starts; the score stops at 9,999. **A higher record makes the game faster**, see [Oddities](oddities.md) |
| `0x35C4` | 68 | 4 bytes × 17 | One record for each group of speakers | Byte 0 counts questions about an item (0 to 3), byte 2 is the current voice, byte 3 the voice to go back to |
| `0x3608` | 2 | u8 × 2 | The two newest finished buildings, homes and huts not counted | [Sets event flags](../../src/town/scene/grandpa_house/set_event_flags_for_entry_codes.c) for the town |
| `0x360A` | 2 | u8 × 2 | The two newest orders, homes and huts not counted | Copied to `0x3608` together with the lots |
| `0x360C` | 4 | u8 × 4 | The first byte counts Selfi's meetings on tower floor 2, the second the later talks with Selfi there (read in the scripts of that floor on the disc); the other two are unknown | Of three small routines of the Ghosh program one stores a byte, one adds 1 and one compares |
| `0x3610` | 2 | u16 **high byte first** | Wins against Ghosh | Up to 9,999. Raises Ghosh to level (this number / 4), at most 25 |
| `0x3612` | 2 | u16 **high byte first** | Losses against Ghosh | Up to 9,999 |
| `0x3614` | 16 | 2 bits × 64 | Monster book | See [the book](#the-monster-book) |
| `0x3624` | 2 | u16 | Egg counter at the start of the floor | |
| `0x3626` | 2 | u16 | Egg counter | Works like the fruit counter, with its own chance. When an item was forced, the egg counter keeps its lowest six bits, the fruit counter its lowest four |
| `0x3628` | 4 | s32 | Random seed of the visit | Decides how unknown items look in this visit |
| `0x362C` | 4 | s32 | Turn counter, copy | Its only writer has no caller that was found |
| `0x3630` | 16 | record | Rectangle, centre and scale of the tower map | Reset in a new game |
| `0x3640` | 192 | u8, 16 × 12 | Last twelve goods of each of 16 groups | [Newest first](../../src/town/scene/common/history/group_history.c). In group 10 (`0x36B8`) the values 11, 12 and 13 [change the picture](../../src/town/map/build_map_variant_entry_list.c) of some places on the town map |
| `0x3700` | 16 | u8 × 16 | Position counter of each group | |
| `0x3710` | 16 | record | Recording header | Seed, flags, length, two counters; the last word (`0x371C`) is a **RAM address** |
| `0x3720` | 8,192 | u8 pairs × 4,096 | Recording of the player's actions on this floor | See [Oddities](oddities.md) |
| `0x5720` | 152 | bits, 19 × 64 | Item types marked in this visit | One bit for each item of each kind; inferred: the type is still unknown to the player |
| `0x57B8` | 8 | | unknown | |
| `0x57C0` | 1,216 | 19 bytes × 64 | Names that were typed before | 17 bytes of text, the species for a creature name, the kind. Counting stops at the first kind 0, searching does not |
| `0x5C80` | 4 | s32 | Next entry of that list | 0 to 63 |

**The two Ghosh counters.** The encounter script in `DUNGEON.BIN` proves which is
which. It prints the first number in front of the word for wins and the second
in front of the word for losses (calls at `+8198707` and `+8198740`). The scene
in which Ghosh gives up adds 1 to the first (`+8198999`), and the scene in which
Ghosh mocks the player adds 1 to the second (`+8199184`). Both stop at 9,999.
The wins also decide [what Ghosh leaves behind](oddities.md).

## An item (4 bytes)

[`DungeonItemEntry`](../../include/shared/dungeon_item_entries.h)

| Byte | Meaning |
| ---: | --- |
| 0 | Number of the item in its kind; for eggs and familiars the species |
| 1 | Kind ([list](../../include/shared/item_ids.h)); 0 is an empty record |
| 2 | Signed value: bonus of a weapon or shield, charges of a ball |
| 3 | Flags: `0x80` value hidden, `0x40` cursed, `0x20` in use |

For a **familiar** (kind 19) the low bits of byte 3 are an index:

* in the carried items (`0x0248`) bits 0 to 4 are the index into the 20
  creatures at `0x02F0`;
* in the monster hut (`0x0980`) bits 0 to 5 are, for a creature, the number of the hut entry
  itself (other kinds, eggs too, keep the bits they came with) ([code](../../src/town/shop/itm_mon_koyaw_set.c)). Here `0x20` is a
  part of the number and not "in use".

The meaning of byte 2 depends on the kind, and an unknown item needs more than
byte 3. See [Items](mechanics/items.md#identification-and-curses).

To add an item, fill a free record at `0x0248` **and** add its address to the
list at `0x029C`. Koh can carry 20.

## A creature (84 bytes)

[`TownSlotSnapshot`](../../include/shared/game_state.h) is used for carried
creatures, the hut, and the player in the floor copy.

| Offset | Size | Meaning |
| --- | ---: | --- |
| `0x00` | 4 | Attack, defense, agility, luck |
| `0x04` | 2 | Maximum MP and HP from the level |
| `0x06` | 2 | Experience for defeating it |
| `0x08` | 9 | Three spells of three bytes: number, level in use, own level |
| `0x11` | 1 | Level |
| `0x12` | 1 | Behaviour |
| `0x13` | 1 | Species ([list](../../include/shared/monster_ids.h)) |
| `0x14` | 4 | Property bits: element, resistances ([list](../../include/shared/actor_property_flags.h)) |
| `0x18` | 4 | Experience |
| `0x1C` | 4 | State bits |
| `0x20` | 4 | Working values of the last attack and hit |
| `0x24` | 2 | MP: fraction, then whole points |
| `0x26` | 2 | Attack and defense in use |
| `0x28` | 2 | HP and maximum HP in use |
| `0x2A` | 2 | Direction |
| `0x2C` | 8 | Four status effects: number and remaining time |
| `0x34` | 13 | Name |
| `0x41` | 2 | Experience that waits, high byte first in the live record |
| `0x43` | 1 | Entry in the monster hut; 253 to 255 mark creatures without one |
| `0x44` | 1 | 1 while this familiar is [out of the hut](../../src/town/shop/position/update_position_displacement_dispatch_active_entity_handler_g01131.c), 0 again when [all are back](../../src/engine/scene/entry_find_target_byte_index_in_list.c) |
| `0x45` | 7 | Rest of the live record |
| `0x4C` | 2 | Index of the weapon and the shield in the items, 255 for none. Written for every creature, used for the player only |
| `0x4E` | 2 | padding |
| `0x50` | 4 | Talent bits ([list](../../include/shared/actor_property_flags.h)) |

Traps: HP, MP and the four main values are single bytes, so 255 is the end, and
some of them wrap to 0 when a level is gained at the limit
([Known bugs](../BUGS.md)). Do not set a level above 99; the level loops
stop there or never end. Level and experience are two fields and must fit
together.

See also [Levels](mechanics/leveling.md) and
[Familiars](mechanics/familiars.md#deployment-and-storage).

A creature that belongs to the hut is stored **twice** while Koh carries it: at
`0x02F0` and at `0x0A80`. When Koh comes back, the game writes the carried copy
over the hut entry named in byte `0x43`.

## The floor copy

At each floor exit the game writes
[a second copy](../../src/dungeon/player/item/snapshot_inventory_and_familiars.c)
of what Koh carries. A tower save starts from this copy and
[overwrites the ordinary lists with it](../../src/dungeon/player/item/restore_inventory_and_familiars.c).
**For a tower save edit the items here**, not at `0x0248`.

| Offset in the file | Size | Meaning |
| --- | ---: | --- |
| `0x2194` | 84 | Koh, as a creature record |
| `0x21E8` | 80 | 20 items |
| `0x2238` | 20 | Order of the items: index 0 to 19, 255 for none |
| `0x224C` | 20 | Record of each familiar, 255 for none |
| `0x2260` | 2,800 | 20 familiar records of 140 bytes. They are the first part of the live [`ActorRecord`](../../include/shared/entity.h) and contain RAM addresses |
| `0x2D50` | 2 | A phase value of Koh's luck |
| `0x2D52` | 2 | Items of the two familiars outside, 255 for none |
| `0x2D54` | 4 | unknown |
| `0x2D58` | 4 | Gold found in this visit; added to `0x2D5C` on the way home |

Here indices are used in place of addresses. The list at `0x029C` is built from
them.

## Event flags

The game has numbered flags. The numbers and the original names are in
[`script_symbols.h`](../../include/script_symbols.h). For flag *n*:

```text
byte = 0x2D70 + n / 8        mask = 1 << (n % 8)
```

The highest number that has a name is 5327. The field has room up to 8319, but
nothing shows that the end of it is used. Numbers 0 and 1 are **constants**:
[flag 0 is always off and flag 1 is always on](../../src/engine/object/test_resident_bitmap_bit.c),
whatever the bits in the file say.

## Buildings

The rules are also explained in [Town mechanics](mechanics/town.md#building-eligibility).
This section adds the numbers that an editor needs.

Each of the 34 lots has two bytes at `0x33A4` + 2 × lot:

* byte 0: the building that stands there now;
* byte 1: the building that will stand there after the next change, 0 for none.

[The change](../../src/town/map/apply_building_pending_updates.c) copies byte 1
to byte 0 and clears byte 1, on every lot where byte 1 is not 0. Size is no field of its own: a larger house is
another building number, and the size of a lot is fixed in the game.

| Lot | Offset | What it holds | Numbers |
| ---: | --- | --- | --- |
| 1 | `0x33A6` | Has one extension | 44, then 10 |
| 2 | `0x33A8` | Has one extension; the temple (inferred from the flag `F_ie_otera_no_sasoi_once`) | 17, then 18 |
| 11 | `0x33BA` | **Koh's home** | **1, 2, 3** from small to large |
| 16 | `0x33C4` | Fountain | 4, then 5 |
| 17 | `0x33C6` | Has one extension | 15, then 16 |
| 18 | `0x33C8` | Small free lot | 45 free, 7 built |
| 4, 5, 6, 7, 28, 31 | `0x33AC`, `0x33AE`, `0x33B0`, `0x33B2`, `0x33DC`, `0x33E2` | Large free lots | 46 to 51 free, else one of the buildings below |
| 33 | `0x33E6` | **Monster hut** | **37 to 41** from small to large |

Lot 0 is empty. The other lots hold fixed houses. Sizes of the buildings with an
extension, in map cells: home 12 × 14 at all three levels, fountain 18 × 18, 44
and 10 16 × 18, 15 and 16 12 × 8, 17 and 18 16 × 14. An extension never changes the
size on the map.

Buildings for the free lots. The flag shows that the building was offered, and
its size must be the size of the lot:

| Number | Original name | Flag | Size in map cells |
| ---: | --- | ---: | --- |
| 6 | casino | 4807 | 16 × 14 |
| 7 | hal | 4800 | 12 × 8 |
| 8 | gym | 4808 | 16 × 14 |
| 9 | playland | 4809 | 16 × 14 |
| 11 | engei (theater, inferred) | 4802 | 16 × 14 |
| 12 | bowling | 4810 | 16 × 14 |

[The rule](../../src/town/map/building.c) for a free lot: the flag is on; the
building stands nowhere and is ordered nowhere (the hut's lot 33 is not looked at); the size is equal; byte 0 is 45
or more but not 48; byte 1 is 0. Number 48 is a lot that is not free yet.

Traps:

* Put a building on one lot only.
* Do not write a building of another size. The place and the size of the
  area come from the lot, the picture comes from the building.
* A larger hut has [more places](../../src/town/shop/sarch_koyaw_free.c).
  A smaller hut number does not delete the creatures, but the places above its
  limit are not used.
* Scenes can depend on flags in addition to the building number. A building
  that is put there by an editor may miss its opening scene.

The two tables behind this are not in the save. They are in `TOWN.BIN` at
`0x54EE4` (67 records of 32 bytes) and `0x55744` (34 records of 8 bytes); the
layouts are in [`variant_data.h`](../../include/town/map/variant_data.h). The
field `availability_bit` is a flag number: 0 means never and 1 means always.

## The monster book

Two bits for each entry at `0x3614`: entry *n* is in byte `0x3614` + *n* / 4, at
bit 2 × (*n* % 4). The [book screen](../../src/town/menu/is_catalog_entry_available.c)
tests the low bit. [The setter](../../src/engine/util/set_packed_2bit_flag.c)
writes 1 or 3 and never clears a bit. The entry number is the species number;
60 to 63 are the figures of the town games. The screen finds the number for each
of its places in the table `catalog_entry_flag_indices`.

## What else can go wrong

* **Addresses in the file.** `0x029C` to `0x02EF`, `0x371C`, the familiar
  records from `0x2260` and one of the town records hold RAM addresses of the US
  release. Do not move them to a save of another region.
* **Signed or unsigned.** Money is unsigned. Scores are signed: 32,768 and
  above would be negative.
* **Byte order.** Only the Ghosh counters and the waiting experience are stored
  high byte first.
* **Saves of the development tools.** The left-over
  [development version](../../src/frontend/card/card_dev_store_save_xor_checksum.c)
  of the card program takes 6,018 words, four more than the file holds. Its
  checksum is not the one described here.

## Fields without a known meaning

`0x0220` (4), `0x20A4` (2), `0x20A6` (238), `0x2D54` (4), `0x2D64` (4),
`0x3398` (4), `0x35B8` (4), `0x360E` (2), `0x57B8` (8). The amount at `0x2D68`
has readers but no known source. The fields at `0x339C` and `0x339E` are known
and unused.
