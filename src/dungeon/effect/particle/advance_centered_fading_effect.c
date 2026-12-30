
#include "common.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/data.h"
#include "dungeon/effect/emission_data.h"
#include "shared/object_node_flags.h"
#include "shared/direction.h"
#include "shared/object_flags.h"

/* Advance the effect around its center, fade its color, and flag it when its lifetime ends. */
void advance_centered_fading_effect(FadingMotionParticleBody *effect, ObjectPosition *position,
                                    SpriteFrameState *sprite) {
    effect->angle += 0xC8;
    if (effect->angle > ANGLE_FULL_TURN) {
        effect->angle -= ANGLE_FULL_TURN;
    }
    position->x.w.i = effect->origin_x + (effect->radius * func_7006DD28(effect->angle) >> 12);
    position->y.w.i = effect->origin_y + (effect->radius * func_7006DC5C(effect->angle) >> 12);
    sprite->color.c.r = effect->color.c.r * effect->remaining_ticks / effect->initial_ticks;
    sprite->color.c.g = effect->color.c.g * effect->remaining_ticks / effect->initial_ticks;
    sprite->color.c.b = effect->color.c.b * effect->remaining_ticks / effect->initial_ticks;
    if (--effect->remaining_ticks <= 0) {
        u16 *flag_word = &NODE_HEADER(effect)->flags;

        *flag_word |= NODE_REMOVE;
        particle_object_flags |= OBJECT_REMOVE_PENDING;
    }
}
