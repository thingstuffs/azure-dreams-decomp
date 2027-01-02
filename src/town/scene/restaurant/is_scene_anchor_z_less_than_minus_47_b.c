#include "common.h"
#include "town/scene/record_queries.h"
#include "town/scene.h"

/* Return whether the scene anchor's Z is less than -47. */
s32 is_scene_anchor_z_less_than_minus_47_b(void) {
    return get_scene_anchor_z() < -0x2F;
}
