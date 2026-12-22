#include "common.h"
#include "engine/audio/sequence.h"


/* Advance the envelope delay, level ramp, and triangular modulation output. */
void audio_update_voice_vibrato(SoundVoiceRecord *envelope) {
    s32 target_level;
    s32 scaled_wave;
    s32 phase;
    s8 doubled_phase;
    s8 wave;
    u8 delay_ticks;
    u8 ramp_ticks;
    u8 *phase_unsigned;
    s8 *phase_signed;

    target_level = envelope->vibrato_target_depth;
    if (target_level != 0) {
        delay_ticks = envelope->vibrato_delay_ticks;
        if (delay_ticks != envelope->vibrato_delay) {
            envelope->vibrato_delay_ticks = delay_ticks + 1;
            return;
        }
        ramp_ticks = envelope->vibrato_ramp_ticks;
        if (ramp_ticks >= envelope->vibrato_ramp_length) {
            envelope->vibrato_depth = target_level;
        } else {
            if (ramp_ticks != 0) {
                                                /* The sum is written with vibrato_depth first because the original reads it first. */
                envelope->vibrato_depth = envelope->vibrato_depth + envelope->vibrato_depth_step;
            } else {
                envelope->vibrato_depth = envelope->vibrato_depth_step;
            }
            envelope->vibrato_ramp_ticks = envelope->vibrato_ramp_ticks + 1;
        }
                        /* vibrato_phase is written through an unsigned pointer and read back through a signed
                         * one because the simpler form does not match. */
        phase_unsigned = (u8 *)&envelope->vibrato_phase;
        phase_signed = &envelope->vibrato_phase;
        *phase_unsigned = *phase_unsigned + envelope->vibrato_rate;
        envelope->vibrato_restart = 0;
        phase = *phase_signed;
        if (phase < 0) {
            phase = -phase;
            doubled_phase = phase << 1;
            wave = doubled_phase;
            if ((phase << 25) < 0) {
                wave = -doubled_phase;
            }
            scaled_wave = envelope->vibrato_depth * (s8)wave;
            if (scaled_wave > 0) {
                scaled_wave = -scaled_wave;
            }
        } else {
            doubled_phase = phase << 1;
            wave = doubled_phase;
            if ((phase << 25) < 0) {
                wave = -doubled_phase;
            }
            scaled_wave = envelope->vibrato_depth * (s8)wave;
            if (scaled_wave < 0) {
                scaled_wave = -scaled_wave;
            }
        }
        if (scaled_wave != 0) {
            envelope->vibrato_offset = (scaled_wave / 1024);
            return;
        }
        envelope->vibrato_offset = 0;
    }
}
