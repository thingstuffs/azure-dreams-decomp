/* Read the global tempo step or set every track's tempo and tick step. */
#include "common.h"
#include "slus.h"
#include "engine/audio/sequence.h"
#include "slus/data.h"
#include "slus/audio_sequence_state_data.h"

/* Read the first entry of the global tempo step array. */
int read_sequence_tempo_step(void) {
    return sequence_tempo_step[0];
}

/* Sets the tick step and tempo of every sequence track to tempo; the first argument is unused. */
void audio_set_all_track_tempo_steps(int unused, int tempo) {
    unsigned int index;
    unsigned int count;

    index = 0;
    if (audio_sequence_track_count != 0) {
        count = audio_sequence_track_count;
        do {
            audio_sequence_tracks[index].tick_step = tempo;
            audio_sequence_tracks[index].tempo = tempo;
            index++;
        } while (index < count);
    }
}
