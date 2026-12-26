#include "common.h"
#include "shared/sound_volume.h"
#include "engine/audio.h"


/* Returns volume scale [0] / [1] / [2] for selector 2 / 1 / 4, zero for any other selector. */
s32 get_volume_scale_by_selector(s32 selector) {
    switch (selector) {
    case SOUND_KIND_STREAM:
        return g_volume_scale[2];
    case SOUND_KIND_SEQUENCE:
        return g_volume_scale[1];
    case SOUND_KIND_EFFECTS:
        return g_volume_scale[0];
    default:
        return 0;
    }
}
