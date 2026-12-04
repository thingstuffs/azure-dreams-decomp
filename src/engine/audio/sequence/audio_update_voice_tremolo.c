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
    if (voice->tremolo_target_depth != 0) {
        if (voice->tremolo_delay_ticks != voice->tremolo_delay) {
            voice->tremolo_delay_ticks = voice->tremolo_delay_ticks + 1;
        }
        else {
            if (voice->tremolo_ramp_ticks >= voice->tremolo_ramp_length) {
                voice->tremolo_depth = voice->tremolo_target_depth;
            }
            else {
                if (voice->tremolo_ramp_ticks != 0) {
                    voice->tremolo_depth = voice->tremolo_depth + voice->tremolo_depth_step;
                }
                else {
                    voice->tremolo_depth = voice->tremolo_depth_step;
                }
                voice->tremolo_ramp_ticks = voice->tremolo_ramp_ticks + 1;
            }
            voice->tremolo_phase = voice->tremolo_phase + voice->tremolo_rate;
            voice->unk_41 = 0;
            phase = voice->tremolo_phase;
            if (phase < 0) {
                s8 double_phase;
                s8 wave;
                s32 phase_mag = -phase;
                double_phase = phase_mag << 1;
                wave = double_phase;
                if ((phase_mag << 25) < 0) {
                    wave = -double_phase;
                }
                scaled_offset = voice->tremolo_depth * (s8) wave;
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
                scaled_offset = voice->tremolo_depth * (s8) wave;
                if (scaled_offset < 0) {
                    scaled_offset = -scaled_offset;
                }
            }
            if (scaled_offset != 0) {
                voice->tremolo_offset = (scaled_offset / 256);
            }
            else {
                voice->tremolo_offset = 0;
            }
        }
        if (voice->applied_tremolo_offset != voice->tremolo_offset) {
            voice->applied_tremolo_offset = (u16) voice->tremolo_offset;
            audio_voice_request.mask = 0xF;
            audio_voice_request.voice = audio_voice_masks[voice->index];
            volume = voice->left_volume + voice->tremolo_offset;
            if (volume < 0) {
                volume = 0;
            }
            else if (volume >= 0x4000) {
                volume = 0x3FFF;
            }
            voice_tremolo_left_volume_alias[0] = volume;
            volume = voice->right_volume + voice->tremolo_offset;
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
