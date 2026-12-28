#include "shared/sprite_frame_state.h"
#include "slus/jtbl_800517CC.h"
#include "shared/object_flags.h"

#include "common.h"
#include "shared/object_node.h"

#include "engine/effect.h"
#include "slus.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"
#include "slus/jtbl_80052144.h"

/* SineMotionBody.state. */
enum SineMotionPhase {
    SINE_MOTION_WAIT_TRIGGER = 0,
    SINE_MOTION_DELAY = 1, /* 96 ticks */
    SINE_MOTION_FLY_IN = 2, /* a quarter of a sine wave */
    SINE_MOTION_TURN = 3,
    SINE_MOTION_REST = 4, /* for SineMotionBody.wait ticks */
    SINE_MOTION_SWING_OUT = 5, /* in a straight line to the other end */
    SINE_MOTION_SWING_BACK = 6, /* then REST again */
    SINE_MOTION_LEAVE = 7,
};

/* Mark the sine motion node's body when the node's callback is update_sine_motion_effect. */
void trigger_sine_motion_effect(ObjectNodeHeader *node)
{
    if (node->update_callback == update_sine_motion_effect) {
        SineMotionBody *effect = NODE_BODY(node);

        effect->trigger = 1;
    }
}

/* Advances a triggered sprite through curved and oscillating motion, then detaches it from its parent. */
void update_sine_motion_effect(
    SineMotionBody *effect,
    ObjectPosition *motion,
    SpriteFrameState *sprite)
{
    s32 cos_value;
    s32 accel;
    s32 displacement;
    s32 center_offset;
    s32 round_bias;
    s32 next_vx;
    s32 accel_4;
    s32 displacement_4;
    s32 round_bias_4;
    s32 next_vy;
    s32 cos_value_2;
    s32 accel_3;
    s32 displacement_3;
    s32 center_offset_3;
    s32 next_vx_2;
    s32 accel_2;
    s32 displacement_2;
    s32 round_bias_2;
    s32 next_vy_2;

    effect->timer++;
    advance_sprite_animation_and_textures(sprite);

    switch (effect->state) {
    case SINE_MOTION_WAIT_TRIGGER:
        if (effect->trigger != 0) {
            effect->trigger = 0;
            effect->timer = 0;
            effect->state++;
        }
        return;
    case SINE_MOTION_DELAY:
        if (effect->timer >= 0x60) {
            effect->timer = 0;
            effect->state++;
        }
        return;
    case SINE_MOTION_FLY_IN:
        motion->x.v = 0x01A00000 - ((rsin(effect->timer << 4) >> 4) << 16);
        motion->y.v = ((rcos(effect->timer << 4) >> 4) << 14) + 0x00200000;
        if (effect->timer >= 0x40) {
            effect->timer = 0;
            effect->state++;
        }
        return;
    case SINE_MOTION_TURN:
        motion->x.v = 0x00C00000 - ((rcos(effect->timer << 5) >> 4) << 13);
        motion->y.v = ((rsin(effect->timer << 5) >> 4) << 12) + 0x00200000;
        if (effect->timer >= 0x20) {
            motion->z.v = WORLD_UNITS(128);
            effect->wait = (rand() % 64) + 0x20;
            effect->timer = 0;
            effect->state++;
        }
        return;
    case SINE_MOTION_REST:
        if (effect->timer >= effect->wait) {
            s32 next_state = (u16)effect->state + 1;
            effect->timer = 0;
            effect->state = next_state;
        }
        if (effect->trigger != 0) {
            effect->trigger = 0;
            effect->timer = 0;
            effect->state = SINE_MOTION_LEAVE;
        }
        return;
    case SINE_MOTION_SWING_OUT:
        cos_value = rcos((effect->timer + 0x100) << 3) >> 4;
        accel = (cos_value * 3) << 11;
        displacement = motion->x.v;
        center_offset = 0xFF280000;
        displacement += center_offset;
        accel -= displacement;
        round_bias = (u32)accel >> 31;
        accel += round_bias;
        accel >>= 1;
        next_vx = motion->velocity_x.v + accel;
        motion->velocity_x.v = next_vx;
        motion->x.v += next_vx;

        accel_4 = rcos(effect->timer << 3) >> 4;
        accel_4 <<= 10;
        displacement_4 = motion->y.v;
        center_offset = 0xFFD40000;
        displacement_4 += center_offset;
        accel_4 -= displacement_4;
        round_bias_4 = (u32)accel_4 >> 31;
        accel_4 += round_bias_4;
        accel_4 >>= 1;
        next_vy = motion->velocity_y.v + accel_4;
        motion->velocity_y.v = next_vy;
        motion->y.v += next_vy;

        if (effect->timer >= 0x100) {
            s32 next_state = (u16)effect->state + 1;
            effect->timer = 0;
            effect->state = next_state;
        }
        if (effect->trigger != 0) {
            effect->trigger = 0;
            effect->timer = 0;
            effect->state = SINE_MOTION_LEAVE;
        }
        return;
    case SINE_MOTION_SWING_BACK:
        cos_value_2 = rcos(effect->timer << 4) >> 4;
        accel_3 = (cos_value_2 * 3) << 11;
        displacement_3 = motion->x.v;
        center_offset_3 = 0xFF280000;
        displacement_3 += center_offset_3;
        accel_3 -= displacement_3;
        round_bias = (u32)accel_3 >> 31;
        accel_3 += round_bias;
        accel_3 >>= 1;
        next_vx_2 = motion->velocity_x.v + accel_3;
        motion->velocity_x.v = next_vx_2;
        motion->x.v += next_vx_2;

        accel_2 = rcos((effect->timer + 0x80) << 4) >> 4;
        accel_2 <<= 10;
        displacement_2 = motion->y.v;
        center_offset = 0xFFD40000;
        displacement_2 += center_offset;
        accel_2 -= displacement_2;
        round_bias_2 = (u32)accel_2 >> 31;
        accel_2 += round_bias_2;
        accel_2 >>= 1;
        next_vy_2 = motion->velocity_y.v + accel_2;
        motion->velocity_y.v = next_vy_2;
        motion->y.v += next_vy_2;

        if (effect->timer >= 0x80) {
            effect->wait = (rand() % 64) + 0x20;
            effect->timer = 0;
            effect->state = SINE_MOTION_REST;
        }

        if (effect->trigger != 0) {
            effect->trigger = 0;
            effect->timer = 0;
            effect->state = SINE_MOTION_LEAVE;
        }
        return;
    case SINE_MOTION_LEAVE:
        motion->x.v += WORLD_UNITS(-12);
        motion->y.v += WORLD_UNITS(2);
        if (effect->timer < 0x40) {
            return;
        }
        break;
    default:
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
    }

    effect->parent->child1 = 0;
    effect->parent->finished++;
    {
        u16 *flags = &NODE_HEADER(effect)->flags;
        *flags |= NODE_REMOVE;
    }
    object_removal_flags |= OBJECT_REMOVE_PENDING;
}
