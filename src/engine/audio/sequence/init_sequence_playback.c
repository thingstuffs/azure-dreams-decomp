#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/audio/data.h"
#include "slus/data.h"
#include "slus/audio_sequence_state_data.h"




/* The SEQ reader starts at the timing division within the file header. */
enum SeqHeaderOffset {
    SEQ_DIVISION_OFFSET = 8, /* Skip the file identifier and version to read the timing division */
};

/* Reads the sequence header for the current format and sets track count, timing and limits. Returns 0 if the MIDI
 * header tag is not found, else 1. */
s32 init_sequence_playback(void)
{
    SequenceTrack *slot = &audio_sequence_tracks[0];
    s32 stream_offset = 0;
    s32 entry_index;
    u32 timing_divisor;
    u32 playback_rate;
    u32 scaled_rate;
    s32 header_offset;
    PackedSequenceHeader *header;

    audio_sequence_reset_state = 0;
    switch (audio_sequence_format) {
    case SEQUENCE_FORMAT_MIDI:
        header_offset = find_sequence_magic_after_offset(0);
        slot->position = header_offset;
        if (header_offset == -1) {
            return 0;
        }
        sequence_header_word = read_big_endian_word(slot);
        audio_sequence_multitrack_mode = read_sequence_halfword(slot) & 0xFFFF;
        audio_sequence_track_count = read_sequence_halfword(slot) & 0xFFFF;
        audio_sequence_timing_division = read_sequence_halfword(slot) & 0xFFFF;
        if (audio_sequence_multitrack_mode == SEQUENCE_SINGLE_TRACK) {
            s32 first_entry_offset;
            audio_sequence_stream_limit = SEQUENCE_MARKER_SCAN_LIMIT;
            first_entry_offset = find_sequence_entry_marker(0);
            audio_sequence_stream_limit = first_entry_offset;
            slot->end_position = first_entry_offset;
        } else {
            entry_index = 0;
            audio_sequence_stream_limit = SEQUENCE_MARKER_SCAN_LIMIT;
            if ((u32)stream_offset < audio_sequence_track_count) {
                do {
                    stream_offset = find_sequence_entry_marker(stream_offset);
                    entry_index++;
                    slot->end_position = stream_offset;
                } while ((u32)entry_index < audio_sequence_track_count);
            }
            audio_sequence_stream_limit = stream_offset;
        }
        break;
    case SEQUENCE_FORMAT_SEQ:
        slot->position = SEQ_DIVISION_OFFSET;
        audio_sequence_timing_division = read_sequence_halfword(slot) & 0xFFFF;
        audio_sequence_multitrack_mode = SEQUENCE_SINGLE_TRACK;
        audio_sequence_track_count = 1;
        audio_sequence_stream_limit = SEQUENCE_MARKER_SCAN_LIMIT;
        audio_sequence_stream_limit = find_sequence_entry_marker(0);
        timing_divisor = read_big_endian_word(slot) >> 8;
        playback_rate = 60000000 / timing_divisor;
        slot->tempo = timing_divisor;
        slot->tick_step = playback_rate;
        slot->tempo = playback_rate;
        scaled_rate = (playback_rate * 100) / 115;
        slot->tick_step = scaled_rate;
        if (scaled_rate >= 0x100) {
            slot->tick_step = 0xFF;
        }
        switch (audio_sequence_timing_division) {
        case SEQ_HALF_STEP_24_PPQN:
        case SEQ_HALF_STEP_60_PPQN:
            slot->tick_step >>= 1;
            break;
        case SEQ_QUARTER_STEP_30_PPQN:
            slot->tick_step >>= 2;
            break;
        }
        read_sequence_byte(slot);
        break;
    case SEQUENCE_FORMAT_KDT:
        audio_sequence_multitrack_mode = SEQUENCE_MULTI_TRACK;
        header = &audio_sequence_data_base->packed;
        audio_sequence_timing_division = header->timing_division;
        audio_sequence_track_count = header->track_count;
        audio_sequence_stream_limit = header->stream_limit;
        break;
    }
    if (audio_sequence_timing_division >= 0x60) {
        audio_sequence_active_division = audio_sequence_timing_division;
    } else {
        audio_sequence_active_division = 0;
    }
    audio_sequence_active_division = audio_sequence_timing_division;
    return 1;
}
