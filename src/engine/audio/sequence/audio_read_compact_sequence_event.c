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

    command_index = (command & 0x7F) - 0x46;
    if ((u32)command_index >= 0x3A) {
        goto default_command;
    }
    command = command_index;
    switch (command) {

    case 4:
        audio_sequence_note_off(entity->channel, entity->running_status, 0);
        return 0;
    case 5:
        audio_sequence_note_off(entity->channel, entity->running_status, 0);
        return 1;
    case 1:
    {
        u32 slot_index;
        s32 next_byte = read_sequence_byte(entity);
        u32 slot_count;
        operand = next_byte;
        slot_count = audio_sequence_track_count[0];
        slot_index = 0;
        while (slot_index < slot_count) {
            audio_sequence_tracks[slot_index].tick_step = ((next_byte & 0x7F) << 1) + 2;
            slot_index++;
        }
        return 0 < (operand & 0x80);
    }
    case 2:
    {
        s32 next_byte = read_sequence_byte(entity);
        operand = next_byte;
        set_channel_control_and_notify(entity->channel, 0, next_byte & 0x7F);
        break;
    }
    case 3:
    {
        s32 next_byte = read_sequence_byte(entity);
        operand = next_byte;
        set_audio_channel_program(entity->channel, next_byte & 0x7F);
        break;
    }
    case 0:
    {
        s32 next_byte = read_sequence_byte(entity);
        operand = next_byte;
        entity->channel = next_byte & 0xF;
        break;
    }
    case 57:
        operand = read_sequence_byte(entity);
        entity->track_finished = 1;
        break;
    default:
    default_command:
        next_byte_2 = read_sequence_byte(entity);
        operand = next_byte_2;
        audio_dispatch_midi_event(entity, (entity->channel + 0xB0) & 0xFF,
                      saved_command & 0x7F, next_byte_2 & 0x7F);
    }

    return 0 < (operand & 0x80);
}
