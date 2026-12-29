#include "common.h"
#include "engine/util.h"
#include "engine/audio/sequence.h"
#include "slus/audio_sequence_state_data.h"



/* Marks every sequence track finished and sets its read position back to zero. */
void reset_sequence_track_state(void) {
    int one;
    unsigned int entry_index = 0;
    unsigned int entry_count;

    if (audio_sequence_track_count != 0) {
        one = TRACK_FINISHED;
        entry_count = audio_sequence_track_count;
        do {
            audio_sequence_tracks[entry_index].track_finished = one;
            audio_sequence_tracks[entry_index].position = 0;
            entry_index++;
        } while (entry_index < entry_count);
    }
}
