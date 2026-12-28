#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/audio/data.h"
#include "slus/data.h"
#include "slus/audio_sequence_state_data.h"




/* Initialize playback slot offsets, timing, and state for the input format. */
s32 initialize_audio_sequence_tracks(void)
{
    u32 entity_index;
    SequenceTrack *entity;
    s32 offset;
    s32 length;
    PackedSequenceHeader *header;
    s32 start;
    s32 default_value;
    s32 packed_default;
    s32 format;
    s32 mode;

    audio_sequence_active_division = 0;
    audio_sequence_format = SEQUENCE_FORMAT_MIDI;
    offset = 0;
    format = audio_sequence_data_base->bytes[0];
    if (format == 'p') {
        audio_sequence_format = SEQUENCE_FORMAT_SEQ;
    } else if (format == 'K') {
        audio_sequence_format = SEQUENCE_FORMAT_KDT;
    }
    init_sequence_playback();
    mode = audio_sequence_format;
    if (mode >= 0) {
        if (mode >= SEQUENCE_FORMAT_KDT) {
            if (mode != SEQUENCE_FORMAT_KDT) {
                return 0;
            }
        } else {
            entity_index = 0;
            if (audio_sequence_track_count == 0) {
                return 0;
            }
            default_value = 0x68;
            do {
                entity = &audio_sequence_tracks[entity_index];
                if (audio_sequence_format == SEQUENCE_FORMAT_MIDI) {
                    entity->position = offset + 1;
                    entity->tick_step = default_value;
                    entity->tempo = default_value;
                    find_track_and_set_bounds(entity);
                    offset = entity->position;
                }
                entity->loop_position = entity->position;
                entity->delay_ticks = read_base_128_vlq(entity);
                entity->unk_48 = 0;
                entity->running_status = 0;
                entity->using_running_status = 0;
                entity->track_finished = 0;
                entity->delay_remainder = 0;
                if (audio_sequence_active_division != 0) {
                    scale_value_with_remainder(entity);
                }
                entity_index++;
            } while (entity_index < audio_sequence_track_count);
            return 0;
        }
        offset = sizeof(*header);
        header = &audio_sequence_data_base->packed;
        entity_index = 0;
        if (audio_sequence_track_count == 0) {
            return 0;
        }
        packed_default = 0x68;
        do {
            entity = &audio_sequence_tracks[entity_index];
            entity->position = offset;
            length = header->track_lengths[entity_index];
            entity->length = length;
            entity->tick_step = packed_default;
            entity->tempo = packed_default;
            start = entity->position;
            entity->loop_position = start;
            entity->track_start_position = start;
            offset += length;
            entity->end_position = entity->position + entity->length;
            entity->delay_ticks = read_base_128_vlq(entity);
            entity->unk_48 = 0;
            entity->running_status = 0;
            entity->using_running_status = 0;
            entity->track_finished = 0;
            entity->delay_remainder = 0;
            if (audio_sequence_active_division != 0) {
                scale_value_with_remainder(entity);
            }
            entity_index++;
        } while (entity_index < audio_sequence_track_count);
    }

    return 0;
}
