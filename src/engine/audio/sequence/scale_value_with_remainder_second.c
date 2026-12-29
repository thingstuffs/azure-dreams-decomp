#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/audio/data.h"
#include "slus/data.h"
#include "slus/audio_sequence_state_data.h"




/* Initialize each track's positions, timing and event state for the sequence format. */
s32 initialize_audio_sequence_tracks(void)
{
    u32 track_index;
    SequenceTrack *track;
    s32 offset;
    s32 length;
    PackedSequenceHeader *header;
    s32 start;
    s32 default_step;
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
            track_index = 0;
            if (audio_sequence_track_count == 0) {
                return 0;
            }
            default_step = 0x68;
            do {
                track = &audio_sequence_tracks[track_index];
                if (audio_sequence_format == SEQUENCE_FORMAT_MIDI) {
                    track->position = offset + 1;
                    track->tick_step = default_step;
                    track->tempo = default_step;
                    find_track_and_set_bounds(track);
                    offset = track->position;
                }
                track->loop_position = track->position;
                track->delay_ticks = read_base_128_vlq(track);
                track->unk_48 = 0;
                track->running_status = 0;
                track->using_running_status = RUNNING_STATUS_EXPLICIT;
                track->track_finished = TRACK_ACTIVE;
                track->delay_remainder = 0;
                if (audio_sequence_active_division != 0) {
                    scale_value_with_remainder(track);
                }
                track_index++;
            } while (track_index < audio_sequence_track_count);
            return 0;
        }
        offset = sizeof(*header);
        header = &audio_sequence_data_base->packed;
        track_index = 0;
        if (audio_sequence_track_count == 0) {
            return 0;
        }
        packed_default = 0x68;
        do {
            track = &audio_sequence_tracks[track_index];
            track->position = offset;
            length = header->track_lengths[track_index];
            track->length = length;
            track->tick_step = packed_default;
            track->tempo = packed_default;
            start = track->position;
            track->loop_position = start;
            track->track_start_position = start;
            offset += length;
            track->end_position = track->position + track->length;
            track->delay_ticks = read_base_128_vlq(track);
            track->unk_48 = 0;
            track->running_status = 0;
            track->using_running_status = RUNNING_STATUS_EXPLICIT;
            track->track_finished = TRACK_ACTIVE;
            track->delay_remainder = 0;
            if (audio_sequence_active_division != 0) {
                scale_value_with_remainder(track);
            }
            track_index++;
        } while (track_index < audio_sequence_track_count);
    }

    return 0;
}
