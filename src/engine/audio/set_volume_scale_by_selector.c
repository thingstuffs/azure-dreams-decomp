#include "common.h"
#include "shared/sound_volume.h"
#include "engine/audio.h"
#include "slus.h"

/* Stores the CD playback scale in g_volume_scale[2] and reapplies the scaled stream volume. */
void sound_set_cd_playback_volume_scale(s16 volume_scale)
{
    g_volume_scale[2] = volume_scale;
    apply_scaled_cd_stream_volume();
}

/* Stores the signed 16-bit value in g_volume_scale[0] for primary voice gain scaling. */
void sound_set_voice_gain_scale(s16 value)
{
    g_volume_scale[0] = value;
}

/* Sets volume scale [0] / [1] / [2] for selector 2 / 1 / 4; [1] and [2] are re-applied at once. */
void set_volume_scale_by_selector(s16 scale, s32 sound_kind) {
    switch (sound_kind) {
    case SOUND_KIND_STREAM:
        g_volume_scale[2] = scale;
        apply_scaled_cd_stream_volume();
        break;
    case SOUND_KIND_SEQUENCE:
        g_volume_scale[1] = scale;
        apply_scaled_sound_slot_volume();
        break;
    case SOUND_KIND_EFFECTS:
        g_volume_scale[0] = scale;
        break;
    }
}
