#include "common.h"
#include "town/scene/record_services.h"
#include "shared/record_ptrs.h"
#include "town.h"
#include "shared/town_root.h"
void load_scene_sound_sequence_11(void)
{
    TownResourceContext *scene_root;
    scene_root = town_scene_root;
    scene_root->services->tw_sd_sq_ld_call(0x11, 0x200);
}
