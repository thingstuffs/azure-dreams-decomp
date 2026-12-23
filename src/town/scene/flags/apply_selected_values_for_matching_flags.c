#include "town/scene/entry_flag_queries.h"
#include "town/scene/flags/home_pattern_data.h"
#include "common.h"
#include "town/map/variant_data.h"
#include "shared/record_ptrs.h"
#include "town/scene/flags.h"
#include "shared/town_root.h"
#include "town/player/state.h"

/* Applies selected values to entries whose condition checks match their flags. */
void apply_selected_values_for_matching_flags(void) {
    s8 **value_tables = scene_flag_matched_value_tables;
    s8 *selected_values = value_tables[town_scene_root->services->callback_2D4(0)];
    s32 entry_index;

    for (entry_index = 0; (scene_flag_matched_spawn_entries[entry_index].flags & 0xC0) != 0x80; entry_index++) {
        if (!(scene_flag_matched_spawn_entries[entry_index].flags & 1)) {
            if (get_script_flag_mask((u16)scene_flag_matched_spawn_entries[entry_index].bitmap_bit) == 0) {
                continue;
            }
        } else if (get_script_flag_mask((u16)scene_flag_matched_spawn_entries[entry_index].bitmap_bit) == 1) {
            continue;
        }
        town_scene_root->services->callback_304(scene_flag_matched_value_ids[entry_index], selected_values[entry_index]);
    }
}
