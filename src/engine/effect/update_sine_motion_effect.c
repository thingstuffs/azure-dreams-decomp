#include "shared/sprite_frame_state.h"
#include "slus/jtbl_800517CC.h"
#include "shared/object_flags.h"

#include "common.h"
#include "shared/object_node.h"

/* Rodata owner: the row's switch emits its jump table(s) into this object's .rodata,
 * placed at the retail address by config/slus_modules.json (assets/800.bin carve). */

#include "engine/effect.h"
#include "slus.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"

/* Advances a triggered sprite through curved and oscillating motion, then detaches it from its parent. */
void update_sine_motion_effect(
    EffectState800517CC *effect,
    ObjectPosition *motion,
    SpriteFrameState *color)
{
    u32 state_index;
    s32 cos_value;
    s32 accel;
    s32 displacement;
    s32 center_offset;
    s32 round_bias;
    s32 next_vx;
    s32 accel_4;
    s32 displacement_4;
    s32 center_offset_4;
    s32 round_bias_4;
    s32 next_vy;
    s32 cos_value_2;
    s32 accel_3;
    s32 displacement_3;
    s32 center_offset_3;
    s32 round_bias_3;
    s32 next_vx_2;
    s32 accel_2;
    s32 displacement_2;
    s32 center_offset_2;
    s32 round_bias_2;
    s32 next_vy_2;

    effect->timer++;
    advance_sprite_animation_and_textures(color);

    state_index = effect->state;
    switch (state_index) {
    case 0:
        if (effect->trigger != 0) {
            effect->trigger = 0;
            effect->timer = 0;
            effect->state = (u16)effect->state + 1;
        }
        return;
    case 1:
        if ((s16)effect->timer >= 0x60) {
            effect->timer = 0;
            effect->state = (u16)effect->state + 1;
        }
        return;
    case 2:
        motion->x.v = 0x01A00000 - ((rsin((s16)effect->timer << 4) >> 4) << 16);
        motion->y.v = ((rcos((s16)effect->timer << 4) >> 4) << 14) + 0x00200000;
        if ((s16)effect->timer >= 0x40) {
            effect->timer = 0;
            effect->state = (u16)effect->state + 1;
        }
        return;
    case 3:
        motion->x.v = 0x00C00000 - ((rcos((s16)effect->timer << 5) >> 4) << 13);
        motion->y.v = ((rsin((s16)effect->timer << 5) >> 4) << 12) + 0x00200000;
        if ((s16)effect->timer >= 0x20) {
            motion->z.v = 0x00800000;
            effect->wait = (rand() % 64) + 0x20;
            effect->timer = 0;
            effect->state = (u16)effect->state + 1;
        }
        return;
    case 4:
        if ((s16)effect->timer >= effect->wait) {
            s32 next_state = (u16)effect->state + 1;
            effect->timer = 0;
            effect->state = next_state;
        }
        if (effect->trigger != 0) {
            effect->trigger = 0;
            effect->timer = 0;
            effect->state = 7;
        }
        return;
    case 5:
        cos_value = rcos(((s16)effect->timer + 0x100) << 3) >> 4;
        accel = (cos_value * 3) << 11;
        displacement = motion->x.v;
        center_offset = (s32)0xFF280000;
        displacement += center_offset;
        accel -= displacement;
        round_bias = (s32)((u32)accel >> 31);
        accel += round_bias;
        accel >>= 1;
        next_vx = motion->velocity_x.v + accel;
        motion->velocity_x.v = next_vx;
        motion->x.v = (motion->x.v + next_vx);

        accel_4 = rcos((s16)effect->timer << 3) >> 4;
        accel_4 <<= 10;
        displacement_4 = motion->y.v;
        center_offset_4 = (s32)0xFFD40000;
        displacement_4 += center_offset_4;
        accel_4 -= displacement_4;
        round_bias_4 = (s32)((u32)accel_4 >> 31);
        accel_4 += round_bias_4;
        accel_4 >>= 1;
        next_vy = motion->velocity_y.v + accel_4;
        motion->velocity_y.v = next_vy;
        motion->y.v = (motion->y.v + next_vy);

        if ((s16)effect->timer >= 0x100) {
            s32 next_state = (u16)effect->state + 1;
            effect->timer = 0;
            effect->state = next_state;
        }
        if (effect->trigger != 0) {
            effect->trigger = 0;
            effect->timer = 0;
            effect->state = 7;
        }
        return;
    case 6:
        cos_value_2 = rcos((s16)effect->timer << 4) >> 4;
        accel_3 = (cos_value_2 * 3) << 11;
        displacement_3 = motion->x.v;
        center_offset_3 = (s32)0xFF280000;
        displacement_3 += center_offset_3;
        accel_3 -= displacement_3;
        round_bias_3 = (s32)((u32)accel_3 >> 31);
        accel_3 += round_bias_3;
        accel_3 >>= 1;
        next_vx_2 = motion->velocity_x.v + accel_3;
        motion->velocity_x.v = next_vx_2;
        motion->x.v = (motion->x.v + next_vx_2);

        accel_2 = rcos(((s16)effect->timer + 0x80) << 4) >> 4;
        accel_2 <<= 10;
        displacement_2 = motion->y.v;
        center_offset_2 = (s32)0xFFD40000;
        displacement_2 += center_offset_2;
        accel_2 -= displacement_2;
        round_bias_2 = (s32)((u32)accel_2 >> 31);
        accel_2 += round_bias_2;
        accel_2 >>= 1;
        next_vy_2 = motion->velocity_y.v + accel_2;
        motion->velocity_y.v = next_vy_2;
        motion->y.v = (motion->y.v + next_vy_2);

        if ((s16)effect->timer >= 0x80) {
            effect->wait = (rand() % 64) + 0x20;
            effect->timer = 0;
            effect->state = 4;
        }

        if (effect->trigger != 0) {
            effect->trigger = 0;
            effect->timer = 0;
            effect->state = 7;
        }
        return;
    case 7:
        motion->x.v += (s32)0xFFF40000;
        motion->y.v += 0x00020000;
        if ((s16)effect->timer < 0x40) {
            return;
        }
        break;
    default:
        color->color.c.b = 0;
        color->color.c.g = 0;
        color->color.c.r = 0;
    }

    effect->parent->child1 = 0;
    effect->parent->finished++;
    {
        u16 *flags = &NODE_HEADER(effect)->flags;
        *flags |= NODE_REMOVE;
    }
    D_800814A0 |= OBJECT_REMOVE_PENDING;
}
