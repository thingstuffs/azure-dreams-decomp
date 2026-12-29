#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"
#include "shared/audio_commands.h"
#include "town/map/resource.h"

void load_bar_sound_sequence_f(void) {
    town_scene_root->services->tw_sd_sq_ld_call(TOWN_STREAM_BAR_ALTERNATE, AUDIO_PLAY_SEQUENCE);
}
