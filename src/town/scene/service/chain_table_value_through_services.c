#include "common.h"
#include "town/scene/service/selected_building_data.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"
#include "town/data.h"

/* Stores the selected table value, chains the state's callbacks on the shared buffer and returns the map result. */
s32 chain_table_value_through_services(void) {
    u8 selected_value;
    u8 *value_table;
    TownResourceContext **state_slot;

    value_table = carpenter_row_building_ids;
    selected_value = value_table[carpenter_cached_row_index * 4];
    state_slot = &town_scene_root;
    carpenter_selected_building_id = (s32)selected_value;
    return (*state_slot)->services->town_map_set(scene_service_arguments, (*state_slot)->services->CheckBuildBuildingLandNo(selected_value, scene_service_arguments));
}
