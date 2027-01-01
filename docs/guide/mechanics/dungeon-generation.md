# Dungeon generation and population

[Mechanics index](README.md) · [Dungeon source map](../dungeon.md) · [Item rarity](items.md#floor-rarity) · [Monster decisions](monsters.md)

## Seed, fixed layouts and generated layouts

Verified by reading `build_dungeon_floor`, `choose_floor_layout_and_load_encounters`
and `load_dungeon_layout` in
[`generate.c`](../../../src/dungeon/level/generate.c).
After a tower save, setup adds to the saved seed the first random number drawn
from it, so one save always gives the same next floor. A recording brings its own
seed. Otherwise setup combines two `rand()` results with the frame counter. It seeds both RNG interfaces, clears floor item/object
records, and selects floor encounters. A nonzero encounter code chooses a
track configuration, optional fixed layout and callback list. Otherwise it
loads a terrain resource and repeatedly clears/regenerates the layout until
generation succeeds and the floor state is ready. Final steps apply tile
masks, place elevators unless a fixed layout already supplied them, and write
border cells.

A fixed layout reads dimension shifts, room rectangles, region entries,
floor markers, item entries and object entries, then decompresses the tile
grid. Item/object marker 99 selects loaded-content flags. Fixed content and
procedural generation therefore have different data paths; the procedural
rules below are not claims about every tutorial/event map.

## Floors that are not left to chance

Verified by reading `choose_floor_layout_and_load_encounters` in
[`generate.c`](../../../src/dungeon/level/generate.c). This is about the first tower
only.

| Floor | When | What it is |
| --- | --- | --- |
| 1 | first visit | one prepared map, the guided start |
| 1 | later visits | one of four prepared maps, `3 + (random & 3)` |
| 2 | first visit | an ordinary floor |
| 2 | later visits | always the same prepared map, without wild monsters |
| 31 | until Koh has met Beldo there | laid out by chance, but Beldo is the only monster |
| 40 | always | one prepared map without wild monsters |

After the ending, floor 2 also holds the way into the second tower, at tile (8,8),
if Koh carries its key (`try_add_second_tower_entry`).

Floor 40 has the last battle until the ending has been seen. Later the hall is
empty and other music plays. What the battle decides about Kewne is told in
[Familiars](familiars.md#kewnes-last-choice).

**A way out that nobody can use.** The prepared maps can carry a third kind of
marker, `FLOOR_MARKER_WAY_OUT`, which
[leads out of the tower](../../../src/dungeon/player/position/begin_special_tile_transition.c).
On two of the maps of floor 1 it was looked for in a PC build made from this
source, not on a console or in an emulator. On one its tile is blocked, on the other
a closed door keeps Koh one row short of it. With the block taken away by hand it
still works: Yes and No appear without a question, and Yes brings Koh home with all
items. So it looks like a leftover that was locked away and not removed (inferred).
The other maps were not looked at.

## Room layout and terrain

Verified by reading `generate_floor_layout`, `fill_region_with_random_patches`
and `generate_room_until_connected` in
[`generate.c`](../../../src/dungeon/level/generate.c).
The procedural algorithm partitions a 64-tile coordinate space into 2, 3 or
4 columns and independently 2, 3 or 4 rows. Each dimension's roll chooses 2
when `(r & 127)==0`, otherwise 3 when `(r & 31)==0`, otherwise 4.
These are slot counts, not a promise of that many finished rooms.

Most layout attempts mark each slot usable with `(random & 3)!=0`. In each
marked slot, random origin/size choices are tested against an expanded
reservation rectangle. Accepted rectangles become rooms and receive a
`random & 0x60` value. Rejected or unmarked slots retain waypoint-like
coordinates for connection work. A separate rare branch bypasses ordinary
room placement; it and a layout with fewer than two rooms both give
[one large room](#one-large-room).

Room terrain is first filled, then patched with raised/lowered rectangles
and surrounded by a border. The number of patch attempts is approximately
`(width + height) / 4`; with fewer than five rooms it uses `/ 16`. Random patch dimensions
can be nonpositive, so an attempt need not alter tiles. A room feature is
chosen, traversal is checked, and failed room layouts retry.

Room feature rolls use `random & 255`. Cases 1, 2 and 4 attempt a special
object, item room and trap room respectively, sharing a single-feature latch;
case 0 changes the room type without that latch, and cases 5..12 alter tile
heights on a selected coordinate parity. These branch counts are not final
floor probabilities because retries and the latch change which rolls survive.
Special item/trap records can remain from failed terrain attempts:
[B019](../../BUGS.md#items-and-traps-on-regenerated-floors).

### One large room

Verified by reading `generate_floor_layout` in
[`generate.c`](../../../src/dungeon/level/generate.c) and
[`generate_random_value`](../../../src/dungeon/system/util.c). The rare branch
is `random_dungeon_range_16(0, 512) < 2`. The generator returns 0..32767, and
128 of these values pass, so the branch has a chance of exactly 1/256 per
attempt.

Without the branch, the same room is made when fewer than two rooms were
placed.

The shares were measured by running the game's own floor builder for 16,777,216
seeds, on floor 10 of the normal tower. The rare branch gave about 1 in 257
attempts and about 1 in 249 finished floors, the fallback about 1 in 1,500
floors, and both together about 1 in 214 floors. The share among finished floors
is higher than among attempts, because an attempt with failed corridors is
repeated and a single room has no corridors.

The room starts at (2,2), and its width and height are the map dimensions minus
four: 60 by 60 on the 64-tile map. Its item and trap limits differ from those of
other floors; see [Item counts](#item-counts-and-trap-population).

## Elevators

Verified by reading `place_random_floor_elevators`, `load_dungeon_layout` and
`build_dungeon_floor` in [`generate.c`](../../../src/dungeon/level/generate.c).
On a floor without a loaded layout, the routine places one elevator on a free
spawn tile. It then goes on only while `(random & 0x3f) == 0`, up to four
elevators. Measured with the seeds named above: two elevators on about 1 in 66
floors, three on about 1 in 4,000 and four on about 1 in 930,000 (18 floors, for
example seed 1951290190). The routine draws again when the tile already holds an
item or a floor object, and it leaves out floor 40 outside the second tower. It
tests nothing else. A loaded layout brings its own markers;
how many each layout has was not counted here.

Independent draws would give four elevators once in 262,144 floors. The draws are
not independent. `select_dungeon_spawn_tile` takes three random numbers when its
first tile is accepted, so successive tests are four numbers apart. The test
depends on the low 22 bits of the generator state. Of these 4,194,304 states, 2
pass three tests in a row at that distance, where 16 would be expected. When a
tile is refused, the distance changes and the count is close to 16 again.

## Connecting rooms

Verified by reading `connect_rooms_with_corridor`,
`carve_corridor_and_count_steps`, `carve_corridor_toward_destination`
and the link loop in `generate_floor_layout`, all in
[`generate.c`](../../../src/dungeon/level/generate.c).
The generator chooses a starting slot and cardinal direction, searches outward
for eligible slots, and records successful links. A source/destination pair
chooses points on room edges and can pass through intermediate slots. The
carver uses cardinal segments with randomized bend offsets; it advances an
interpolated height value and rejects an existing non-sentinel cell when its
height differs by at least 33. The connection routine also rewrites doorway
and adjacent edge tile kinds.

The slot walk has a 1024-initialized retry counter; after exhaustion it clears
active unlinked rooms. Generation then compacts region records, clears
temporary masks and updates area tiles. The outer setup can regenerate a
failed floor. This is an iterative room/link construction, not a proven
minimum spanning tree or a guarantee that every initially proposed room
appears in the final map.

## Tile heights

Verified by reading `generate_floor_layout`, `fill_region_with_random_patches`,
`choose_random_region_feature`, `check_room_connectivity`,
`connect_rooms_with_corridor` and `carve_corridor_toward_destination` in
[`generate.c`](../../../src/dungeon/level/generate.c). Every height that the
generator gives to a floor tile is a multiple of 32. This page calls 32 units one
step; it is half the width of a tile. Prepared floors bring their heights from
the disc.

**Rooms.** Each room draws one of four levels, 0 to 3 steps, with equal chance.
All its tiles start on that level. Then the game puts rectangles on it that
raise or lower the tiles below them by one step.

- The number of rectangles is a quarter of width plus height of the room, or a
  sixteenth on a floor with fewer than five rooms.
- The corner of a rectangle is a random tile of the room. Its width is half the
  distance from there to the far side of the room, plus a random number from -4
  to 3, and its length down the map follows the same rule. About two in three
  rectangles come out at zero or less, more in small rooms, and change nothing.
  That is why so many rooms are flat.
- One draw for the whole room, with equal chance, decides whether it is a room of
  hills or of hollows. In a room of hills each rectangle has a chance of 7 in 8 to
  raise the floor and of 1 in 8 to lower it. In a room of hollows it is the reverse.
- Where rectangles overlap, their steps add up. The limits are 3 steps above and
  6 steps below the level of the room.

About 1 room in 32 also gets a grid of pillars: on every second tile of every
second row stands a solid block that nobody can walk through. It looks different
from floor to floor, for example a rock, a bush or a carved column, and reaches up
to 3 steps above the floor. The stored height of such a tile is 3 steps lower than
the floor, because the model is measured from there.

The room is drawn again until all its open tiles can be reached with moves that
change the height by one step at most.

**Corridors.** A corridor starts at the height of the doorway in one room and
ends at the height of the doorway in the other, so a rectangle beside the door
counts too. A doorway tile is one step lower than the room tile beside it when
that tile is an odd number of steps above or below the level of the room. The generator
divides the difference by the number of tiles on the way, adds that share at each
tile and rounds down to a whole step. The steps are therefore spread evenly over
the way. When there are more steps than tiles, the whole floor is drawn again.

A corridor can end on an earlier corridor and then takes its height there. It can
also cross one. If the two heights differ by one step at most, the later corridor
writes its own height into the shared tiles, which can leave a single odd step.
If they differ by more, the whole floor is drawn again.

A corridor is two tiles wide, and each of its two lanes counts its own steps. At a
bend one lane is longer than the other, so the lanes can change level at different
places, and one can overwrite a tile of the other. This is the second cause of odd
steps in corridors.

Measured on 1,000 finished floors from random seeds that the game's own floor
builder made (floors 3, 10, 20, 30 and 39 of the tower, with 6,583 rooms):

| Tiles in rooms, against the level of the room | Share |
|---|---|
| 2 or more steps lower | 0.4 % |
| 1 step lower | 6.6 % |
| On the level | 84.6 % |
| 1 step higher | 7.8 % |
| 2 or 3 steps higher | 0.6 % |

Tiles with a pillar are not in the table. About 39 % of the rooms had no raised or
lowered floor tile. Of all pairs of corridor tiles that lie side by side, 95 % had the
same height and 5 % differed by one step.

## Monster tables and spawning

Verified by reading `load_floor_spawn_tables`, `choose_floor_layout_and_load_encounters`
and [`spawn_floor_monster_from_table`](../../../src/dungeon/item/spawn_floor_monster_from_table.c).
The floor resource at index `floor + 0x3f5e` supplies 32 bytes copied into
`monster_spawn_table`, 32 bytes copied into `floor_species_pool`, and a terrain
variant byte at resource +0x40. The ordinary spawn table is consumed as 16
two-byte species/level pairs. The species pool is also used for eggs.
The loader proves the format and floor-indexed resource selection, not a
decoded species list for every floor.

The spawn routine returns when the suppress-spawn floor flag is set or the
live monster count reaches 32. It makes at most 16 tile attempts, requiring
an active room. Mode zero also requires Manhattan distance at least 33 from
the player. Modes below two choose table index `random & 15`; later modes
address a specific pair and take a separate cleanup path. A species-zero
entry returns without spawning. Successful ordinary spawns initialize stats,
seed EXP from the requested level and repeatedly raise the actor against the
following threshold, then choose a held/drop item when no item is already set.

The second-tower setup has special table construction. Some groups cap
`floor + (random & 1)` at 99, but the last two groups do not. On floor 99 they
can request level 100 and leave the capped leveling loop running:
[B016S](../../BUGS.md#spawning-monsters-past-level-99).

[`select_dungeon_spawn_tile`](../../../src/dungeon/actor/entity_spawn_load.c)
tries up to 256 random room tiles, filtering tile mask `0xf720`, then scans the
interior coordinates 1..62. If neither path succeeds it can retain valid
input coordinates or fall back to (1,1). This fallback is another reason not
to infer that every caller receives a newly proven free tile.

## Item counts and trap population

Verified by reading `populate_floor_item_records` and
`restore_spawns_and_place_floor_traps` in
[`spawn.c`](../../../src/dungeon/level/spawn.c).
The item array holds 64 entries. For one room, ordinary population uses a
slot limit of `8 + (random & 7)`; otherwise it uses
`floor(room_count / 2) + (random & 3)`. Existing records, special placements,
overrides and category-14 drops make this different from a guaranteed final
number of visible items. Item kinds/rarity are detailed in [Items](items.md).

Trap setup first restores saved kind-19 monster records, then populates
kind-21 trap records. For one room the ordinary trap slot limit is
`4 + (random & 3)`; otherwise `room_count / 2 + (random & 3)`, capped at 32.
Its initial budget is `floor_number / 2 + (random & 63)`, with another
`random & 15` added per ordinary candidate. A candidate trap ID comes from
1..19, excludes rarity field 3, and costs `4 + 4*rarity_field`. IDs 15 and
16 also require a tested floor flag. Accepted entries select a spawn tile,
set the object occupancy flag and prepare height/display state. Loaded trap
records take their own branch and need not obey the new-candidate budget.

Verified by reading `place_room_trap_records` in
[`generate.c`](../../../src/dungeon/level/generate.c).
A trap room instead starts at index
`min(28, floor(room_area/8) + (random & 7))` and scans **through zero**.
Thus its maximum is 29 attempted slots, not 28 guaranteed traps. Each attempt
can fail its tile or rarity checks. A room-wide zero roll on `random & 255`
forces trap ID 7; other rolls choose IDs 1..19 and reject rarity field 3.
These writes do not preserve preexisting slots, including the reserved
floor-31 encounter: [B020](../../BUGS.md#special-encounter-and-item-records-overwritten).
The [item-room special suppression](../../BUGS.md#special-encounter-and-item-records-overwritten)
is another ordering effect, separate from the rarity selector.
