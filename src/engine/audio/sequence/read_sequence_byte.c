#include "common.h"
#include "engine/audio/sequence.h"
#include "slus/data.h"





/* Read the next byte and mark the reader finished if its position exceeds the limit. */
s32 read_sequence_byte(SequenceTrack *reader)
{
    s32 position;
    s32 byte_value;
    s32 byte_count;

    byte_value = audio_sequence_data_base[0][reader->position];
    position = reader->position;
    byte_count = audio_sequence_stream_limit[0];
    position = position + 1;
    reader->position = position;
    if ((u32)byte_count < (u32)position) {
        reader->track_finished = 1;
        return -1;
    }
    return byte_value;
}
