#include "common.h"
#include "engine/audio/sequence.h"
#include "slus/audio_sequence_state_data.h"



/* Return 1 if any slot is active, or 3 if all slots are finished. */
s32 get_sequence_play_state(void) {
    u32 i;
    for (i = 0; i < audio_sequence_track_count[0]; i++) {
        if (audio_sequence_tracks[i].track_finished == 0) {
            return 1;
        }
    }
    return 3;
}
