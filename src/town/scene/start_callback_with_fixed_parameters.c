#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"

s32 start_callback_with_fixed_parameters(void) {
    town_scene_root->services->tw_sd_sq_ld_call_sub(0x26, 0x200, 0x9000);
    return 1;
}
