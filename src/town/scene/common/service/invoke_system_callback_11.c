#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

s32 invoke_system_callback_11(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    return town_scene_root->services->tw_sd_sq_ld_call(0x11, 0x200);
}
