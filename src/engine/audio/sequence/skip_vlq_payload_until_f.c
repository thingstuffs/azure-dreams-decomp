#include "common.h"
#include "engine/audio/sequence.h"

/* Consumes at least one stream byte, stopping at the VLQ byte count or 0xF7. */
void skip_sequence_vlq_payload(SequenceTrack *stream)
{
    u32 bytes_read = 0;
    u32 byte_count;

    byte_count = read_base_128_vlq(stream);
    while (1) {
        bytes_read++;
        if ((read_sequence_byte(stream) & 0xFF) == MIDI_SYSTEM_EXCLUSIVE_END)
            break;
        if (!(bytes_read < byte_count))
            break;
    }
}
