#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/event.h"

void invoke_scene_method_event_11(void) {
    town_scene_root->services->tw_sd_sq_ld_call(0x11, 0x200);
}
