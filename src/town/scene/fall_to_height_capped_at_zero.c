#include "common.h"
#include "town/scene/motion/offset_queries.h"
#include "town/scene.h"


/* Advances the accumulator and resets it when clamping the stored value to a nonpositive bound. */
void fall_to_height_capped_at_zero(void *unused, ObjectPosition *state)
{
    s32 upperBound;

    upperBound = func_8025E01C(state);
    if (upperBound > 0) {
        upperBound = 0;
    }

    state->velocity_z.v += 0x1D000;
    if (upperBound < state->z.w.i) {
        state->z.w.i = upperBound;
        state->velocity_z.v = 0;
    }
}
