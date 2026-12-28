/* The tempo step of a sequence's tracks. */
#include "common.h"
#include "slus.h"
#include "engine/audio/sequence.h"
#include "slus/data.h"
#include "slus/audio_sequence_state_data.h"

/* Return the first word of the global state. */
int read_sequence_tempo_step(void) {
    return sequence_tempo_step[0];
}

/* Sets the tick step and tempo of every sequence track to value; the first argument is unused. */
void audio_set_all_track_tempo_steps(int unused, int value) {
    unsigned int index;
    unsigned int count;

    index = 0;
    if (audio_sequence_track_count != 0) {
        count = audio_sequence_track_count;
        do {
            audio_sequence_tracks[index].tick_step = value;
            audio_sequence_tracks[index].tempo = value;
            index++;
        } while (index < count);
    }
}
