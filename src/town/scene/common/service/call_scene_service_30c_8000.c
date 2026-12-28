#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

s32 call_scene_service_30c_8000(void) {
    return town_scene_root->services->town_sd_sq_callagain_sub(0x8000);
}
