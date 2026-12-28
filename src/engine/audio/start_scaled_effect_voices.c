#include "engine/audio/sequence.h"
#include "common.h"
#include "shared/sound_volume.h"
#include "engine/audio.h"
#include "engine/entity.h"

#include "slus/data.h"

/*
 * Stops matching effect voices, scales the primary gain, and splits it into primary and secondary
 * voice programs when the capped audio meter contributes a nonzero gain.
 */
void start_scaled_effect_voices(s32 target_id, s32 note_pitch)
{
    s32 scale_value;
    s32 primary_amount;
    s32 secondary_amount;

    audio_stop_matching_effect_voices(target_id, note_pitch);

    scale_value = primary_voice_volume_scale_alias[0] * g_volume_scale[0];
    primary_amount = clamp_sound_value_to_seven_bits(scale_value / 32767);

    scale_value = get_capped_dungeon_floor();
    secondary_amount = (scale_value * (g_volume_scale[0] + g_volume_scale[0])) / 32767;

    if (secondary_amount == 0) {
        start_sound_effect_program_voices(target_id, note_pitch, primary_amount, primary_amount, 0);
    } else {
        primary_amount -= secondary_amount;
        start_sound_effect_program_voices(target_id, note_pitch, primary_amount, primary_amount, 0);
        start_sound_effect_program_voices(target_id, note_pitch, secondary_amount, secondary_amount, 1);
    }
}

/* Clamp a 16-bit signed value to the range [0, 0x7F]. */
s32 clamp_sound_value_to_seven_bits(s16 value) {
    if (value < 0) {
        return 0;
    }
    if (value >= 0x80) {
        return 0x7F;
    }
    return value;
}
