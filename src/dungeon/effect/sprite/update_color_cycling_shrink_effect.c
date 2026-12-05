#include "shared/entity_height_offsets.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/sprite.h"
#include "sdk/libc.h"


extern s32 create_offset_color_effect(void *, ObjectPosition *, s16);
extern s32 create_channel_tinted_effect(void *, ObjectPosition *, s16, s32);
extern void *create_phase_colored_effect(void *, void *, s16, s16);

/* Animate a moving effect through color cycling, shrinking, and radial emission. */
void update_color_cycling_shrink_effect(ColorCyclingShrinkEffect *effect_arg, ObjectPosition *motion, SpriteFrameState *sprite_arg) {
    SpriteFrameState *sprite = sprite_arg;
    s16 color_step;
    s32 random_value;
    s16 state;
    s16 color_bits;
    s32 color_quarter_bias;
    s32 color_half;
    u32 color_shifted;
    s32 state_or_scale;
    s32 pos_x;
    s32 vel_x;
    s32 vel_y;
    s32 vel_z;
    s32 pos_y;
    s32 pos_z;
    u16 final_state;
    u16 state_ticks;
    u16 color_ticks;
    u16 angle;
    s32 scaled_magnitude;
    ColorCyclingShrinkEffect *effect;
    FacingTravelSpell *owner;
    u8 *magnitude_table;

    effect = effect_arg;
    owner = effect->owner;
    owner->active_child_count = (s16)(owner->active_child_count + 1);
    state_ticks = effect->elapsed_ticks;
    color_ticks = effect->color_step;
    effect->elapsed_ticks = state_ticks + 1;
    effect->color_step = (u16)(color_ticks + 1);
    angle = effect->orbit_angle;
    effect->orbit_angle = angle + 0x140;
    if (effect->phase != 0) {
        color_step = (s16)effect->color_step;
        color_step = (s16)(color_step % 7);
        color_step += 1;
        color_shifted = (u32)(color_step << 0x10);
        color_bits = (s16)(color_shifted >> 0x10);
        color_quarter_bias = color_bits;
        if (color_bits < 0) {
            color_quarter_bias += 3;
        }
        color_half = (s32)(color_bits + (color_shifted >> 0x1F)) >> 1;
        sprite->color.c.r = (s8)(((color_quarter_bias >> 2) << 7) + 0x40);
        sprite->color.c.g = (s8)(((s32)(((s16)color_half - (((s32)((s16)color_half
            + ((u32)(color_half << 0x10) >> 0x1F)) >> 1) * 2)) << 0x10) >> 9) + 0x40);
        sprite->color.c.b = (s8)(((s32)((color_bits - (color_half * 2)) << 0x10) >> 9) + 0x40);
    }
    sprite->angle_z = (u16)(sprite->angle_z + 0x300);
    state = effect->phase;
    switch (state) {
    case 0:
        pos_x = motion->x.v;
        vel_x = motion->velocity_x.v;
        vel_y = motion->velocity_y.v;
        vel_z = motion->velocity_z.v;
        motion->x.v = pos_x + vel_x;
        pos_y = motion->y.v;
        pos_z = motion->z.v;
        motion->y.v = pos_y + vel_y;
        motion->z.v = pos_z + vel_z;
        if (effect->elapsed_ticks < effect->duration) {
            return;
        }
        effect->elapsed_ticks = 0;
        effect->phase++;
        return;

    case 1:
        sprite->clut = 0;
        sprite->flags = (u16)(sprite->flags & 0xFEFF);
        state_or_scale = (0x19 - effect->elapsed_ticks) << 8;
        sprite->scale_y = state_or_scale;
        sprite->scale_x = state_or_scale;
        if (effect->elapsed_ticks < 0x10) {
            return;
        }
        random_value = (s16)rand();
        magnitude_table = entity_height_offsets;
        scaled_magnitude = magnitude_table[effect->target->species] * 3;
        create_channel_tinted_effect(effect, motion, (s16)random_value, 0 - (scaled_magnitude / 4));
        create_offset_color_effect(effect, motion, magnitude_table[effect->target->species]);
        effect->elapsed_ticks = 0;
        effect->phase++;
        return;

    case 2:
        create_phase_colored_effect(effect, motion, (s16)(rand() % 7), effect->orbit_angle);
        create_phase_colored_effect(effect, motion, (s16)(rand() % 7), (s16)(effect->orbit_angle + 0x400));
        create_phase_colored_effect(effect, motion, (s16)(rand() % 7), (s16)(effect->orbit_angle + 0x800));
        create_phase_colored_effect(effect, motion, (s16)(rand() % 7), (s16)(effect->orbit_angle + 0xC00));
        if (effect->elapsed_ticks < 0x30) {
            return;
        }
        effect->elapsed_ticks = 0;
        NODE_HEADER(effect)->flags |= 0x8000;
        final_state = effect->phase;
        {
            s32 global_flags = object_flag_block.flags;
            effect->phase = final_state + 1;
            object_flag_block.flags = global_flags | 0x8000;
        }
    }
}
