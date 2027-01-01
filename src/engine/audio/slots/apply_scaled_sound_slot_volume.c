#include "shared/sound_state.h"
#include "common.h"
#include "shared/sound_volume.h"
#include "engine/audio/sequence.h"
#include "engine/audio/slots.h"
#include "engine/entity.h"

/*
 * While SOUND_SEQUENCE_PLAYING is set, sets both sequence channels to the task's level, scaled by g_volume_scale.sequence
 * and its ramp level, within seven bits.
 */
void apply_scaled_sound_slot_volume(void) {
    s32 scale_product;
    s32 scaled_value;
    s16 channel_value;

    if (sound_playback_state.playback_flags & SOUND_SEQUENCE_PLAYING) {
        scale_product = sound_sequence_task.fade_level * g_volume_scale.sequence;
        scaled_value = (s16)(scale_product / VOLUME_SCALE_UNITY);
        scaled_value *= sound_sequence_task.ramp_level;
        channel_value = clamp_sound_value_to_seven_bits(scaled_value / 128);
        set_sequence_slot_gains(sound_playback_state.sequence_slot, channel_value, channel_value);
    }
}
