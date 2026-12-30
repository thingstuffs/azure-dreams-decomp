#include "shared/entity_height_offsets.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/sprite.h"
#include "sdk/libc.h"
#include "shared/direction.h"

enum {
    CYCLING_SPRITE_FLY = 0,
    CYCLING_SPRITE_SHRINK = 1,
    CYCLING_SPRITE_EMIT = 2
};

/* Animate a moving effect through color cycling, shrinking, and radial emission. */
void update_color_cycling_shrink_effect(ColorCyclingShrinkEffect *effect_arg, ObjectPosition *position,
                                        SpriteFrameState *sprite) {
    s16 color_step;
    s32 color_index;
    s16 color_bits;
    s32 color_quarter_bias;
    s32 color_half;
    u32 color_shifted;
    s32 scale;
    s32 pos_x;
    s32 vel_x;
    s32 vel_y;
    s32 vel_z;
    s32 pos_y;
    s32 pos_z;
    u16 color_ticks;
    s32 triple_height;
    ColorCyclingShrinkEffect *effect;
    u8 *height_offsets;
    s32 global_flags;

    effect = effect_arg;
    effect->owner->child_updates++;
    color_ticks = effect->color_step;
    effect->elapsed_ticks++;
    effect->color_step = color_ticks + 1;
    effect->orbit_angle += 0x140;
    if (effect->phase != CYCLING_SPRITE_FLY) {
        color_step = effect->color_step;
        color_step %= 7;
        color_step += 1;
        color_shifted = color_step << 16;
        color_bits = color_shifted >> 16;
        color_quarter_bias = color_bits;
        if (color_bits < 0) {
            color_quarter_bias += 3;
        }
        color_half = (s32)(color_bits + (color_shifted >> 31)) >> 1;
        sprite->color.c.r = ((color_quarter_bias >> 2) << 7) + 0x40;
        sprite->color.c.g =
            ((((s16)color_half - (((s32)((s16)color_half + ((u32)(color_half << 16) >> 31)) >> 1) * 2)) << 16) >> 9) +
            0x40;
        sprite->color.c.b = (((color_bits - (color_half * 2)) << 16) >> 9) + 0x40;
    }
    sprite->angle_z += 0x300;
    switch (effect->phase) {
    case CYCLING_SPRITE_FLY:
        pos_x = position->x.v;
        vel_x = position->velocity_x.v;
        vel_y = position->velocity_y.v;
        vel_z = position->velocity_z.v;
        position->x.v = pos_x + vel_x;
        pos_y = position->y.v;
        pos_z = position->z.v;
        position->y.v = pos_y + vel_y;
        position->z.v = pos_z + vel_z;
        if (effect->elapsed_ticks < effect->duration) {
            return;
        }
        effect->elapsed_ticks = 0;
        effect->phase++;
        return;

    case CYCLING_SPRITE_SHRINK:
        sprite->clut = 0;
        sprite->flags &= ~SPRITE_OWN_CLUT;
        scale = (25 - effect->elapsed_ticks) << 8;
        sprite->scale_x = sprite->scale_y = scale;
        if (effect->elapsed_ticks < 16) {
            return;
        }
        color_index = rand();
        height_offsets = entity_height_offsets;
        triple_height = height_offsets[effect->target->creature.species] * 3;
        create_channel_tinted_effect(effect, position, color_index, 0 - (triple_height / 4));
        create_offset_color_effect(effect, position, height_offsets[effect->target->creature.species]);
        effect->elapsed_ticks = 0;
        effect->phase++;
        return;

    case CYCLING_SPRITE_EMIT:
        create_phase_colored_effect(effect, position, rand() % 7, effect->orbit_angle);
        create_phase_colored_effect(effect, position, rand() % 7, (s16)(effect->orbit_angle + ANGLE_QUARTER_TURN));
        create_phase_colored_effect(effect, position, rand() % 7, (s16)(effect->orbit_angle + ANGLE_HALF_TURN));
        create_phase_colored_effect(effect, position, rand() % 7, (s16)(effect->orbit_angle + 0xC00));
        if (effect->elapsed_ticks < 48) {
            return;
        }
        effect->elapsed_ticks = 0;
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        global_flags = object_flag_block.flags;
        effect->phase++;
        object_flag_block.flags = global_flags | OBJECT_REMOVE_PENDING;
    }
}
