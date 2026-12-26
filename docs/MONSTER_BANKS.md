# The common text of the monster banks

Each of the 45 ordinary monsters has seven banks in `DUNGEON.BIN`, one for each
load slot. The banks of different monsters hold many of the same routines. This
page says how far that goes, what it suggests about the original source, and why
the source tree is as it is.

"The same code" below means equal instructions, leaving out only call targets
and the two halves of addresses.

## What the disc shows

**One order.** In one bank of each monster, 877 of the 1,570 routines told apart
have code that stands in the banks of three or more monsters: 49 different
pieces of code. Of the 838 pairs of these that meet in a bank, 765 always stand
in the same order. Most of the exceptions are in Pulunpa, Nyuel, Volcano and
Troll. The monster's own routines, such as its attack, spell and defeat, stand
between the common ones at fixed places.

**Two versions.** Five of the common routines exist in two versions. No bank has
both versions of any of them.

| Routine | First version | Monsters | Second version | Monsters |
|---|---|---:|---|---:|
| End of a fall | `finish_monster_fall`, tests for `> 0` | 23 | `finish_monster_fall_on_nonzero`, tests for `!= 0` | 21 |
| Sleep | `update_sleeping_monster`, clears `ACTOR_ASLEEP` at the end | 10 | `update_sleeping_monster_without_clearing_asleep` | 9 |
| Out of MP | `wait_for_monster_mp` | 17 | `update_actor_directional_animation` | 10 |
| Walk to a tile | `walk_actor_to_tile_and_reset_height`, also resets the height on fast turns | 14 | `walk_monster_to_tile_and_reset_height` | 13 |
| Update of each frame | `update_monster_motion_and_facing` | 15 | `update_entity_callbacks_and_floor_motion` | 7 |

A monster that is in neither column of a row has a routine of its own there. The
counts are of the ordinary monsters.

**Two groups.** The end of the fall sorts the monsters, and the other four rows
agree with it in every case but Pulunpa:

- **First version (23):** Arachne, Ashra, Battnel, Dragon, Dreamin, Flame,
  Garuda, Griffon, Grineut, Ifrit, Kid, Killer, Kraken, Mandara, Maximum,
  Naplass, Picket, Stealth, Tyrant, Unicorn, Univern, Viper, Zu.
- **Second version (21):** Baloon, Barong, Block, Blume, Clown, Cyclone, Death,
  Glacier, Golem, Hikewne, Kewne, Manoeva, Metal, Noise, Nyuel, Saber, Snowman,
  Troll, U-Boat, Volcano, Weadog. The banks of Beldo, the large Beldo and Ghosh
  and a second set of Kewne banks have this version too.
- **Pulunpa** has neither version of the fall. It has the sleep routine of the
  first group and the walk of the second.

All seven banks of each monster agree. This was read from the bytes of the
container for the ten routines of the table, without the link lists.

## What is inferred

- **The banks come from a common text.** The fixed order and the equal code leave
  little room for anything else.
- **That text existed in two versions.** Five independent routines divide the
  monsters in the same way. Which version is older is not known.
- **The text was probably a template that was copied for each monster and then
  edited.** The monster's own routines stand inside the common order, a few
  monsters have another order, and Pulunpa mixes both versions. The disc cannot
  exclude that parts were included from a shared file.

## What follows for the source tree

- A routine that several monsters share has a neutral name that says what it
  does. Its comment or the link lists say where it stands.
- Where a bank is reconstructed as one file, the file keeps its own text of the
  common routines. Its code is contiguous on the disc, and taking the common
  routines out would cut it into many small files.
- Where routines are reconstructed one by one, a single source serves all banks
  through [link lists](LINK_LISTS.md).
- The two versions stay two routines, even where they do the same thing, because
  their instructions differ.
