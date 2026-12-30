# Town: scenes, people, buildings and shops

[Guide index](README.md) · [Engine services](engine.md)

Town behavior is visible in script-facing functions such as
[`select_next_dialogue_line`](../../src/town/scene/player_home/dialogue/select_next_dialogue_line.c),
which tests progress flags and state before returning a text pointer, and
[`CheckBuildBuildingLand`](../../src/town/map/check_build_building_land.c),
which checks building assignments and land attributes. These are useful
starting points for connecting town interactions to the data they inspect.

## Folder map

| Folder under `src/town/` | Feature and implementation to follow |
| --- | --- |
| `map/` | Building/map state: [`CheckBuildBuildingLand`](../../src/town/map/check_build_building_land.c) and [`BuildLandBuilding`](../../src/town/map/build_land_building.c), which records the building ordered for a lot |
| `scene/` | Routines of the scene programs, in one folder for each place ([list below](#the-folders-of-the-scenes)): [`select_next_dialogue_line`](../../src/town/scene/player_home/dialogue/select_next_dialogue_line.c), [`has_money_at_least`](../../src/town/scene/pool/has_money_at_least.c) |
| `person/` | Actor lookup and behavior: [`anyone_now_pos_get`](../../src/town/person/anyone_now_pos_get.c) reads an indexed object's position into script variables |
| `player/` | Input and interaction: [`update_actor_input_and_interaction`](../../src/town/player/input/update_actor_input_and_interaction.c) combines motion/collision work with action dispatch |
| `shop/` | Shops, item menus and storage: [`has_room_for_shop_item`](../../src/town/shop/has_room_for_shop_item.c) tells whether one more item can be bought |
| `menu/` | Catalog UI: [`handle_catalog_grid_input`](../../src/town/menu/input/handle_catalog_grid_input.c) handles selection and exit actions |
| `minigame/` | Separate game controllers; [`create_mole_minigame`](../../src/town/minigame/mole/initialize_mole_minigame.c) initializes state and linked display objects |
| `event/` | Action/object helpers, such as [`position_carried_object_and_dispatch`](../../src/town/event/object/position_carried_object_and_dispatch.c) |
| `system/` | Shared town support; [`refresh_active_slot_snapshots`](../../src/town/system/refresh_familiar_snapshots.c) refills the HP and MP of the familiars that stay in town |
| `devkit/` | Retained diagnostic paths; [`dev_report_kind_mode_sno`](../../src/town/devkit/dev_report_kind_mode_sno.c) prints the kind, the shop selection and the selected shop row |

The `animation`, `motion`, `object`, `position`, `state` and other feature
subfolders narrow these groups. Use the owning
[`include/town/`](../../include/town/) headers and
[town row index](../../src/town/INDEX.md) to follow an individual callback.

## The folders of the scenes

The town loads one scene program for each building or outing. A routine under
`src/town/scene/` stands in the folder of the place whose program holds it. A
large folder keeps subfolders by subject (`dialogue/`, `flags/`, `object/` and
others). A place whose number is known but not its resident has the number as
its name.

| Folder under `src/town/scene/` | Place |
| --- | --- |
| `library_of_scenes/` | Linked into nearly every scene program: object sets, event tables, the scene's start |
| `common/` | In the programs of several places, without one owner |
| `outside/` | The town itself, between the buildings |
| `player_home/`, `monster_hut/` | Koh's home with its rooms, and the hut of the monsters |
| `unloaded_home/` | Two further programs with rooms of the home; nothing that loads them was found |
| `opening/` | The opening: the choice of the name, the birth, the childhood scene |
| `library/`, `museum/`, `theater/` | The buildings of these names |
| `casino/`, `gym/`, `bowling/`, `pool/` | The buildings of these names |
| `monster_bash/` | The building with the mole and tako games |
| `race_track/`, `stable/` | The monster race and the stable of the racing monsters |
| `restaurant/`, `bar/` | The restaurant and the bar |
| `hospital/`, `temple/` | Each with the programs of its two stages |
| `carpenter/`, `monster_shop/`, `weapon_shop/`, `general_store/`, `fortune_teller/` | The shops and services |
| `cherrl_house/`, `nico_house/`, `mansion/` | The homes of Cherrl and Nico, and the mansion; its text says that Ghosh and Selfi are out |
| `uncle_house/`, `aunt_house/`, `grandpa_house/`, `jacof_house/`, `pop_house/` | The homes of these persons |
| `house_29/` | The house with number 29; its list of persons is empty, so the resident is not known |
| `houses/` | In several of the small houses and in no other program |
| `outing/` | Two street scenes with placed persons: Cherrl and Ghosh; Vivian, Ghosh and Mia |
| `draft/` | Programs of an earlier state. `S_flgtst` was made to start [one of them](unused-content.md#draft-scenes-and-test-programs), which cannot work in the released game. One other has a load record, but its use is not known; for the rest no load record was found |

Routines of the resident program, which stays loaded, are not in `scene/`:
those that a script calls by number stand in `src/town/script/`, those that set
up one person in `src/town/person/`, collision and resource lists in
`src/town/system/collision/` and `src/town/system/resource/`, and what belongs
to the development tools in `src/town/devkit/`.

## State and a reading route

[`TownResourceContext`](../../include/shared/resident_resources.h), reached through the
`town_scene_root` pointer ([record_ptrs.h](../../include/shared/record_ptrs.h)), contains service and state pointers typed as
[`TownServiceTable`](../../include/shared/town_services.h) and
[`GameState`](../../include/shared/game_state.h). Those headers document
observed fields; many remain unknown. In
[`has_money_at_least`](../../src/town/scene/pool/has_money_at_least.c), follow
`town_scene_root->town_state->town_money` (the word at +0x2D5C); in
[`select_next_dialogue_line`](../../src/town/scene/player_home/dialogue/select_next_dialogue_line.c),
compare the tested flags from [`script_symbols.h`](../../include/script_symbols.h)
with [`TownEventState`](../../include/shared/town_event_state.h).

For an actor, read
[`anyone_now_pos_get`](../../src/town/person/anyone_now_pos_get.c) alongside
[`ObjectIndexSlot`](../../include/shared/object_index_slots.h) and the
[object callback mechanism](../../src/engine/node/run_active_node_callbacks.c).
It loads the node's +0x08 position pointer; that is separate from the actor
body, as described by [the shared record types](../../include/shared/entity.h).

## Loading town resources

The shared scene loader
[`load_scene_resource_group`](../../src/engine/scene/load_scene_resource_group.c)
reads the files of the selected group when the group changes, and waits until they are read. A town-specific reservation layer lives in
[`dungeon/level/townload.c`](../../src/dungeon/level/townload.c):
`reserve_twch_load` selects entries in `town_resource_queue`, and
`load_reserved_slot_resources` walks 15 slots, calling `file_load_com` for
nonzero entries from `town_resource_descriptors`. Its physical location is
another reason to distinguish source folders from game features.

[`file_load_com`](../../src/engine/scene/file_load_com.c) performs the CD read
and dispatches image-load commands; scene function lists are handled by
[`run_dispatch_entry_callbacks`](../../src/engine/resource/run_dispatch_entry_callbacks.c).
Follow a reservation to its descriptor and callback before identifying a
specific loaded scene. No reachability claim is implied for all devkit helpers.
