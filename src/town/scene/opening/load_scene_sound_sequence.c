#include "modules/town_ovl_3fe0d0_p00.h"
#include "shared/audio_commands.h"

void load_scene_sound_sequence(void) {
    town_scene_root->services->tw_sd_sq_ld_call(0x29, AUDIO_PLAY_SEQUENCE);
}
