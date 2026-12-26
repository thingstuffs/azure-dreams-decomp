#include "common.h"
#include "town/scene/motion/offset_queries.h"
#include "town/scene.h"


/* Advances the accumulator and resets it when clamping the stored value to a nonpositive bound. */
void fall_to_height_capped_at_zero(struct TownPlayerRecord *unused_player, ObjectPosition *motion)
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
