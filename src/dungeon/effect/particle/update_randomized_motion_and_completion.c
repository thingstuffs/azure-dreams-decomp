#include "common.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "shared/object_flags.h"
#include "shared/dir_step.h"
#include "dungeon/effect/particle.h"




#include "dungeon/effect/motion.h"
#include "sdk/rand.h"

/* When the height sampled from Z + 2 exceeds Z, drift along the direction with jitter and rise. Dim by eight each
 * tick and remove at zero or below, or off screen. */
void update_randomized_motion_and_completion(PointRecord *point, ObjectPosition *position, SpriteFrameState *sprite)
{
    particle_effect_active = PARTICLE_ACTIVITY_SEEN;
    if (position->z.w.i <
        sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i + 2)) {
        position->x.v += ((dir_step_x[point->direction] * point->brightness) << 9) + (rand() & 0xFFFF);
        position->y.v += ((dir_step_y[point->direction] * point->brightness) << 9) + (rand() & 0xFFFF);
        position->z.v += -0x20000 - (rand() & 0xFFF);
    }
    point->brightness -= 8;
    if (point->brightness <= 0 || (sprite->flags & SPRITE_OFFSCREEN)) {
        NODE_MARK_REMOVE(point);
    }
}
