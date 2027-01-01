#include "common.h"
#include "town/scene/motion/offset_queries.h"
#include "town/scene.h"

/* Add gravity to the Z speed; if the object is below the ground, put it on the ground and stop the fall. */
void apply_gravity_and_clamp_to_surface(s32 unused, ObjectPosition *position) {
    s32 ground_height;

    ground_height = old_minigame_query_ground_height(position);
    position->velocity_z.v += 0x1D000;
    if (ground_height < position->z.w.i) {
        position->z.w.i = ground_height;
        position->velocity_z.v = 0;
    }
}

/* The unused first argument is needed to match the original. */
