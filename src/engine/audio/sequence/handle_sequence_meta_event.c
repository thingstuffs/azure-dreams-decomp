/* Handle sequence meta events, advance the read position and provide the status hook. */
#include "common.h"
#include "engine/audio/sequence.h"
#include "slus.h"
#include "slus/audio_sequence_state_data.h"
#include "engine/audio/data.h"

/* Add delta to the pointed-to counter and return its new value. */
int add_to_sequence_counter(u32 *counter, int delta) {
    *counter += delta;
    return *counter;
}

/* An empty hook that dispatch_sequence_event calls with the event byte. */
void noop_sequence_status_hook(u8 status) {
}

/* The MIDI tempo payload occupies the low three bytes of the word read by the handler. */
#define MIDI_TEMPO_MASK 0xFFFFFF /* Drop the length byte and keep microseconds per quarter note */

/* Handles sequence metadata events, updating tempo and marking track endings. */
void handle_sequence_meta_event(SequenceTrack *track, s32 event_type) {
    SequenceTrack *tempo_track;
    s32 event_or_bpm;
    u32 track_tempo;
    u32 track_limit;
    u32 track_count;
    u32 bpm;
    u32 scaled_step;
    u32 timing_division;
    u32 track_index;
    u32 scaled_tempo;

    event_or_bpm = event_type & 0xFF;
    switch (event_or_bpm) {
    case 0 ... 0xF:
        add_to_sequence_counter(&track->position, read_base_128_vlq(track));
        return;
    case MIDI_META_END_OF_TRACK:
        track->track_finished = TRACK_FINISHED;
        read_sequence_byte(track);
        return;
    case MIDI_META_TEMPO:
        if (audio_sequence_format == SEQUENCE_FORMAT_MIDI) {
            track->tempo = read_big_endian_word(track) & MIDI_TEMPO_MASK;
        } else {
            track->tempo = read_sequence_byte(track) << 16;
            track->tempo |= read_sequence_byte(track) << 8;
            track->tempo |= read_sequence_byte(track);
        }
        bpm = 60000000U / track->tempo;
        track->tick_step = bpm;
        track->tempo = bpm;
        event_or_bpm = track->tick_step;
        scaled_step = (event_or_bpm * 100U) / 115U;
        track->tick_step = scaled_step;
        scaled_step = scaled_step < 0x100U;
        if (scaled_step == 0) {
            track->tick_step = 255;
        }
        timing_division = audio_sequence_timing_division;
        if (timing_division != SEQ_QUARTER_STEP_30_PPQN) {
            if (timing_division < 0x1FU ? timing_division == SEQ_HALF_STEP_24_PPQN
                                        : timing_division == SEQ_HALF_STEP_60_PPQN) {
                scaled_tempo = track->tick_step >> 1;
                track->tick_step = scaled_tempo;
            }
        } else {
            scaled_tempo = track->tick_step >> 2;
            track->tick_step = scaled_tempo;
        }
        track_index = 0;
        track_tempo = track->tick_step;
        track_count = audio_sequence_track_count;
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
    case MIDI_META_SMPTE_OFFSET:
        read_sequence_byte(track);
        read_sequence_byte(track);
        read_sequence_byte(track);
        read_sequence_byte(track);
        read_sequence_byte(track);
        read_sequence_byte(track);
        return;
    case MIDI_META_TIME_SIGNATURE:
        read_sequence_byte(track);
        track->time_signature = read_big_endian_word(track);
        return;
    case MIDI_META_KEY_SIGNATURE:
        read_sequence_byte(track);
        read_sequence_byte(track);
        read_sequence_byte(track);
        return;
    default:
        add_to_sequence_counter(&track->position, read_base_128_vlq(track));
        return;
    }
}
