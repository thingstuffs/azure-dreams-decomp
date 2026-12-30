#include "common.h"
#include "town/scene/service/selected_building_data.h"
#include "shared/record_ptrs.h"
#include "town/scene/service.h"
#include "town/data.h"
#include "shared/town_root.h"

// Calls two callbacks with shared arguments, passing the first callback's result to the second, and returns the second's.
s32 set_town_map_for_selected_building(void) {
    s32 slot_count;

    slot_count = town_scene_root->services->CheckBuildBuildingLandNo(carpenter_selected_building_id,
                                                                     scene_service_arguments);
    return town_scene_root->services->town_map_set(scene_service_arguments, slot_count);
}
