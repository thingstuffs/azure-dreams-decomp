#include "common.h"
#include "town/scene/record_services.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town.h"
/* Call the town service tw_sd_sq_ld_call with 0x11 and 0x200. */
void load_weapon_shop_sound_sequence_11(void)
{
    town_scene_root->services->tw_sd_sq_ld_call(0x11, 0x200);
}
