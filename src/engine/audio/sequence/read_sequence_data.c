/* Readers of sequence data: single bytes, big-endian numbers and numbers of variable length. */
#include "common.h"
#include "engine/audio/sequence.h"
#include "slus/data.h"
#include "slus.h"

/* Read the next byte and mark the reader finished if its position exceeds the limit. */
s32 read_sequence_byte(SequenceTrack *reader)
{
    s32 byte_value;
    s32 byte_count;

    byte_value = audio_sequence_data_base->bytes[reader->position];
    byte_count = audio_sequence_stream_limit;
    reader->position++;
    if ((u32)byte_count < reader->position) {
        reader->track_finished = 1;
        return -1;
    }
    return byte_value;
}

/* Reads a variable-length integer from the stream, most significant 7-bit group first. */
s32 read_base_128_vlq(SequenceTrack *stream)
{
    s32 byte;
    s32 value;

    byte = read_sequence_byte(stream);
    if (byte == 0) {
        return 0;
    }
    value = byte;
    if (!(value & 0x80)) {
        return value;
    }
    value &= 0x7F;
    do {
        byte = read_sequence_byte(stream);
        value = (value << 7) + (byte & 0x7F);
    } while (byte & 0x80);
    return value;
}

/* Pack the low bytes of four values into a word, most significant byte first. */
unsigned int pack_big_endian_word(int byte_3, int byte_2, int byte_1, int byte_0)
{
    unsigned int packed;

    packed = byte_3 & 0xFF;
    packed = packed << 8;
    packed = packed + (byte_2 & 0xFF);
    packed = packed << 8;
    packed = packed + (byte_1 & 0xFF);
    packed = packed << 8;
    packed = packed | (byte_0 & 0xFF);
    return packed;
}

/* Pack two low bytes into a halfword value. */
int pack_big_endian_halfword(int high, int low)
{
    return ((high & 0xFF) << 8) | (low & 0xFF);
}

/* Reads four bytes from the stream and packs them into a word. */
u32 read_big_endian_word(SequenceTrack *stream)
{
    s32 first_byte, second_byte, third_byte, fourth_byte;

    first_byte = read_sequence_byte(stream);
    second_byte = read_sequence_byte(stream);
    third_byte = read_sequence_byte(stream);
    fourth_byte = read_sequence_byte(stream);
    return pack_big_endian_word(first_byte & 0xFF, second_byte & 0xFF, third_byte & 0xFF, fourth_byte & 0xFF);
}

/* Combines the low bytes of two successive calls with the same input and returns the low 16 bits. */
int read_sequence_halfword(SequenceTrack *track)
{
    int first_result;
    int second_result;

    first_result = read_sequence_byte(track);
    second_result = read_sequence_byte(track);
    return pack_big_endian_halfword(first_result & 0xFF, second_result & 0xFF) & 0xFFFF;
}
