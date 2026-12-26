#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/service.h"
#include "shared/town_root.h"
/* Call the scene object's 0x214, 0x20C and 0x228 methods with 0. */
void reset_town_camera_chase(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3)
{
    town_scene_root->services->tcame_return(0);
    town_scene_root->services->tcame_chase2_set(0);
    town_scene_root->services->tcame_chase_fix_reset(0);
}
