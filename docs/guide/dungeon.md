# Dungeon: floors, actors and monster actions

[Guide index](README.md) · [Engine objects](engine.md)

Start with [`initialize_dungeon_floor_state`](../../src/dungeon/level/setup.c):
it initializes records, clears the list of loaded monster banks, chooses or
restores the floor and prepares resources. The monster tables of a story floor
come later, from [`load_floor_spawn_tables`](../../src/dungeon/level/generate.c);
the second tower draws its own. Then compare
[`update_sleeping_actor`](../../src/dungeon/monster/frog/update_sleeping_actor.c),
whose state switch advances actor actions and directional animation. Together
they connect floor setup to the per-actor update path without assuming that a
filename is itself a runtime entry point.

## Folder map

| Folder under `src/dungeon/` | Feature and concrete implementation |
| --- | --- |
| `level/` | [`initialize_map_and_build_dungeon_floor`, `initialize_dungeon_floor_state`](../../src/dungeon/level/setup.c); [`clear_generation_cell_grid`, `mask_generation_cell_rect`, `load_floor_spawn_tables`](../../src/dungeon/level/generate.c) |
| `actor/` | Shared actor actions and status: [`spend_actor_mp`](../../src/dungeon/actor/spend_actor_mp.c) |
| `player/` | Player/familiar commands: [`begin_familiar_summoning`](../../src/dungeon/player/begin_familiar_summoning.c) sets action state and searches for a valid nearby position |
| `monster/<name>/` | Monster-specific action callbacks; [`start_kewne_attack_action`](../../src/dungeon/monster/kewne/start_kewne_attack_action.c) selects animation and prepares a directional attack |
| `item/` | Item-action dispatch, e.g. [`use_wind_crystal_to_return`](../../src/dungeon/item/use_wind_crystal_to_return.c), whose branches distinguish target kinds and actor state |
| `spell/` | The spells, a file or a folder for a spell or a group of spells, e.g. [`transform_and_queue_mesh_primitives`](../../src/dungeon/spell/deowall.c) |
| `effect/` | Visual effects that no single spell owns, e.g. [`create_actor_value_popup`](../../src/dungeon/effect/create_actor_value_popup.c) |
| `menu/` | Dungeon menus; start by following [`process_dungeon_menu_selection`](../../src/dungeon/player/process_dungeon_menu_selection.c) into the selected handlers |
| `system/` | Supporting routines; [`read_cd_and_reset_spell_selector`](../../src/dungeon/system/menu_and_floor_cd_reads.c) is a small CD-control example |

The `motion`, `position`, `object`, `state`, `mesh`, `particle` and other
subfolders separate those kinds of work. Use the
[dungeon row index](../../src/dungeon/INDEX.md) for row membership and the
[source resolver](../LAYOUT.md#find-the-file-of-a-row) for merged files and shared homes.
[`update_zu_bark_slot_f.c`](../../src/dungeon/monster/zu/update_zu_bark_slot_f.c) is a second copy
of the bark of Zu; only the symbols it refers to differ.
For the variants and load slots of the monsters see
[Monster banks](../MONSTER_BANKS.md); a directory name alone
does not establish a species-to-bank mapping.

## Records worth opening first

[`GameWork.map` / `MapGrid`](../../include/shared/game_work.h) describe map
cell pointers, dimension shifts, masks and spans.
[`mask_generation_cell_rect`](../../src/dungeon/level/generate.c) shows indexing
as `x + (y << shiftX)`; the generation grid uses six-byte cells.
[`DungeonGlobalStatus`](../../include/shared/dungeon_status.h) holds action and
movement counts, active actor, monster spawn table and turn counter.

The actor body is [`ActorRecord`](../../include/shared/entity.h); position and
sprite records are separate [`ObjectPosition`](../../include/shared/entity.h)
and [`SpriteFrameState`](../../include/shared/sprite_frame_state.h).
[`update_sleeping_actor`](../../src/dungeon/monster/frog/update_sleeping_actor.c)
accepts both sprite and actor pointers and uses view angle plus actor facing
for animation selection. The player extends the actor prefix as `PlayerRecord`.
Actor MP is stored at +0x24/+0x25 and capped by +0x66; compare
[`spend_actor_mp`](../../src/dungeon/actor/spend_actor_mp.c) with
[`feed_actor_restore_mp`](../../src/dungeon/actor/feed_actor_restore_mp.c).
Why these are separate records is told in
[decision 73](../DECISIONS.md).

## One turn

The tower waits for Koh. Read
[`update_player_and_actor_turns`](../../src/dungeon/player/update_player_and_actor_turns.c)
from the test that nothing is pending any more:

1. **The turn is counted.**
   [`tick_monster_spawn_timer`](../../src/dungeon/item/tick_monster_spawn_timer.c)
   may bring a new monster: the first within 16 turns on a new floor, later ones every
   33 to 64 turns. HP come back: the maximum HP is
   added to a counter, and each time the counter passes 256 Koh gains one point. So
   more maximum HP heals faster. Familiars outside heal in the same way as long as
   they have MP. Statuses run down.
2. **Koh does one thing:** a step, a blow, an item, or waiting.
3. **Everybody else gets a share of actions,** `turn_speed * turn_scale / 256`, where
   256 is one action; what is left over is kept
   ([`advance_actor_turn_fraction`](../../src/dungeon/level/tile.c)). The speed status
   does not give Koh more turns. It changes `turn_scale`: when Koh is fast, all the
   others get half, when Koh is slow, double.
4. **All choose, then act.** Steps are walked together; blows and spells run one after
   the other.

When Koh takes [a level step](../../src/dungeon/player/motion/try_move_player.c), all get
their share at its first moment. With
[a blow](../../src/dungeon/player/position/begin_front_tile_attack.c) the familiars get
theirs at the start and [the monsters at the end](../../src/dungeon/effect/advance_actor_attack_sequence.c).

**Fast turns** leave out the pictures between the steps. Walking, waiting and sleeping
do so while Circle is held, a blow does so by itself, and both only while no waking
enemy with MP is within four tiles
([`check_fast_turn_allowed`](../../src/dungeon/system/util.c)).

**A guard against hanging.** When something is pending and nothing changes for 901
updates, about half a minute, the turn routine drops everything it was waiting for
and goes on.

## Floor and resource loading

[`reset_dungeon_runtime_state`](../../src/dungeon/level/setup.c) conditionally
loads a set of file descriptors and a sprite bundle.
For a recorded demo (dispatch entries from `0x12` up)
`initialize_dungeon_floor_state` reads 12 sectors of saved state into
`GAME_STATE` and sets the demo and playback flags.
[`load_floor_spawn_tables`](../../src/dungeon/level/generate.c) reads a resource
into `dungeon_resource_buffer`, copies two 32-byte table blocks and records a track variant.
These are distinct resource operations; they are not evidence that every bank
contains a whole floor.

The outer scene read mechanism is
[`load_scene_resource_group`](../../src/engine/scene/load_scene_resource_group.c);
file commands go through [`file_load_com`](../../src/engine/scene/file_load_com.c).
[BUILD.md](../BUILD.md) distinguishes dungeon bank/load images from extra
recipe/placement checks. Matching a diagnostic layout proves its bytes, not
when that layout is active during play.
