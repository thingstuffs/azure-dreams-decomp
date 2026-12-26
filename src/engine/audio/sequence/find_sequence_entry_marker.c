#include "common.h"
#include "engine/audio/sequence.h"
#include "slus/data.h"

/* audio_sequence_data_base holds the base address of a working buffer. */

/*
 * Compares audio_sequence_entry_marker at successive offsets through the unsigned stream limit, returning the
 * offset just past the three-byte match or -1.
 * audio_sequence_stream_limit holds the unsigned scan limit and audio_sequence_entry_marker supplies the
 * three marker bytes.
 * audio_sequence_entry_marker is declared larger than those three bytes on purpose.
 */
s32 find_sequence_entry_marker(s32 offset)
{
    s32 comparison;

    do {
        comparison = compare_byte_span(audio_sequence_entry_marker, audio_sequence_data_base->bytes + offset, 3);
        if (comparison == 0) {
            return offset + 3;
        }
        offset++;
    } while ((u32)offset <= (u32)audio_sequence_stream_limit);
    return -1;
}
