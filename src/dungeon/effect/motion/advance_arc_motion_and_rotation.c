#include "dungeon/effect/motion/advance_arc_motion_and_rotation.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/motion.h"


/* Advances a rotating sprite along its velocity with a sinusoidal height offset and removes it after
   its duration. */
void advance_arcing_effect_motion(TransformArcSpriteBody *state, ObjectPosition *motion, SpriteFrameState *sprite)
{
    s16 next_frame;
    s32 x_pos;
    s32 x_step;
    s32 y_pos;
    s32 y_step;

    state->owner->active++;
    x_pos = motion->x.v;
    x_step = motion->velocity_x.v;
    y_pos = motion->y.v;
    y_step = motion->velocity_y.v;
    motion->x.v = x_pos + x_step;
    motion->y.v = y_pos + y_step;
    state->base_z += motion->velocity_z.v;
    motion->z.v = state->base_z -
        ((rsin((0x800 / state->duration) * state->elapsed, y_step) >> 4) * 0xC000);
    sprite->angle_z += 0x300;
    next_frame = (u16)state->elapsed + 1;
    state->elapsed = next_frame;
    if (state->duration < next_frame) {
        NODE_HEADER(state)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
