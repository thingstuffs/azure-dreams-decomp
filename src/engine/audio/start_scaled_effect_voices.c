#include "engine/audio/sequence.h"
#include "common.h"
#include "shared/sound_volume.h"
#include "engine/audio.h"
#include "engine/entity.h"

#include "slus/data.h"

/* Stops matching effect voices and scales the gain. If the dungeon floor number, capped at 40, gives a nonzero
 * second share, that share is taken off the gain and the same effect is started a second time with it, with reverb. */
void start_scaled_effect_voices(s32 bank_program, s32 note_pitch) {
    s32 scaled_volume;
    s32 capped_floor;
    s32 primary_amount;
    s32 secondary_amount;

    audio_stop_matching_effect_voices(bank_program, note_pitch);

    scaled_volume = primary_voice_volume_scale_alias[0] * g_volume_scale.effects;
    primary_amount = clamp_sound_value_to_seven_bits(scaled_volume / VOLUME_SCALE_UNITY);

    capped_floor = get_capped_dungeon_floor();
    secondary_amount = (capped_floor * (g_volume_scale.effects + g_volume_scale.effects)) / VOLUME_SCALE_UNITY;

    if (secondary_amount == 0) {
        start_sound_effect_program_voices(bank_program, note_pitch, primary_amount, primary_amount, 0);
    } else {
        primary_amount -= secondary_amount;
        start_sound_effect_program_voices(bank_program, note_pitch, primary_amount, primary_amount, 0);
        start_sound_effect_program_voices(bank_program, note_pitch, secondary_amount, secondary_amount, 1);
    }
}

/* Clamp a 16-bit signed value to the range [0, 0x7F]. */
s32 clamp_sound_value_to_seven_bits(s16 value) {
    if (value < 0) {
        return 0;
    }
    if (value >= 0x80) {
        return AUDIO_LEVEL_MAX;
    }
    return value;
}
