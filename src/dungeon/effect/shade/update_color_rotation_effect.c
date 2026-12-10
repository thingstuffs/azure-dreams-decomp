#include "slus.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "m2c_compat.h"
#include "records/Rec_D_80082E80.h"
#include "sdk/libc.h"
#include "dungeon/effect/shade.h"

void *create_random_rotation_effect(void *data_addr, ObjectPosition *position_addr, s32 direction);
s32 create_dimmed_copy_effect();

/* Update the effect's color, rotation, growth, motion, and phase transitions. */
void animate_color_cycling_sprite_burst(void *effect_arg, struct ObjectPosition *motion_arg, SpriteFrameState *visual) {
    ObjectPosition *motion = motion_arg;
    ColorCyclingBurstEffect *effect = (ColorCyclingBurstEffect *)effect_arg;
    s16 scale;
    s32 color_bits;
    s16 color_cycle;
    s16 angle;
    s16 next_tick;
    s16 phase;
    s16 elapsed;
    s16 duration;
    s32 color_bias;
    s32 half_color;
    s32 velocity_y;
    s32 velocity_z;
    s16 full_scale;
    s32 opposite_angle;
    s32 position_x;
    s32 random_value;
    s32 velocity_x;
    s32 opposite_bias;
    s32 random_bias;
    u16 burst_phase;
    u16 wait_phase;
    DirectedMovementSpell *owner;

    owner = effect->owner;
    owner->active_child_count = (u16) (owner->active_child_count + 1);
    next_tick = (s16) (effect->color_step + 1);
    color_cycle = next_tick;
    effect->elapsed_ticks++;
    effect->color_step = (u16) next_tick;
    color_cycle = (color_cycle % 7) + 1;
    advance_sprite_animation_and_textures(visual);
    color_bits = (s16) color_cycle;
    color_bias = color_bits;
    visual->angle_z = (u16) (visual->angle_z + 0x300);
    if (color_bits < 0) {
        color_bias = color_bits + 3;
    }
    half_color = color_bits / 2;
    visual->color.c.r = (s8) ((color_bias >> 2) << 7);
    visual->color.c.g = (s8) ((s32) (((s16) half_color - (((s32) ((s16) half_color + ((u32) (half_color << 0x10) >> 0x1F)) >> 1) * 2)) << 0x10) >> 9);
    visual->color.c.b = (s8) ((s32) ((color_bits - (half_color * 2)) << 0x10) >> 9);
    phase = effect->phase;
    wait_phase = effect->phase;
    switch (phase) {
    case 0:
        full_scale = 0x1400;
        scale = (full_scale / effect->duration) * effect->elapsed_ticks;
        visual->scale_y = scale;
        visual->scale_x = scale;
        position_x = motion->x.v;
        velocity_x = motion->velocity_x.v;
        velocity_y = motion->velocity_y.v;
        velocity_z = motion->velocity_z.v;
        motion->x.v = position_x + velocity_x;
        motion->y.v = (s32) (motion->y.v + velocity_y);
        motion->z.v = (s32) (motion->z.v + velocity_z);
        elapsed = effect->elapsed_ticks;
        duration = effect->duration;
        if (elapsed < duration) {
            return;
        }
        burst_phase = effect->phase;
        effect->elapsed_ticks = 0U;
        effect->phase = burst_phase + 1;
        return;
    case 1:
        if (effect->elapsed_ticks < 0xC) {
            return;
        }
        effect->phase = wait_phase + 1;
        effect->elapsed_ticks = 0;
        return;
    case 2:
        create_dimmed_copy_effect(effect, motion, visual);
        random_bias = rand();
        random_value = random_bias;
        angle = (random_value % 4096);
        create_random_rotation_effect(effect, motion, angle);
        opposite_angle = angle + 0x800;
        opposite_bias = opposite_angle;
        if (opposite_angle < 0) {
            opposite_bias = angle + 0x17FF;
        }
        create_random_rotation_effect(effect, motion, (s16) (opposite_angle - ((opposite_bias >> 0xC) << 0xC)));
        if (effect->elapsed_ticks < 0x21) {
            return;
        }
        burst_phase = effect->phase;
        effect->elapsed_ticks = 0U;
        effect->phase = burst_phase + 1;
        return;
    case 3:
        if (visual->flags & 0x6000) {
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        return;
    }
}
