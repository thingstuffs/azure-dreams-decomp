#include "common.h"
#include "shared/sound_volume.h"
#include "engine/audio.h"

/* Return the selected gain or zero for an unknown sound kind. */
s32 get_volume_scale_by_selector(s32 selector) {
    switch (selector) {
    case SOUND_KIND_STREAM:
        return g_volume_scale.stream;
    case SOUND_KIND_SEQUENCE:
        return g_volume_scale.sequence;
    case SOUND_KIND_EFFECTS:
        return g_volume_scale.effects;
    default:
        return 0;
    }
}
