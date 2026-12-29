#include "common.h"
#include "engine/audio/sequence.h"


/* Advance the envelope delay, level ramp, and triangular modulation output. */
void audio_update_voice_vibrato(SoundVoiceRecord *voice) {
    s32 target_level;
    s32 scaled_wave;
    s32 phase;
    s8 wave;
    u8 delay_ticks;
    u8 ramp_ticks;

    target_level = voice->vibrato_target_depth;
    if (target_level != 0) {
        delay_ticks = voice->vibrato_delay_ticks;
        if (delay_ticks != voice->vibrato_delay) {
            voice->vibrato_delay_ticks = delay_ticks + 1;
            return;
        }
        ramp_ticks = voice->vibrato_ramp_ticks;
        if (ramp_ticks >= voice->vibrato_ramp_length) {
            voice->vibrato_depth = target_level;
        } else {
            if (ramp_ticks != 0) {
                                                /* The sum is written with vibrato_depth first because the original reads it first. */
                voice->vibrato_depth = voice->vibrato_depth + voice->vibrato_depth_step;
            } else {
                voice->vibrato_depth = voice->vibrato_depth_step;
            }
            voice->vibrato_ramp_ticks++;
        }
        voice->vibrato_phase += voice->vibrato_rate;
        voice->vibrato_restart = 0;
        phase = voice->vibrato_phase;
        if (phase < 0) {
            phase = -phase;
            wave = phase << 1;
            if (wave < 0) {
                wave = -wave;
            }
            scaled_wave = voice->vibrato_depth * wave;
            if (scaled_wave > 0) {
                scaled_wave = -scaled_wave;
            }
        } else {
            wave = phase << 1;
            if (wave < 0) {
                wave = -wave;
            }
            scaled_wave = voice->vibrato_depth * wave;
            if (scaled_wave < 0) {
                scaled_wave = -scaled_wave;
            }
        }
        if (scaled_wave != 0) {
            voice->vibrato_offset = (scaled_wave / 1024);
            return;
        }
        voice->vibrato_offset = 0;
    }
}
