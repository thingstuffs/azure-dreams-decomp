#include "common.h"
#include "town/scene/record_services.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town.h"
#include "shared/audio_commands.h"
#include "town/map/resource.h"
/* Call the town service tw_sd_sq_ld_call with 0x11 and 0x200. */
void load_weapon_shop_sound_sequence_11(void) {
    town_scene_root->services->tw_sd_sq_ld_call(TOWN_STREAM_INDOORS, AUDIO_PLAY_SEQUENCE);
}
