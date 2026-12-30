#include "town/scene/home_value_records.h"
#include "town/scene/home_spawn_data.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/record_actions.h"
#include "town/data.h"

/* Fill the scene record list's positions and facings for the current case, turning the first callback ID 11 into 10
 * if a stored value check gives 0. */
TownSpawnEntry *fill_spawn_records_and_adjust_callback(void) {
    s32 index;
    TownSpawnOffset **offset_tables = home_record_list_spawn_offsets;
    u8 **facing_tables = home_record_list_facing_indices;
    TownSpawnOffset *offsets;
    u8 *facing_indices;

    offsets = offset_tables[town_scene_root->services->get_player_homerank(0)];
    index = 0;
    facing_indices = facing_tables[town_scene_root->services->get_player_homerank(index)];
    for (; (scene_record_list[index].flags & TOWN_SPAWN_END_MASK) != TOWN_SPAWN_LIST_END; index++) {
        copy_spawn_xy_offsets(&scene_record_list[index], &offsets[index]);
        scene_record_list[index].facing_index = facing_indices[index];
    }
    for (index = 0; (scene_record_list[index].flags & TOWN_SPAWN_END_MASK) != TOWN_SPAWN_LIST_END; index++) {
        if (scene_record_list[index].callback.word == 11) {
            if (is_scene_event_flag_set_d() == 0) {
                scene_record_list[index].callback.word = 10;
            }
            break;
        }
    }
    return scene_record_list;
}
