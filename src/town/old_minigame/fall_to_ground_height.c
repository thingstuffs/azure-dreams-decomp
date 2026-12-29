#include "common.h"
#include "town/scene/motion/offset_queries.h"
#include "town/scene.h"



/* Add gravity to the Z speed; if the object is below the ground, put it on the ground and stop the fall. */
void apply_gravity_and_clamp_to_surface(s32 unused, ObjectPosition *position) {
    s32 shifted_height;
    s32 ground_height;

    shifted_height = func_8025E01C(position) << 0x10;
    position->velocity_z.v += 0x1D000;
    ground_height = shifted_height >> 0x10;
    if (ground_height < position->z.w.i) {
        position->z.w.i = ground_height;
        position->velocity_z.v = 0;
    }
}

/* The unused first argument is needed to match the original. */
