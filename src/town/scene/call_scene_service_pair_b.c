#include "common.h"
#include "town/scene/record_services.h"
#include "shared/record_ptrs.h"
#include "town.h"
#include "shared/town_root.h"
/* Call the scene object's 0x238 method with (0x11, 0x200). */
void call_scene_service_pair_b(void)
{
    TownResourceContext *scene_root;
    scene_root = town_scene_root;
    scene_root->services->tw_sd_sq_ld_call(0x11, 0x200);
}
