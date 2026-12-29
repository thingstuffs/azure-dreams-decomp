/* Sound sequence load. */
#include "town/map/sound_sequence_load_g00649.h"
#include "town/map.h"

/* tw_sd_sq_ld_call_sub: load a nonzero sequence and submit the flagged load ID. */
s32 tw_sd_sq_ld_call_sub(s32 stream_index, s32 sequence_command, s32 load_flags) {
    if (stream_index != 0) {
        load_sound_stream_and_sound_set(stream_index, SOUND_SET_TOWN);
    }
    if (sequence_command != 0) {
        SD_Call((sequence_command | load_flags) & 0xFFFF);
    }
    return 1;
}

/* tw_sd_sq_ld_call: apply town sequence effects without additional flags. A scene script branches on the result, always 1. */
s32 tw_sd_sq_ld_call(s32 effect_id, s32 sequence_command) {
    return tw_sd_sq_ld_call_sub(effect_id, sequence_command, 0);
}
