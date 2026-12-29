#include "common.h"
#include "engine/entity.h"
#include "engine/audio/sequence.h"
#include "slus/audio_sequence_state_data.h"






/* Reads and handles one compact sequence event; returns 1 when no delay follows it, else 0. */
s32 play_compact_sequence_event(SequenceTrack *track)
{
    s32 command;
    s16 operand;
    s32 velocity;
    s16 saved_command;
    s32 command_index;
    s32 next_byte_2;

    command = read_sequence_byte(track);
    saved_command = command;
    if (!(command & 0x80)) {
        s32 next_byte = read_sequence_byte(track);
        velocity = next_byte & 0x7F;
        if (velocity != 0) {
            operand = next_byte;
            start_channel_note(track->channel, command & 0x7F, velocity);
        } else {
            operand = next_byte;
            audio_sequence_note_off(track->channel, command & 0x7F, 0);
        }
        track->running_status = saved_command;
        return 0 < (operand & 0x80);
    }

    command_index = (command & 0x7F) - KDT_CHANNEL;
    if ((u32)command_index >= 0x3A) {
        goto default_command;
    }
    switch (command & 0x7F) {
    case KDT_NOTE_OFF:
        audio_sequence_note_off(track->channel, track->running_status, 0);
        return 0;
    case KDT_NOTE_OFF_NO_WAIT:
        audio_sequence_note_off(track->channel, track->running_status, 0);
        return 1;
    case KDT_TEMPO:
    {
        u32 track_index;
        s32 next_byte = read_sequence_byte(track);
        u32 track_count;
        operand = next_byte;
        track_count = audio_sequence_track_count;
        track_index = 0;
        while (track_index < track_count) {
            audio_sequence_tracks[track_index].tick_step = ((next_byte & 0x7F) << 1) + 2;
            track_index++;
        }
        return 0 < (operand & 0x80);
    }
    case KDT_PITCH_BEND:
    {
        s32 next_byte = read_sequence_byte(track);
        operand = next_byte;
        set_channel_control_and_notify(track->channel, 0, next_byte & 0x7F);
        break;
    }
    case KDT_PROGRAM:
    {
        s32 next_byte = read_sequence_byte(track);
        operand = next_byte;
        set_audio_channel_program(track->channel, next_byte & 0x7F);
        break;
    }
    case KDT_CHANNEL:
    {
        s32 next_byte = read_sequence_byte(track);
        operand = next_byte;
        track->channel = next_byte & 0xF;
        break;
    }
    case KDT_END_OF_TRACK:
        operand = read_sequence_byte(track);
        track->track_finished = 1;
        break;
    default:
    default_command:
        next_byte_2 = read_sequence_byte(track);
        operand = next_byte_2;
        audio_dispatch_midi_event(track, (track->channel + MIDI_CONTROL_CHANGE) & 0xFF,
                      saved_command & 0x7F, next_byte_2 & 0x7F);
    }

    return 0 < (operand & 0x80);
}
