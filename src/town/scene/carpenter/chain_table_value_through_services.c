#include "common.h"
#include "town/scene/service/selected_building_data.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"
#include "town/data.h"

/* Keeps the building of the selected row and gives the lots that can take it to town_map_set, whose result it
 * returns. */
s32 select_carpenter_building_and_set_town_map(void) {
    u8 selected_value;
    u8 *value_table;
    TownResourceContext **state_slot;

    value_table = carpenter_row_building_ids;
    selected_value = value_table[carpenter_cached_row_index * 4];
    state_slot = &town_scene_root;
    carpenter_selected_building_id = selected_value;
    return (*state_slot)->services->town_map_set(scene_service_arguments, (*state_slot)->services->CheckBuildBuildingLandNo(selected_value, scene_service_arguments));
}
