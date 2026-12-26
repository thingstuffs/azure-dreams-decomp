#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player.h"




/* Invoke the callback at offset 0x30C with value 0x9000. */
s32 invoke_callback_30_c_9000(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    return town_scene_root->services->town_sd_sq_callagain_sub(0x9000);
}
