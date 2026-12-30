/* Finds the range group containing a value and checks values against the current town range table. */
#include "slus/map_state.h"
#include "town/map/cell_model_range_groups.h"
#include "town/map.h"

/* Returns the first range group containing value as a one-based index, or zero if none. */
s32 find_containing_range_group(s32 value, s16 **range_groups) {
    s32 group_index;
    s32 range_index;

    for (group_index = 0; range_groups[group_index] != NULL; group_index++) {
        for (range_index = 0; range_groups[group_index][range_index * 2] != -1; range_index++) {
            if (value >= range_groups[group_index][range_index * 2] &&
                range_groups[group_index][range_index * 2 + 1] >= value) {
                return group_index + 1;
            }
        }
    }
    return 0;
}

/* Return the group containing value in the shared range table. */
s32 find_shared_range_group(s32 value) {
    return find_containing_range_group(value, town_map_cell_range_groups);
}

/* Returns the height range group of a map cell's model: from the default table outside SCENE_PLACE; there 6 for the
 * models listed for map 13, 7 for those of map 42, else 0. */
s32 get_cell_height_limit_group(u16 map_cell) {
    map_cell &= TOWN_CELL_MODEL_MASK;
    if (map_runtime_state.scene_selector != SCENE_PLACE) {
        return find_containing_range_group(map_cell, default_terrain_height_range_groups);
    }
    if (map_runtime_state.map_index == 0xD) {
        if (find_containing_range_group(map_cell, town_map_13_height_range_groups) != 0) {
            return 6;
        }
    } else if (map_runtime_state.map_index == 0x2A) {
        if (find_containing_range_group(map_cell, town_map_42_height_range_groups) != 0) {
            return 7;
        }
    }
    return 0;
}
