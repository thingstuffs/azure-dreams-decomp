#include "common.h"
#include "town/scene/record_queries.h"
#include "town/scene.h"

/* Check whether the queried value is below -47. */
s32 is_check_below_minus_47(void) {
    return get_scene_anchor_z() < -0x2F;
}
