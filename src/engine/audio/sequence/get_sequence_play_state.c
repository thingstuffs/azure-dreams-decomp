#include "common.h"
#include "engine/audio/sequence.h"
#include "slus/audio_sequence_state_data.h"



/* Tells whether a track of the sequence still plays or all have ended. */
s32 get_sequence_play_state(void) {
    u32 i;
    for (i = 0; i < audio_sequence_track_count; i++) {
        if (audio_sequence_tracks[i].track_finished == 0) {
            return SEQUENCE_SLOT_PLAYS;
        }
    }
    return SEQUENCE_SLOT_ENDED;
}
