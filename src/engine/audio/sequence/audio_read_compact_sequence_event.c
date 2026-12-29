#include "common.h"
#include "engine/entity.h"
#include "engine/audio/sequence.h"
#include "slus/audio_sequence_state_data.h"






/* command_index is relative to KDT_CHANNEL and includes KDT_END_OF_TRACK. */
enum KdtCommandRange {
    KDT_COMMAND_SPAN = 0x3A, /* Route indices outside the compact command range to the controller handler */
};

/* The KDT operand high bit tells the sequencer whether a wait follows. */
enum KdtOperandFlag {
    KDT_NO_WAIT_BIT = 0x80, /* Process the next event without reading a delay when this bit is set */
};

/* The low seven bits of a KDT event or operand hold its value. */
enum KdtByteField {
    KDT_VALUE_MASK = 0x7F, /* Read the note, command or operand without its high flag bit */
};

/* The high bit of a KDT event byte distinguishes a command from a note. */
enum KdtCommandFlag {
    KDT_COMMAND_BIT = 0x80, /* Decode a controller or special command when set and a note otherwise */
};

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
    if (!(command & KDT_COMMAND_BIT)) {
        s32 next_byte = read_sequence_byte(track);
        velocity = next_byte & KDT_VALUE_MASK;
        if (velocity != 0) {
            operand = next_byte;
            start_channel_note(track->channel, command & KDT_VALUE_MASK, velocity);
        } else {
            operand = next_byte;
            audio_sequence_note_off(track->channel, command & KDT_VALUE_MASK, 0);
        }
        track->running_status = saved_command;
        return 0 < (operand & KDT_NO_WAIT_BIT);
    }

    command_index = (command & KDT_VALUE_MASK) - KDT_CHANNEL;
    if ((u32)command_index >= KDT_COMMAND_SPAN) {
        goto default_command;
    }
    switch (command & KDT_VALUE_MASK) {
    case KDT_NOTE_OFF:
        audio_sequence_note_off(track->channel, track->running_status, 0);
        return KDT_READ_DELAY;
    case KDT_NOTE_OFF_NO_WAIT:
        audio_sequence_note_off(track->channel, track->running_status, 0);
        return KDT_CONTINUE;
    case KDT_TEMPO:
    {
        u32 track_index;
        s32 next_byte = read_sequence_byte(track);
        u32 track_count;
        operand = next_byte;
        track_count = audio_sequence_track_count;
        track_index = 0;
        while (track_index < track_count) {
            audio_sequence_tracks[track_index].tick_step = ((next_byte & KDT_VALUE_MASK) << 1) + 2;
            track_index++;
        }
        return 0 < (operand & KDT_NO_WAIT_BIT);
    }
    case KDT_PITCH_BEND:
    {
        s32 next_byte = read_sequence_byte(track);
        operand = next_byte;
        set_channel_control_and_notify(track->channel, 0, next_byte & KDT_VALUE_MASK);
        break;
    }
    case KDT_PROGRAM:
    {
        s32 next_byte = read_sequence_byte(track);
        operand = next_byte;
        set_audio_channel_program(track->channel, next_byte & KDT_VALUE_MASK);
        break;
    }
    case KDT_CHANNEL:
    {
        s32 next_byte = read_sequence_byte(track);
        operand = next_byte;
        track->channel = next_byte & MIDI_CHANNEL_MASK;
        break;
    }
    case KDT_END_OF_TRACK:
        operand = read_sequence_byte(track);
        track->track_finished = TRACK_FINISHED;
        break;
    default:
    default_command:
        next_byte_2 = read_sequence_byte(track);
        operand = next_byte_2;
        audio_dispatch_midi_event(track, (track->channel + MIDI_CONTROL_CHANGE) & 0xFF,
                      saved_command & KDT_VALUE_MASK, next_byte_2 & KDT_VALUE_MASK);
    }

    return 0 < (operand & KDT_NO_WAIT_BIT);
}
