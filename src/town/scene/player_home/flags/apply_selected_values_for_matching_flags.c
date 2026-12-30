#include "town/scene/entry_flag_queries.h"
#include "town/scene/flags/home_pattern_data.h"
#include "common.h"
#include "town/map/variant_data.h"
#include "shared/record_ptrs.h"
#include "town/scene/flags.h"
#include "shared/town_root.h"
#include "town/player/state.h"

/* Sends the current case's value to trget_psn_ang_set for each listed entry whose flag allows it. */
void apply_selected_values_for_matching_flags(void) {
    s8 **value_tables = scene_flag_matched_value_tables;
    s8 *selected_values = value_tables[town_scene_root->services->get_player_homerank(0)];
    s32 entry_index;

    for (entry_index = 0;
         (scene_flag_matched_spawn_entries[entry_index].flags & TOWN_SPAWN_END_MASK) != TOWN_SPAWN_LIST_END;
         entry_index++) {
        if (!(scene_flag_matched_spawn_entries[entry_index].flags & TOWN_SPAWN_WHILE_CLEAR)) {
            if (get_script_flag_mask((u16)scene_flag_matched_spawn_entries[entry_index].bitmap_bit) == 0) {
                continue;
            }
        } else if (get_script_flag_mask((u16)scene_flag_matched_spawn_entries[entry_index].bitmap_bit) == 1) {
            continue;
        }
        town_scene_root->services->trget_psn_ang_set(scene_flag_matched_value_ids[entry_index],
                                                     selected_values[entry_index]);
    }
}
