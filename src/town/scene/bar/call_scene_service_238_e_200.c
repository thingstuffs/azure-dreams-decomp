#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

void load_bar_sound_sequence_e(void) {
    town_scene_root->services->tw_sd_sq_ld_call(0xE, 0x200);
}
