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
                                                /* split so f2c loads into $v0 first, then f38 into $v1 */
                envelope->vibrato_depth = envelope->vibrato_depth + envelope->vibrato_depth_step;
            } else {
                envelope->vibrato_depth = envelope->vibrato_depth_step;
            }
            envelope->vibrato_ramp_ticks = envelope->vibrato_ramp_ticks + 1;
        }
                        /* Dual-typed pointers defeat store-load CSE → sb then lb.
           f25=0 early is scheduled into bgez delay under -fno-schedule-insns
           with schedule-insns2 still active. */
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
