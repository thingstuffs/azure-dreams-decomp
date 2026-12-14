
#include "common.h"
#include "dungeon/effect/particle.h"
#include "m2c_compat.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/data.h"
#include "dungeon/effect/emission_data.h"

/* Advance the effect around its center, fade its color, and flag it when its lifetime ends. */
void advance_centered_fading_effect(FadingMotionParticleBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 life_left;
    s32 arithmetic;
    s32 product;
    u16 next_angle;
    u16 angle;

    angle = (u16)effect->angle;
    next_angle = angle + 0xC8;
    effect->angle = next_angle;
    if ((s16) next_angle >= 0x1001) {
        effect->angle = (u16) (angle - 0xF38);
    }
    {
        product = effect->radius * func_7006DD28((s16)effect->angle);
        arithmetic = effect->origin_x;
        arithmetic += product >> 12;
        position->x.w.i = arithmetic;
    }
    {
        product = effect->radius * func_7006DC5C((s16)effect->angle);
        arithmetic = effect->origin_y;
        arithmetic += product >> 12;
        position->y.w.i = arithmetic;
    }
    {
        product = effect->color.c.r * effect->remaining_ticks;
        arithmetic = effect->initial_ticks;
        sprite->color.c.r = product / arithmetic;
    }
    {
        product = effect->color.c.g * effect->remaining_ticks;
        arithmetic = effect->initial_ticks;
        sprite->color.c.g = product / arithmetic;
    }
    {
        product = effect->color.c.b * effect->remaining_ticks;
        arithmetic = effect->initial_ticks;
        sprite->color.c.b = product / arithmetic;
    }
    life_left = (u16)effect->remaining_ticks - 1;
    effect->remaining_ticks = life_left;
    if ((life_left << 0x10) <= 0) {
        u16 *flag_word = &NODE_HEADER(effect)->flags;

        *flag_word |= 0x8000;
        particle_object_flags |= 0x8000;
    }
}
