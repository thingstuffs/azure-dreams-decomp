/* Finds the range group containing a value and checks values against the current town range table. */
/* inferred-strong range_group_checks_g00652; joins CL:town/func_800C4508; no crossing cuts. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800C4508. */
#include "slus/map_state.h"
#include "town/map/range_group_checks_g00652.h"
#include "town/map.h"

/* Returns the first range group containing value as a one-based index, or zero if none. */
s32 find_containing_range_group(s32 value, s16 **range_groups)
{
    s32 group_index;
    s32 range_index;

    for (group_index = 0; range_groups[group_index] != 0; group_index++) {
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
    return find_containing_range_group(value, (s16 **)&town_map_cell_range_groups);
}

/* Checks a masked value against the table selected by the current state. */
s32 check_masked_value_in_current_range(s32 value) {
    s32 result;

    value &= 0x3FFF;
    if (map_runtime_state.scene_selector != 0xC) {
        return find_containing_range_group(value, (s16 * *)(&default_terrain_height_range_groups));
    }
    if (map_runtime_state.map_index == 0xD) {
        if (find_containing_range_group(value, (s16 * *)(&town_map_13_height_range_groups)) != 0) {
            return 6;
        }
    } else if (map_runtime_state.map_index == 0x2A) {
        if (find_containing_range_group(value, (s16 * *)(&town_map_42_height_range_groups)) != 0) {
            return 7;
        }
    }
    result = 0;
    return result;
}
