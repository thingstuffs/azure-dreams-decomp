#include "common.h"
#include "shared/sound_volume.h"

#include "engine/audio.h"

/* Stores the sequence volume scale in g_volume_scale.sequence and reapplies the scaled slot volume. */
void sound_set_sequence_volume_scale(s16 scale) {
    g_volume_scale.sequence = scale;
    apply_scaled_sound_slot_volume();
}
