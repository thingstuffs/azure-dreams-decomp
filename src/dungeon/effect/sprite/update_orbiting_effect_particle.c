#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/sprite.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "slus.h"

typedef struct S_800D81D4_1 {
    u8 pad_00[0x2];
    s16 unk_02;
    u8 pad_04[0x2];
    s16 unk_06;
    s32 unk_08;
    u8 pad_0C[0x8];
    union { struct { s32 v; } at00; struct { u8 pad[0x2]; s16 v; } at02; } unk_14;   /* overlapping accesses */
} S_800D81D4_1;   /* p1 in update_orbiting_effect_particle */

/* Updates a rotating effect's motion, color, and lifetime. */
void update_orbiting_effect_particle(OrbitingEffectParticleBody *effect, S_800D81D4_1 *motion, SpriteFrameState *primitive_data) {
    s32 phase_index;
    s32 height_offset;
    SpriteFrameState *primitive= primitive_data;

    effect->ticks = effect->ticks - 1;
    advance_sprite_animation_and_textures(primitive);
    phase_index = effect->phase;
    switch (phase_index) {
    default:
        motion->unk_02 = (s16) (effect->origin.x + ((s32) (rsin(effect->angle) * effect->radius.w.i)
            >> 0xC));
        motion->unk_06 = (s16) (effect->origin.y + ((s32) (rcos(effect->angle) * effect->radius.w.i)
            >> 0xC));
        return;
    case 0:
        effect->ticks = 0x10U;
        height_offset = (rand() % 96) - 0x30;
        motion->unk_14.at00.v = (s32) ((s32) (height_offset << 0x10) / effect->ticks);
        effect->radius_step = (s32) ((s32) (SquareRoot0(0x900 - (height_offset * height_offset))
            << 0x10) / effect->ticks);
        effect->angle = rand();
        effect->phase++;
    case 1:
    {
        s32 motion_value;
        s32 motion_value_2;
        s32 motion_step;
        s32 motion_step_2;
        s32 color_step;

        motion->unk_08 = (s32) (motion->unk_08 + motion->unk_14.at00.v);
        motion_value_2 = effect->radius.v;
        motion_step_2 = effect->radius_step;
        color_step = 0x40000;
        effect->radius.v = motion_value_2 + motion_step_2;
        color_step |= 0x404;
        primitive->color.word = primitive->color.word + color_step;
        motion_step = effect->ticks;
        motion_value = 0x20 - motion_step;
        motion_step = effect->turn_direction;
        motion_value <<= 3;
        effect->angle = (s16) (effect->angle + (motion_value * motion_step));
        if (effect->ticks >= 0) {
            break;
        }
    }
        effect->ticks = 0x14U;
        effect->phase++;
        break;
    case 2:
        effect->angle = (s16) (effect->angle + (effect->turn_direction * 0x140));
        if (effect->ticks > 0) {
            break;
        }
        effect->ticks = 0x1CU;
        effect->phase++;
        break;
    case 3:
        motion->unk_08 = (s32) (motion->unk_08 - ((s32) motion->unk_14.at00.v >> 1));
        effect->radius.v = (s32) (effect->radius.v - ((s32) effect->radius_step >> 1));
        primitive->color.word = (s32) (primitive->color.word + 0x30303);
        effect->angle = (s16) (effect->angle + ((((0x1C - effect->ticks) * 8) + 0x140) * effect->turn_direction));
        if (effect->ticks > 0) {
            break;
        }
        effect->ticks = 0U;
        effect->phase++;
        break;
    case 4:
        effect->angle = (s16) (effect->angle + ((((0 - effect->ticks) * 0x10) + 0x1E0) * effect->turn_direction));
        primitive->color.word = (s32) (primitive->color.word + 0x40404);
        if ((u8) primitive->color.word < 0xF1U) {
            break;
        }
        primitive->tpage_abr = 0x60;
        motion->unk_14.at02.v = (s16) (0 - (rand() & 3));
        effect->phase++;
        break;
    case 5:
        motion->unk_08 = (s32) (motion->unk_08 + motion->unk_14.at00.v);
        motion->unk_14.at00.v = (s32) (motion->unk_14.at00.v - ((rand() & 0xFFF) << 6));
        effect->radius.v = (s32) (effect->radius.v - 0x8000);
        effect->angle = (s16) (effect->angle + ((((0 - effect->ticks) * 0x10) + 0x1E0) * effect->turn_direction));
        primitive->color.word = (s32) (primitive->color.word + 0xFFE7E7E8);
        if ((u8) primitive->color.word >= 0x18U) {
            break;
        }
        effect->phase++;
        break;
    case 6:
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        (*&object_flag_block.flags) = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
    }
    motion->unk_02 = (s16) (effect->origin.x + ((s32) (rsin(effect->angle) * effect->radius.w.i)
        >> 0xC));
    motion->unk_06 = (s16) (effect->origin.y + ((s32) (rcos(effect->angle) * effect->radius.w.i)
        >> 0xC));
    return;
}
