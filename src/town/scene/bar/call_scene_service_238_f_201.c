#include "common.h"
#include "town/scene/service.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/map/resource.h"

/* Call town service tw_sd_sq_ld_call with 0xF and 0x201. */
s32 load_bar_sound_sequence_f_201(void) {
    return town_scene_root->services->tw_sd_sq_ld_call(TOWN_STREAM_BAR_ALTERNATE, 0x201);
}
