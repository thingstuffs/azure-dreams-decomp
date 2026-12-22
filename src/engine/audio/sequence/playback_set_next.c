/* Sequence tag lookup and scheduling of the next playback step. */
#include "common.h"
#include "engine/audio/sequence.h"


/* Stores the position the playback advances to after one step. */
static inline void playback_set_next(SequenceTrack *track, s32 position, s32 step)
{
    track->next_position = position + step;
}

/* Updates the playback position and next position, returning 1 if playback has ended. */
s32 seek_sequence_tag_and_schedule_step(SequenceTrack *track)
{
    s32 updated_position;

    updated_position = find_sequence_tag(track->position);
    track->position = updated_position;
    if (updated_position == -1) {
        return 1;
    }
    track->step = read_big_endian_word(track);
    track->previous_position = track->position;
    playback_set_next(track, track->position, track->step);
    return 0;
}
