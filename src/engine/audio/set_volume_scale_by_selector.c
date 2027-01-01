/* Set the volume scales for sound effects, sequences and CD streams. */
#include "common.h"
#include "shared/sound_volume.h"
#include "engine/audio.h"
#include "slus.h"

/* Stores the CD playback scale in g_volume_scale.stream and reapplies the scaled stream volume. */
void sound_set_cd_playback_volume_scale(s16 volume_scale) {
    g_volume_scale.stream = volume_scale;
    apply_scaled_cd_stream_volume();
}

/* Stores the signed 16-bit value in g_volume_scale.effects for primary voice gain scaling. */
void sound_set_voice_gain_scale(s16 value) {
    g_volume_scale.effects = value;
}

/* Reapply sequence and stream gains when their playing flags are set. Effects use the new scale at voice start. */
void set_volume_scale_by_selector(s16 scale, s32 sound_kind) {
    switch (sound_kind) {
    case SOUND_KIND_STREAM:
        g_volume_scale.stream = scale;
        apply_scaled_cd_stream_volume();
        break;
    case SOUND_KIND_SEQUENCE:
        g_volume_scale.sequence = scale;
        apply_scaled_sound_slot_volume();
        break;
    case SOUND_KIND_EFFECTS:
        g_volume_scale.effects = scale;
        break;
    }
}
