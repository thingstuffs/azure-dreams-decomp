#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/service.h"
#include "shared/town_root.h"
/* Call the scene object's 0x214, 0x20C and 0x228 methods with 0. */
void reset_town_camera_chase(void)
{
    town_scene_root->services->callback_214(0);
    town_scene_root->services->callback_20C(0);
    town_scene_root->services->tcame_chase_fix_reset(0);
}
