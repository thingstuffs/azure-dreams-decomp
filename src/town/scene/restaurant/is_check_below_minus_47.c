#include "common.h"
#include "town/scene/record_queries.h"
#include "town/scene.h"

/* Return whether the scene anchor's Z is less than -47. */
s32 is_check_below_minus_47(void) {
    return get_scene_anchor_z() < -0x2F;
}
