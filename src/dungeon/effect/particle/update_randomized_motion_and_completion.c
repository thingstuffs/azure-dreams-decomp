#include "common.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "shared/object_flags.h"
#include "shared/dir_step.h"
#include "dungeon/effect/particle.h"




#include "dungeon/effect/motion.h"
#include "sdk/rand.h"

/* Updates a position with randomized motion, reduces speed, and flags completion. */
void update_randomized_motion_and_completion(PointRecord *state, ObjectPosition *position, SpriteFrameState *sprite)
{
    particle_effect_active = 1;
    if (position->z.w.i <
        sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i + 2)) {
        position->x.v += ((dir_step_x[state->direction] * state->brightness) << 9) + (rand() & 0xFFFF);
        position->y.v += ((dir_step_y[state->direction] * state->brightness) << 9) + (rand() & 0xFFFF);
        position->z.v += -0x20000 - (rand() & 0xFFF);
    }
    state->brightness -= 8;
    if (state->brightness <= 0 || (sprite->flags & SPRITE_OFFSCREEN)) {
        NODE_MARK_REMOVE(state);
    }
}
