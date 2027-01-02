#include "town/scene/response_checks.h"
#include "town/scene/record_queries.h"
#include "town/scene.h"

/* Returns whether the player is above Z -47 (integer Z less than -47). */
s32 is_scene_anchor_z_less_than_minus_47(void) {
    return get_scene_anchor_z() < -0x2F;
}
