#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "engine/audio/spu.h"

   /* arg0 in audio_update_voice_pitch */

typedef struct S_80056654_1 {
    u8 pad_00[0x8];
    s32 unk_08;
    u8 pad_0C[0x10];
    s32 unk_1C;
    u8 pad_20[0x1A];
    u16 unk_3A;
    u8 pad_3C[0x14];
    s16 unk_50;
    u16 unk_52;
    u8 pad_54[0x9C - 0x54];
} S_80056654_1;   /* temp_a2 in audio_update_voice_pitch */




extern S_80056654_1 audio_channel_controls[];

/* Updates voice pitch parameters and clears a completed pitch adjustment. */
void audio_update_voice_pitch(SoundVoiceRecord *state, s32 force_update) {
    s32 pitch_offset;
    s32 packed_pitch;
    s32 pitch_adjustment;
    S_80056654_1 *channel;
    s32 base_pitch;
    s32 coarse_pitch;
    s32 *voice_entry;
    s32 *voice_table;
    channel = audio_channel_controls + state->channel;
    if ((state->unk_4C != 0) || (state->vibrato_target_depth != 0) ||
        (channel->unk_08 != 0) || (channel->unk_50 != 0) ||
        (channel->unk_1C != state->unk_70) || (force_update != 0)) {
        state->unk_70 = (s32) channel->unk_1C;
        pitch_offset = (*(u16 *)&state->unk_3C) + (channel->unk_3A + channel->unk_52);
        pitch_adjustment = audio_compute_pitch_bend_offset(state, channel->unk_1C);
        voice_table = audio_voice_masks;
        base_pitch = (state->unk_0C << 7) + pitch_adjustment;
        audio_voice_request.mask = 0x60;
        voice_entry = voice_table + state->index;
        packed_pitch = pitch_offset + base_pitch;
        coarse_pitch = (s32) (packed_pitch << 0x10) >> 0x17;
        packed_pitch &= 0x7F;
        audio_voice_request.voice = *voice_entry;
        coarse_pitch <<= 8;
        packed_pitch |= coarse_pitch;
        if (state->unk_23 != 0) {
            audio_voice_request.sample_note = (s16) (((state->unk_22 - 1) << 8) | (0x7F - state->unk_23));
        } else {
            audio_voice_request.sample_note = (s16) (state->unk_23 | (state->unk_22 << 8));
        }
        audio_voice_request.note = (s16) packed_pitch;
        apply_spu_voice_attributes(&audio_voice_request);
    }
    if (state->vibrato_target_depth != 0) {
        voice_entry = audio_voice_masks;
        if (SpuGetKeyStatus(voice_entry[state->index]) != 0) return;
        state->vibrato_target_depth = 0;
        state->unk_3C = 0;
    }
}
