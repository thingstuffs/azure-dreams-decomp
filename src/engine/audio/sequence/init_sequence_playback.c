#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/audio/data.h"
#include "slus/data.h"
#include "slus/audio_sequence_state_data.h"




/* Configures the first playback slot and playback parameters for the current mode. */
s32 init_sequence_playback(void)
{
    SequenceTrack *slot = &audio_sequence_tracks[0];
    s32 stream_offset = 0;
    s32 entry_index;
    u32 timing_divisor;
    u32 playback_rate;
    u32 scaled_rate;

    D_800737D4[0] = 0;
    switch (audio_sequence_format[0]) {
    case 1:
    {
        s32 header_offset = find_sequence_magic_after_offset(0);
        slot->position = header_offset;
        if (header_offset == -1) {
            return 0;
        }
    }
        sequence_header_word[0] = read_big_endian_word(slot);
        audio_sequence_multitrack_mode[0] = read_sequence_halfword(slot) & 0xFFFF;
        audio_sequence_track_count[0] = read_sequence_halfword(slot) & 0xFFFF;
        audio_sequence_timing_division[0] = read_sequence_halfword(slot) & 0xFFFF;
        if (audio_sequence_multitrack_mode[0] == 0) {
            s32 first_entry_offset;
            audio_sequence_stream_limit[0] = 0x10000;
            first_entry_offset = find_sequence_entry_marker(0);
            audio_sequence_stream_limit[0] = first_entry_offset;
            slot->next_position = first_entry_offset;
        } else {
            entry_index = 0;
            audio_sequence_stream_limit[0] = 0x10000;
            if ((u32)stream_offset < (u32)audio_sequence_track_count[0]) {
                do {
                    stream_offset = find_sequence_entry_marker(stream_offset);
                    entry_index++;
                    slot->next_position = stream_offset;
                } while ((u32)entry_index < (u32)audio_sequence_track_count[0]);
            }
            audio_sequence_stream_limit[0] = stream_offset;
        }
        break;
    case 0:
        slot->position = 8;
        audio_sequence_timing_division[0] = read_sequence_halfword(slot) & 0xFFFF;
        audio_sequence_multitrack_mode[0] = 0;
        audio_sequence_track_count[0] = 1;
        audio_sequence_stream_limit[0] = 0x10000;
        audio_sequence_stream_limit[0] = find_sequence_entry_marker(0);
        timing_divisor = read_big_endian_word(slot) >> 8;
        playback_rate = 0x3938700 / timing_divisor;
        slot->tempo = timing_divisor;
        slot->tick_step = playback_rate;
        slot->tempo = playback_rate;
        scaled_rate = (playback_rate * 100) / 115;
        slot->tick_step = scaled_rate;
        if (scaled_rate >= 0x100) {
            slot->tick_step = 0xFF;
        }
        switch ((u32)audio_sequence_timing_division[0]) {
        case 0x18:
        case 0x3C:
            slot->tick_step = (u32)slot->tick_step >> 1;
            break;
        case 0x1E:
            slot->tick_step = (u32)slot->tick_step >> 2;
            break;
        }
        read_sequence_byte(slot);
        break;
    case 2:
        audio_sequence_multitrack_mode[0] = 1;
        {
            PackedSequenceHeader *header = (PackedSequenceHeader *)audio_sequence_data_base[0];
            audio_sequence_timing_division[0] = header->timing_division;
            audio_sequence_track_count[0] = header->track_count;
            audio_sequence_stream_limit[0] = header->stream_limit;
        }
        break;
    }
    if ((u32)audio_sequence_timing_division[0] >= 0x60) {
        audio_sequence_timing_word[0] = audio_sequence_timing_division[0];
    } else {
        audio_sequence_timing_word[0] = 0;
    }
    audio_sequence_timing_word[0] = audio_sequence_timing_division[0];
    return 1;
}
