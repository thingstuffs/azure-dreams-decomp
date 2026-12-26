#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/service.h"
#include "shared/town_root.h"



// Invoke the town callback twice with command 0x2B, passing 0x9000 then zero.
void run_scene_service_310_twice(void)
{
    town_scene_root->services->tw_sd_sq_ld_call_sub(
        0x2B, 0x200, 0x9000);
    town_scene_root->services->tw_sd_sq_ld_call_sub(
        0x2B, 0x200, 0);
}
