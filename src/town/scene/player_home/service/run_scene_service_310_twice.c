#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/service.h"
#include "shared/town_root.h"
#include "shared/audio_commands.h"



// Invoke the town callback twice with command 0x2B, passing 0x9000 then zero.
void load_event08_sound_sequence_2b_twice(void)
{
    town_scene_root->services->tw_sd_sq_ld_call_sub(
        0x2B, AUDIO_PLAY_SEQUENCE, AUDIO_OP_FADE_IN_FAST);
    town_scene_root->services->tw_sd_sq_ld_call_sub(
        0x2B, AUDIO_PLAY_SEQUENCE, AUDIO_OP_PLAY);
}
