#include "common.h"
#include "shared/sound_volume.h"
#include "engine/audio.h"


/* Sets volume scale [0] / [1] / [2] for selector 2 / 1 / 4; [1] and [2] are re-applied at once. */
void set_volume_scale_by_selector(s16 scale, s32 stat_index) {
    switch (stat_index) {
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
