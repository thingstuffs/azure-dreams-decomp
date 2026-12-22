#include "shared/object_node.h"
#include "common.h"
#include "dungeon/effect/shade.h"
#include "shared/object_flags.h"


/* Advance and damp motion, fade the effect color, and flag expiration. */
void advance_damped_effect_motion(FadingMotionParticleBody *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    motion->velocity_x.v /= 2;
    motion->velocity_y.v /= 2;
    motion->velocity_z.v /= 2;
    sprite->color.c.r =
        ((s32) (effect->color.c.r * effect->remaining_ticks) / effect->initial_ticks);
    sprite->color.c.g =
        ((s32) (effect->color.c.g * effect->remaining_ticks) / effect->initial_ticks);
    sprite->color.c.b =
        ((s32) (effect->color.c.b * effect->remaining_ticks) / effect->initial_ticks);
    effect->remaining_ticks--;
    if ((s16)effect->remaining_ticks <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
