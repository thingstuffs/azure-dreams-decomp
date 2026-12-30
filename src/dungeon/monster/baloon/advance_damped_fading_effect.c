#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/monster/baloon.h"

/* Advance and damp motion, fade the primitive, and flag the effect when its timer expires. */
void update_damped_fading_effect(DirectionalRandomVelocityEffectBody *effect, ObjectPosition *position,
                                 SpriteFrameState *sprite) {
    s32 intensity;

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;
    position->velocity_x.v /= 2;
    position->velocity_y.v /= 2;
    position->velocity_z.v /= 2;

    intensity = (effect->lifetime << 7) /
                effect->lifetime_divisor;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;

    effect->lifetime--;
    if (effect->lifetime <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
