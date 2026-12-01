#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "engine/audio/spu.h"
#include "slus/data.h"

/* Advance volume modulation and apply the updated channel volumes. */
void audio_update_voice_tremolo(SoundVoiceRecord *voice)
{
    s32 scaled_offset;
    s8 phase;
    s32 volume;
    if (voice->unk_4C != 0) {
        if (voice->unk_42 != voice->unk_50) {
            voice->unk_42 = voice->unk_42 + 1;
        }
        else {
            if (voice->unk_44 >= voice->unk_51) {
                voice->unk_48 = voice->unk_4C;
            }
            else {
                if (voice->unk_44 != 0) {
                    voice->unk_48 = voice->unk_48 + voice->unk_54;
                }
                else {
                    voice->unk_48 = voice->unk_54;
                }
                voice->unk_44 = voice->unk_44 + 1;
            }
            voice->unk_43 = voice->unk_43 + voice->unk_52;
            voice->unk_41 = 0;
            phase = voice->unk_43;
            if (phase < 0) {
                s8 double_phase;
                s8 wave;
                s32 phase_mag = -phase;
                double_phase = phase_mag << 1;
                wave = double_phase;
                if ((phase_mag << 25) < 0) {
                    wave = -double_phase;
                }
                scaled_offset = voice->unk_48 * (s8) wave;
                if (scaled_offset > 0) {
                    scaled_offset = -scaled_offset;
                }
            }
            else {
                s8 double_phase;
                s8 wave;
                s32 phase_mag = phase;
                double_phase = phase_mag << 1;
                wave = double_phase;
                if ((phase_mag << 25) < 0) {
                    wave = -double_phase;
                }
                scaled_offset = voice->unk_48 * (s8) wave;
                if (scaled_offset < 0) {
                    scaled_offset = -scaled_offset;
                }
            }
            if (scaled_offset != 0) {
                voice->unk_58 = (scaled_offset / 256);
            }
            else {
                voice->unk_58 = 0;
            }
        }
        if (voice->unk_6C != voice->unk_58) {
            voice->unk_6C = (u16) voice->unk_58;
            audio_voice_request.mask = 0xF;
            audio_voice_request.voice = audio_voice_masks[voice->index];
            volume = voice->left_volume + voice->unk_58;
            if (volume < 0) {
                volume = 0;
            }
            else if (volume >= 0x4000) {
                volume = 0x3FFF;
            }
            voice_tremolo_left_volume_alias[0] = volume;
            volume = voice->right_volume + voice->unk_58;
            if (volume < 0) {
                volume = 0;
            }
            else if (volume >= 0x4000) {
                volume = 0x3FFF;
            }
            audio_voice_request.volume.right = volume;
            audio_voice_request.volmode.left = 0;
            audio_voice_request.volmode.right = 0;
            apply_spu_voice_attributes(&audio_voice_request);
        }
    }
}
