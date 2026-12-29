#include "common.h"
#include "engine/audio.h"
#include "slus.h"
#include "town/map.h"

/* tw_sd_se_ld_call: reset the audio commands, load effect bank effect_bank and send sound command sound_command, skipping
 * either if 0. */
s32 tw_sd_se_ld_call(s32 effect_bank, s32 sound_command) {
    reset_cd_stream_positions_and_mix();
    if (effect_bank != 0) {
        audio_load_sound_effect_bank(effect_bank);
    }
    if (sound_command != 0) {
        SD_Call(sound_command & 0xFFFF);
    }
    return 1;
}
