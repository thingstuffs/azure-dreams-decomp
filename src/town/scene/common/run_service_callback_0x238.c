#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

void run_service_callback_0x238(void) {
    town_scene_root->services->tw_sd_sq_ld_call(0x11, 0x200);
}
