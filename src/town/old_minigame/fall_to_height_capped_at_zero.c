#include "common.h"
#include "town/scene/motion/offset_queries.h"
#include "town/scene.h"


/* Adds gravity to the Z velocity; on reaching the ground (or height zero, if the ground is lower) stops the fall
 * there. */
void apply_gravity_and_clamp_to_nonpositive_height(struct TownPlayerRecord *unused_player, ObjectPosition *motion)
{
    s32 upperBound;

    upperBound = func_8025E01C(motion);
    if (upperBound > 0) {
        upperBound = 0;
    }

    motion->velocity_z.v += 0x1D000;
    if (upperBound < motion->z.w.i) {
        motion->z.w.i = upperBound;
        motion->velocity_z.v = 0;
    }
}
