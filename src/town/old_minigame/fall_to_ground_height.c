#include "common.h"
#include "town/scene/motion/offset_queries.h"
#include "town/scene.h"



/* Add gravity to the Z speed; if the object is below the ground, put it on the ground and stop the fall. */
void apply_gravity_and_clamp_to_surface(s32 unused, ObjectPosition *position) {
    s32 shifted_value;
    s32 new_value;

    shifted_value = func_8025E01C(position) << 0x10;
    position->velocity_z.v += 0x1D000;
    new_value = shifted_value >> 0x10;
    if (new_value < position->z.w.i) {
        position->z.w.i = new_value;
        position->velocity_z.v = 0;
    }
}

/* The unused first argument and the copy of position into object are needed to match the original. */
