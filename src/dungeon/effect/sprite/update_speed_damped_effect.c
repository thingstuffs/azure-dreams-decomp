#include "common.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "shared/object_flags.h"
#include "shared/dir_step.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/screen/transform_shade_and_queue_model_quads.h"

#include "dungeon/effect/sprite_effect_count_data.h"

/* Update position, reduce movement speed, and flag completion when speed runs out. */
void update_speed_damped_effect(MotionRecord *motion, ObjectPosition *position)
{
    s16 next_speed;
    u16 update_count = sprite_effect_update_count;
    u16 z = position->z.w.i;
    u16 x = position->x.w.i;
    u16 y = position->y.w.i;

    sprite_effect_update_count = update_count + 1;
    if (position->z.w.i < (s16)sample_terrain_surface_height(x, y, z + 2)) {
        position->x.v -= (dir_step_x[motion->direction] * motion->speed) << 11;
        position->y.v -= (dir_step_y[motion->direction] * motion->speed) << 11;
        position->z.v += (0xC0 - motion->speed) << 10;
    }

    next_speed = (u16)motion->speed - 8;
    motion->speed = next_speed;
    if ((next_speed << 16) <= 0) {
        NODE_HEADER(motion)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
