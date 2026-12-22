#include "common.h"
#include "town/scene/service/selected_building_data.h"
#include "shared/record_ptrs.h"
#include "town/scene/service.h"
#include "town/data.h"
#include "shared/town_root.h"

// Calls two callbacks with shared arguments, passing the first callback's result to the second, and returns the second's.
s32 chain_services_48_3c(void) {
    s32 callbackResult;

    /* The slot is called here with the whole word of the building number. */
    callbackResult = ((s32 (*)(s32, s32 *))town_scene_root->services->CheckBuildBuildingLandNo)(carpenter_selected_building_id,
        scene_service_arguments);
    return town_scene_root->services->town_map_set(scene_service_arguments, callbackResult);
}
