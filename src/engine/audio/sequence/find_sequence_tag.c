#include "common.h"
#include "engine/audio/sequence.h"
#include "slus/data.h"

/* audio_sequence_data_base is the base address of a byte table. */

/*
 * Searches the byte table for audio_sequence_track_tag's four bytes, returning the index after the match or
 * -1.
 * audio_sequence_stream_limit is the table length or bound.
 * The four bytes are fixed data compared against entries in the audio_sequence_data_base table.
 */
s32 find_sequence_tag(s32 start_index)
{
    s32 byte_index = start_index;

    do {
        if (compare_byte_span(audio_sequence_track_tag, audio_sequence_data_base + byte_index, 4) == 0) {
            return byte_index + 4;
        }
        byte_index = byte_index + 1;
    } while ((u32)audio_sequence_stream_limit >= (u32)byte_index);

    return -1;
}
