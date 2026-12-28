#include "common.h"
#include "engine/audio/sequence.h"
#include "slus/data.h"

/*
 * Element zero of audio_sequence_data_base is the start of the resident sequence data, initialized
 * by audio_initialize_resident_sequence.
 */

/*
 * Searches the sequence data from start_index for the four byte header tag, up to the stream limit. Returns the index
 * after it, or -1.
 */
s32 find_sequence_magic_after_offset(s32 start_index)
{
    s32 byte_index = start_index;

    do {
        if (compare_byte_span(audio_sequence_header_tag, audio_sequence_data_base->bytes + byte_index, 4) == 0) {
            return byte_index + 4;
        }
        byte_index++;
    } while ((u32)audio_sequence_stream_limit >= (u32)byte_index);

    return -1;
}
