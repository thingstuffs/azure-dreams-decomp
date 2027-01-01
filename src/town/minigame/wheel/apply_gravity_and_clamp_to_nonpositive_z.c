#include "common.h"
#include "town/scene/motion/offset_queries.h"
#include "town/scene.h"

/* Add gravity to Z velocity. Only if whole Z passes the ground or zero, whichever is higher, clamp it there and stop
 * the fall. */
void apply_gravity_and_clamp_to_nonpositive_z(struct TownPlayerRecord *unused_player, ObjectPosition *motion) {
    s32 upperBound;

    upperBound = old_minigame_query_ground_height(motion);
    if (upperBound > 0) {
        upperBound = 0;
    }

    motion->velocity_z.v += 0x1D000;
    if (upperBound < motion->z.w.i) {
        motion->z.w.i = upperBound;
        motion->velocity_z.v = 0;
    }
}
