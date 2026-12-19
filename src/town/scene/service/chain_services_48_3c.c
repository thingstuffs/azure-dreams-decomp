#include "common.h"
#include "town/scene/service/selected_building_data.h"
#include "shared/record_ptrs.h"
#include "town/scene/service.h"
#include "town/data.h"
#include "shared/town_root.h"


typedef struct S_func_8065C250_2 {
    u8 pad_00[0x48];
    /* The saved building ID is reloaded as a full word for this call. */
    s32 (*check_building_land)(s32, s32 *);
} S_func_8065C250_2;

// Calls two callbacks with shared arguments, passing the first callback's result to the second, and returns the second's.
s32 chain_services_48_3c(void) {
    s32 *sharedArguments = scene_service_arguments;
    s32 callbackResult;

    callbackResult = ((S_func_8065C250_2 *)town_scene_root->services)->check_building_land(carpenter_selected_building_id,
        sharedArguments);
    return town_scene_root->services->town_map_set(sharedArguments, callbackResult);
}
