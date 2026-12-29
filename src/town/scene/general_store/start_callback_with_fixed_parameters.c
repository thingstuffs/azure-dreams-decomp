#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"
#include "shared/audio_commands.h"

s32 load_scene_sound_sequence_26(void) {
    town_scene_root->services->tw_sd_sq_ld_call_sub(0x26, AUDIO_PLAY_SEQUENCE, AUDIO_OP_FADE_IN_FAST);
    return 1;
}
