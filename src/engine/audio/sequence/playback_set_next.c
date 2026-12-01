/* Sequence tag lookup and scheduling of the next playback step. */
#include "common.h"
#include "engine/audio/sequence.h"


/* Stores the position the playback advances to after one step. */
static inline void playback_set_next(SequenceTrack *state, s32 position, s32 step)
{
    state->next_position = position + step;
}

/* Updates the playback position and next position, returning 1 if playback has ended. */
s32 seek_sequence_tag_and_schedule_step(SequenceTrack *state)
{
    s32 updated_position;

    updated_position = find_sequence_tag(state->position);
    state->position = updated_position;
    if (updated_position == -1) {
        return 1;
    }
    state->step = read_big_endian_word(state);
    state->previous_position = state->position;
    playback_set_next(state, state->position, state->step);
    return 0;
}
