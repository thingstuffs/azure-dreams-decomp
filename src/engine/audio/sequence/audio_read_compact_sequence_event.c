#include "common.h"
#include "engine/entity.h"
#include "engine/audio/sequence.h"
#include "slus/audio_sequence_state_data.h"






/* Processes the next entity command and returns its control flag. */
s32 audio_read_compact_sequence_event(SequenceTrack *entity)
{
    s32 command;
    s16 operand;
    s32 value;
    s16 saved_command;
    s32 command_index;
    s32 next_byte_2;

    command = read_sequence_byte(entity);
    saved_command = command;
    if (!(command & 0x80)) {
        s32 next_byte = read_sequence_byte(entity);
        value = next_byte & 0x7F;
        if (value != 0) {
            operand = next_byte;
            start_channel_note(entity->channel, command & 0x7F, value);
        } else {
            operand = next_byte;
            audio_sequence_note_off(entity->channel, command & 0x7F, 0);
        }
        entity->running_status = saved_command;
        return 0 < (operand & 0x80);
    }

    command_index = (command & 0x7F) - KDT_CHANNEL;
    if ((u32)command_index >= 0x3A) {
        goto default_command;
    }
    switch (command & 0x7F) {
    case KDT_NOTE_OFF:
        audio_sequence_note_off(entity->channel, entity->running_status, 0);
        return 0;
    case KDT_NOTE_OFF_NO_WAIT:
        audio_sequence_note_off(entity->channel, entity->running_status, 0);
        return 1;
    case KDT_TEMPO:
    {
        u32 slot_index;
        s32 next_byte = read_sequence_byte(entity);
        u32 slot_count;
        operand = next_byte;
        slot_count = audio_sequence_track_count;
        slot_index = 0;
        while (slot_index < slot_count) {
            audio_sequence_tracks[slot_index].tick_step = ((next_byte & 0x7F) << 1) + 2;
            slot_index++;
        }
        return 0 < (operand & 0x80);
    }
    case KDT_PITCH_BEND:
    {
        s32 next_byte = read_sequence_byte(entity);
        operand = next_byte;
        set_channel_control_and_notify(entity->channel, 0, next_byte & 0x7F);
        break;
    }
    case KDT_PROGRAM:
    {
        s32 next_byte = read_sequence_byte(entity);
        operand = next_byte;
        set_audio_channel_program(entity->channel, next_byte & 0x7F);
        break;
    }
    case KDT_CHANNEL:
    {
        s32 next_byte = read_sequence_byte(entity);
        operand = next_byte;
        entity->channel = next_byte & 0xF;
        break;
    }
    case KDT_END_OF_TRACK:
        operand = read_sequence_byte(entity);
        entity->track_finished = 1;
        break;
    default:
    default_command:
        next_byte_2 = read_sequence_byte(entity);
        operand = next_byte_2;
        audio_dispatch_midi_event(entity, (entity->channel + MIDI_CONTROL_CHANGE) & 0xFF,
                      saved_command & 0x7F, next_byte_2 & 0x7F);
    }

    return 0 < (operand & 0x80);
}
