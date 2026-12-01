#include "common.h"
#include "engine/audio/sequence.h"
#include "slus.h"
#include "slus/audio_sequence_state_data.h"


extern s32 audio_sequence_format[];

/* Handles sequence metadata events, updating tempo and marking track endings. */
void handle_sequence_meta_event(SequenceTrack *track, s32 event_type)
{
    SequenceTrack *tempo_track;
    s32 event_or_bpm;
    u32 track_tempo;
    u32 track_limit;
    u32 track_count;
    u32 bpm;
    u32 timing_value;
    u32 track_index;
    u32 scaled_tempo;

    event_or_bpm = event_type & 0xFF;
    switch (event_or_bpm) {
    case 0 ... 0xF:
        add_to_sequence_counter(track, read_base_128_vlq(track));
        return;
    case 0x2F:
        track->track_finished = 1;
        read_sequence_byte(track);
        return;
    case 0x51:
        if (audio_sequence_format[0] == 1) {
            track->tempo = read_big_endian_word(track) & 0xFFFFFF;
        } else {
            track->tempo = read_sequence_byte(track) << 0x10;
            track->tempo = track->tempo | (read_sequence_byte(track) << 8);
            track->tempo = track->tempo | read_sequence_byte(track);
        }
        bpm = 0x03938700U / (u32) track->tempo;
        track->tick_step = bpm;
        track->tempo = bpm;
        event_or_bpm = track->tick_step;
        timing_value = ((u32) event_or_bpm * 100U) / 115U;
        track->tick_step = timing_value;
        timing_value = timing_value < 0x100U;
        if (timing_value == 0) {
            track->tick_step = 0xFF;
        }
        timing_value = audio_sequence_timing_division[0];
        if (timing_value != 0x1E) {
            if (timing_value < 0x1FU ? timing_value == 0x18 : timing_value == 0x3C) {
                scaled_tempo = (u32) track->tick_step >> 1;
                track->tick_step = scaled_tempo;
            }
        } else {
            scaled_tempo = (u32) track->tick_step >> 2;
            track->tick_step = scaled_tempo;
        }
        track_index = 0;
        track_tempo = track->tick_step;
        track_count = audio_sequence_track_count[0];
        if (track_count != 0) {
            track_limit = track_count;
            do {
                tempo_track = &audio_sequence_tracks[track_index];
                tempo_track->tick_step = track_tempo;
                tempo_track->tempo = track_tempo;
            } while (++track_index < track_limit);
            return;
        }
        return;
    case 0x54:
        read_sequence_byte(track);
        read_sequence_byte(track);
        read_sequence_byte(track);
        read_sequence_byte(track);
        read_sequence_byte(track);
        read_sequence_byte(track);
        return;
    case 0x58:
        read_sequence_byte(track);
        track->unk_34 = read_big_endian_word(track);
        return;
    case 0x59:
        read_sequence_byte(track);
        read_sequence_byte(track);
        read_sequence_byte(track);
        return;
    default:
        add_to_sequence_counter(track, read_base_128_vlq(track));
        return;
    }
}
