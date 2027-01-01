#include "common.h"
#include "engine/audio/sequence.h"

/* Set the track's end offset to its start plus its length. */
static inline void set_track_end_position(SequenceTrack *track, s32 position, s32 step) {
    track->end_position = position + step;
}

/* Finds the track by its tag, reads its length and sets its start and end positions. Returns 1 if there is no tag,
 * else 0. */
s32 find_track_and_set_bounds(SequenceTrack *track) {
    s32 updated_position;

    updated_position = find_sequence_tag(track->position);
    track->position = updated_position;
    if (updated_position == -1) {
        return 1;
    }
    track->length = read_big_endian_word(track);
    track->track_start_position = track->position;
    set_track_end_position(track, track->position, track->length);
    return 0;
}
