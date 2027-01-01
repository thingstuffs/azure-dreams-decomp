#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/service.h"
#include "shared/town_root.h"
#include "shared/audio_commands.h"

/* Load stream 0x2B twice. Send the play command first with a fast fade-in and then with no flags. */
void load_event08_sound_sequence_2b_twice(void) {
    town_scene_root->services->tw_sd_sq_ld_call_sub(
        0x2B, AUDIO_PLAY_SEQUENCE, AUDIO_OP_FADE_IN_FAST);
    town_scene_root->services->tw_sd_sq_ld_call_sub(
        0x2B, AUDIO_PLAY_SEQUENCE, AUDIO_OP_PLAY);
}
