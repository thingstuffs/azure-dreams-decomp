#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"



/* Invoke the system object callback with 0x25 and 0x200. */
s32 invoke_system_callback_25(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    return town_scene_root->services->tw_sd_sq_ld_call(0x25, 0x200);
}
