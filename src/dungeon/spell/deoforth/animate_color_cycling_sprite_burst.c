#include "slus.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "sdk/libc.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect/shade/color_cycling_sprite_burst.h"
#include "shared/direction.h"

enum {
    COLOR_BURST_GROW_AND_MOVE = 0,
    COLOR_BURST_PAUSE = 1,
    COLOR_BURST_EMIT = 2,
    COLOR_BURST_FINISH_ANIMATION = 3
};

/* Update the effect's color, rotation, growth, motion, and phase transitions. */
void animate_color_cycling_sprite_burst(ColorCyclingBurstEffect *effect, struct ObjectPosition *position,
                                        SpriteFrameState *sprite) {
    s16 scale;
    s32 color_bits;
    s16 color_cycle;
    s16 angle;
    s16 next_color_step;
    s16 phase;
    s32 color_bias;
    s16 half_color;
    s16 channel_bit;
    s32 velocity_y;
    s32 velocity_z;
    s32 opposite_angle;
    s32 position_x;
    s32 velocity_x;
    s32 opposite_bias;
    s32 roll;
    u16 wait_phase;

    effect->owner->child_updates++;
    next_color_step = effect->color_step + 1;
    color_cycle = next_color_step;
    effect->elapsed_ticks++;
    effect->color_step = next_color_step;
    color_cycle = (color_cycle % 7) + 1;
    advance_sprite_animation_and_textures(sprite);
    color_bits = color_cycle;
    color_bias = color_bits;
    sprite->angle_z += 0x300;
    if (color_bits < 0) {
        color_bias = color_bits + 3;
    }
    half_color = color_bits / 2;
    sprite->color.c.r = (color_bias >> 2) << 7;
    channel_bit = half_color % 2;
    sprite->color.c.g = channel_bit * COLOR_NEUTRAL_LEVEL;
    channel_bit = color_bits % 2;
    sprite->color.c.b = channel_bit * COLOR_NEUTRAL_LEVEL;
    phase = effect->phase;
    wait_phase = effect->phase;
    switch (phase) {
    case COLOR_BURST_GROW_AND_MOVE:
        scale = (0x1400 / effect->duration) * effect->elapsed_ticks;
        sprite->scale_x = sprite->scale_y = scale;
        position_x = position->x.v;
        velocity_x = position->velocity_x.v;
        velocity_y = position->velocity_y.v;
        velocity_z = position->velocity_z.v;
        position->x.v = position_x + velocity_x;
        position->y.v += velocity_y;
        position->z.v += velocity_z;
        if (effect->elapsed_ticks < effect->duration) {
            return;
        }
        effect->elapsed_ticks = 0;
        effect->phase++;
        return;
    case COLOR_BURST_PAUSE:
        if (effect->elapsed_ticks < 12) {
            return;
        }
        effect->phase = wait_phase + 1;
        effect->elapsed_ticks = 0;
        return;
    case COLOR_BURST_EMIT:
        create_dimmed_copy_effect(effect, position, sprite);
        roll = rand();
        angle = roll % ANGLE_FULL_TURN;
        create_random_rotation_effect(effect, position, angle);
        opposite_angle = angle + ANGLE_HALF_TURN;
        opposite_bias = opposite_angle;
        if (opposite_angle < 0) {
            opposite_bias = angle + 0x17FF;
        }
        create_random_rotation_effect(effect, position, opposite_angle - ((opposite_bias >> 12) << 12));
        if (effect->elapsed_ticks < 33) {
            return;
        }
        effect->elapsed_ticks = 0;
        effect->phase++;
        return;
    case COLOR_BURST_FINISH_ANIMATION:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            NODE_MARK_REMOVE(effect);
        }
        return;
    }
}
