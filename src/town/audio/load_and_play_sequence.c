/* Sound sequence load. */
#include "town/audio/load_and_play_sequence.h"
#include "town/map.h"

/* For a nonzero stream index, request that stream with the town sound set.
 * Independently, if the command is nonzero, send the low 16 bits of the command ORed with the flags. */
s32 tw_sd_sq_ld_call_sub(s32 stream_index, s32 sequence_command, s32 sequence_flags) {
    if (stream_index != 0) {
        load_sound_stream_and_sound_set(stream_index, SOUND_SET_TOWN);
    }
    if (sequence_command != 0) {
        SD_Call((sequence_command | sequence_flags) & 0xFFFF);
    }
    return 1;
}

/* tw_sd_sq_ld_call: apply town sequence effects without additional flags. A scene script branches on the result, always 1. */
s32 tw_sd_sq_ld_call(s32 stream_index, s32 sequence_command) {
    return tw_sd_sq_ld_call_sub(stream_index, sequence_command, 0);
}
