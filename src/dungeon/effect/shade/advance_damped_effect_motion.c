#include "shared/object_node.h"
#include "common.h"
#include "dungeon/effect/shade.h"
#include "shared/object_flags.h"
#include "m2c_compat.h"


/* Advance and damp motion, fade the effect color, and flag expiration. */
void advance_damped_effect_motion(FadingMotionParticleBody *effect, ObjectPosition *motion, SpriteFrameState *color) {
    s16 ticks_left;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    motion->velocity_x.v /= 2;
    motion->velocity_y.v /= 2;
    motion->velocity_z.v /= 2;
    color->color.c.r =
        (s8) ((s32) (effect->color.c.r * effect->remaining_ticks) / effect->initial_ticks);
    color->color.c.g =
        (s8) ((s32) (effect->color.c.g * effect->remaining_ticks) / effect->initial_ticks);
    color->color.c.b =
        (s8) ((s32) (effect->color.c.b * effect->remaining_ticks) / effect->initial_ticks);
    ticks_left = (u16) effect->remaining_ticks - 1;
    effect->remaining_ticks = ticks_left;
    if ((ticks_left << 0x10) <= 0) {
        NODE_HEADER(effect)->flags = (u16) (NODE_HEADER(effect)->flags | NODE_REMOVE);
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
