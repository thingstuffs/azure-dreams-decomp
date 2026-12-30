#include "common.h"
#include "town/scene/service/selected_building_data.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"
#include "town/data.h"

/* Keeps the building of the selected row and gives the lots that can take it to town_map_set, whose result it
 * returns. */
s32 select_carpenter_building_and_set_town_map(void) {
    u8 building_id;
    u8 *building_ids;
    TownResourceContext **root_ptr;

    building_ids = carpenter_row_building_ids;
    building_id = building_ids[carpenter_cached_row_index * 4];
    root_ptr = &town_scene_root;
    carpenter_selected_building_id = building_id;
    return (*root_ptr)->services->town_map_set(
        scene_service_arguments, (*root_ptr)->services->CheckBuildBuildingLandNo(building_id, scene_service_arguments));
}
