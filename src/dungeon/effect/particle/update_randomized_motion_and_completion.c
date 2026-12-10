#include "common.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "shared/object_flags.h"
#include "shared/dir_step.h"
#include "dungeon/effect/particle.h"




extern s32 rand();
#include "dungeon/effect/motion.h"

/* Updates a position with randomized motion, reduces speed, and flags completion. */
void update_randomized_motion_and_completion(PointRecord *state, ObjectPosition *position, SpriteFrameState *linked_state)
{
    s16 speed;
    s32 x_step;
    s32 coord_value;
    s32 z_random;
    s32 x;
    s32 y;
    s32 z;
    s32 z_step;

    z = (*(u16 *)((u8 *)position + 0xA));
    x = (u16)position->x.w.i;
    y = (u16)position->y.w.i;
    particle_effect_active = 1;
    if (position->z.w.i <
        (s16)sample_terrain_surface_height(x, y, z + 2)) {
        x_step = ((dir_step_x[state->direction] *
                   state->brightness) << 9) +
                  (rand() & 0xFFFF);
        coord_value = position->x.v + x_step;
        position->x.v = coord_value;
        z_step = ((dir_step_y[state->direction] *
                   state->brightness) << 9) +
                    (rand(x_step) & 0xFFFF);
        coord_value = position->y.v + z_step;
        position->y.v = coord_value;
        z_random = rand(z_step);
        z_step = 0xFFFE0000;
        coord_value = position->z.v + z_step;
        coord_value -= z_random & 0xFFF;
        position->z.v = coord_value;
    }
    speed = (u16)state->brightness - 8;
    state->brightness = speed;
    if (((speed << 16) <= 0) || (linked_state->flags & 0x8000)) {
        NODE_HEADER(state)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
