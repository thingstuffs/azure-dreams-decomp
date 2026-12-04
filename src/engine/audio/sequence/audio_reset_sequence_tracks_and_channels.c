#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "slus.h"
#include "slus/audio_master_level.h"



typedef struct {
    s32 f00, f04, f08, f0c, f10, f14, f18, f1c, f20, f24, f28, f2c;
    s8 f30;
    u8 pad31[9];
    s16 f3a;
    u8 pad3c[4];
    s16 f40;
    u8 pad42[2];
    s32 f44, f48;
    u8 pad4c[4];
    s16 f50;
    u8 pad52[0xD];
    s8 f5f, f60, f61;
    u8 pad62[2];
    s32 f64, f68;
    u8 pad6c[0xE];
    s8 f7a, f7b, f7c;
    u8 pad7d[3];
    s32 f80, f84;
    u8 pad88[0xC];
    s32 f94;
    s8 f98;
    u8 pad99[3];
} S_80084960;
extern S_80084960 audio_channel_controls[16];

/* Resets global state tables and applies per-entry and combined flags. */
void audio_reset_sequence_tracks_and_channels(void) {
    s32 combined_flags;
    s32 entry_index;
    s32 entry_flags;

    combined_flags = 0;
    audio_master_level.f0 = 0x7F;
    for (entry_index = 0; entry_index < 0x20; entry_index++) {
        audio_sequence_tracks[entry_index].position = 0;
        audio_sequence_tracks[entry_index].loop_position = 0;
        audio_sequence_tracks[entry_index].loop_count = 0;
        audio_sequence_tracks[entry_index].unk_0C = 0;
        audio_sequence_tracks[entry_index].delay_ticks = 0;
        audio_sequence_tracks[entry_index].step = 0;
        audio_sequence_tracks[entry_index].next_position = 0;
        audio_sequence_tracks[entry_index].tempo = 0;
        audio_sequence_tracks[entry_index].tick_step = 0;
        audio_sequence_tracks[entry_index].unk_28 = 0;
        audio_sequence_tracks[entry_index].track_finished = 1;
        audio_sequence_tracks[entry_index].unk_34 = 0;
        audio_sequence_tracks[entry_index].previous_position = 0;
        audio_sequence_tracks[entry_index].tick_accumulator = 0x78;
        audio_sequence_tracks[entry_index].delay_remainder = 0;
        audio_sequence_tracks[entry_index].unk_48 = 0;
        audio_sequence_tracks[entry_index].using_running_status = 0xFF;
        audio_sequence_tracks[entry_index].running_status = 0;
        audio_sequence_tracks[entry_index].channel = 0;
    }

    for (entry_index = 0; entry_index < audio_voice_count[0]; entry_index++) {
        if ((u16)audio_voice_records[entry_index].channel < 0x10) {
            audio_voice_records[entry_index].index = entry_index;
            audio_voice_records[entry_index].active = 0;
            audio_voice_records[entry_index].unk_18 = 0x40;
            audio_voice_records[entry_index].sustain_hold = 0;
            audio_voice_records[entry_index].vibrato_phase = 0;
            audio_voice_records[entry_index].vibrato_delay_ticks = 0;
            audio_voice_records[entry_index].vibrato_ramp_ticks = 0;
            audio_voice_records[entry_index].vibrato_depth = 0;
            audio_voice_records[entry_index].vibrato_target_depth = 0;
            audio_voice_records[entry_index].vibrato_offset = 0;
            audio_voice_records[entry_index].tremolo_phase = 0;
            audio_voice_records[entry_index].tremolo_delay_ticks = 0;
            audio_voice_records[entry_index].tremolo_ramp_ticks = 0;
            audio_voice_records[entry_index].tremolo_depth = 0;
            audio_voice_records[entry_index].tremolo_target_depth = 0;
            audio_voice_records[entry_index].tremolo_offset = 0;
            audio_voice_records[entry_index].last_pitch_bend = 0x40;
            audio_voice_records[entry_index].unk_74 = 0x40;
            entry_flags = audio_voice_masks[entry_index];
            sound_reset_indexed_voice_envelope(entry_index);
            combined_flags |= entry_flags;
            SpuSetKey(0, entry_flags);
        }
    }

    for (entry_index = 0; entry_index < 0x10; entry_index++) {
        audio_channel_controls[entry_index].f0c = 0x7F;
        audio_channel_controls[entry_index].f04 = 0x40;
        audio_channel_controls[entry_index].f18 = 0;
        audio_channel_controls[entry_index].f1c = 0x40;
        audio_channel_controls[entry_index].f14 = 0x7F;
        audio_channel_controls[entry_index].f20 = 0x7F;
        audio_channel_controls[entry_index].f24 = 0x7F;
        audio_channel_controls[entry_index].f08 = 0;
        audio_channel_controls[entry_index].f3a = 0;
        audio_channel_controls[entry_index].f44 = 0;
        audio_channel_controls[entry_index].f40 = 0;
        audio_channel_controls[entry_index].f48 = 0;
        audio_channel_controls[entry_index].f94 = 0;
        audio_channel_controls[entry_index].f30 = 0;
        audio_channel_controls[entry_index].f60 = 0;
        audio_channel_controls[entry_index].f5f = 0;
        audio_channel_controls[entry_index].f61 = 0;
        audio_channel_controls[entry_index].f64 = 0;
        audio_channel_controls[entry_index].f68 = 0;
        audio_channel_controls[entry_index].f7b = 0;
        audio_channel_controls[entry_index].f7a = 0;
        audio_channel_controls[entry_index].f7c = 0;
        audio_channel_controls[entry_index].f80 = 0;
        audio_channel_controls[entry_index].f84 = 0;
        audio_channel_controls[entry_index].f28 = 0;
        audio_channel_controls[entry_index].f2c = 0;
        audio_channel_controls[entry_index].f50 = 0;
        audio_channel_controls[entry_index].f98 = 0;
    }

    SpuSetKey(0, combined_flags);
}
