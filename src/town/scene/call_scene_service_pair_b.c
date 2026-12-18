#include "common.h"
#include "town/scene/record_services.h"
#include "shared/record_ptrs.h"
#include "town.h"
#include "shared/town_root.h"
/* Call the scene object's 0x238 method with (0x11, 0x200). */
void call_scene_service_pair_b(void)
{
    Rec_D_80016000 *scene_root;
    scene_root = town_scene_root;
    scene_root->services->callback_238(0x11, 0x200);
}
