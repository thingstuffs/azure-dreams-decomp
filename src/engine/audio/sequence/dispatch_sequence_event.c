#include "common.h"
#include "engine/audio/sequence.h"
#include "slus.h"
#include "slus/data.h"





/* Read and dispatch the next event, reusing the previous status when needed. */
s32 dispatch_sequence_event(SequenceTrack *stream)
{
    s16 status;
    u8 first_data;
    s32 second_data;
    s32 data_count;
    s32 input_byte;
    u8 event_byte;
    u32 status_group;
    s32 subcommand;

    second_data = 0;
    input_byte = read_sequence_byte(stream);
    event_byte = input_byte;
    if (!(input_byte & MIDI_STATUS_BIT)) {
        status = stream->running_status;
        stream->using_running_status = RUNNING_STATUS_REUSED;
    } else {
        if (event_byte != MIDI_META) {
            stream->running_status = input_byte;
        }
        status = input_byte;
        stream->using_running_status = RUNNING_STATUS_EXPLICIT;
    }
    status_group = status;
    status_group >>= 4;
    data_count = audio_event_data_counts[status_group & 0xF];
    if (data_count != 0) {
        if (stream->using_running_status != RUNNING_STATUS_EXPLICIT) {
            first_data = event_byte;
        } else {
            first_data = read_sequence_byte(stream);
        }
        if (data_count == 2) {
            second_data = read_sequence_byte(stream);
        }
        audio_dispatch_midi_event(stream, status & 0xFF, first_data, second_data & 0xFF);
        return 0;
    }
    if (event_byte != MIDI_SYSTEM_EXCLUSIVE) {
        if (event_byte == MIDI_META) {
            subcommand = read_sequence_byte(stream);
            handle_sequence_meta_event(stream, subcommand & 0xFF);
            return 0;
        }
    } else {
        skip_sequence_vlq_payload(stream);
        return 0;
    }
    noop_sequence_status_hook(event_byte);
    return 0;
}
