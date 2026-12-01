#include "common.h"
#include "engine/util.h"
#include "engine/audio/sequence.h"
#include "slus/audio_sequence_state_data.h"



/* Sets field_2C to 1 and clears field_00 for each active entry. */
void reset_sequence_track_state(void) {
    int one;
    unsigned int entry_index = 0;
    unsigned int entry_count;

    if (audio_sequence_track_count[0] != 0) {
        one = 1;
        entry_count = audio_sequence_track_count[0];
        do {
            audio_sequence_tracks[entry_index].track_finished = one;
            audio_sequence_tracks[entry_index].position = 0;
            entry_index++;
        } while (entry_index < entry_count);
    }
}
