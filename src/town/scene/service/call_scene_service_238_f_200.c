#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

/* Run town service callback 0x238 with (0xF, 0x200). */
void call_scene_service_238_f_200(void) {
    town_scene_root->services->tw_sd_sq_ld_call(0xF, 0x200);
}
