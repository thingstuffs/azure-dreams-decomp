#include "shared/object_node.h"
#include "common.h"
#include "dungeon/effect/shade.h"
#include "shared/object_flags.h"

/* Advance and damp motion, fade the effect color, and flag expiration. */
void update_damped_effect_motion(FadingMotionParticleBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;
    position->velocity_x.v /= 2;
    position->velocity_y.v /= 2;
    position->velocity_z.v /= 2;
    sprite->color.c.r =
        effect->color.c.r * effect->remaining_ticks / effect->initial_ticks;
    sprite->color.c.g =
        effect->color.c.g * effect->remaining_ticks / effect->initial_ticks;
    sprite->color.c.b =
        effect->color.c.b * effect->remaining_ticks / effect->initial_ticks;
    effect->remaining_ticks--;
    if (effect->remaining_ticks <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
