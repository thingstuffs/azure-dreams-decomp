/* Animated endpoints and depth-sorted shaded line rendering. */
#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/game_work.h"
#include "dungeon/effect/sprite.h"
#include "engine/graphics/sprite_scratch.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgte.h"
#include "dungeon/effect/projected_quad_scratch.h"

typedef struct AnimatedLineScratch {
    u8 pad_00[0x18];
    u32 *ordering_table;
    u8 pad_1C[0x48];
    u16 start_x;
    u16 start_y;
    u16 start_z;
    u8 pad_6A[0x2];
    u16 end_x;
    u16 end_y;
    u16 end_z;
    u8 pad_72[0x12];
    s32 depth_cue; /* RotTransPers depth-cue output */
    s32 gte_flag; /* RotTransPers GTE flag output */
    u8 pad_8C[0x28];
    s32 mean_depth;
    u8 pad_B8[0x20];
    ScratchPair screen[2];
    u8 pad_E0[0x14];
    s32 start_depth;
    s32 end_depth;
} AnimatedLineScratch;

/* Returns the end-minus-start difference shifted into the high halfword. */

/* Draw eight shaded lines with animated endpoints and insert them into the ordering table. */
s32 draw_animated_shaded_lines(SpiralEffectController *effect, SpriteFrameState *unused_sprite)
{
    GameWork *work = &g_game_work;
    AnimatedLineScratch *scratch = (AnimatedLineScratch *)0x1F800000;
    LINE_G2 *packet;
    void *depth_cue = NULL;
    void *gte_flag = NULL;
    Fixed1616 delta;
    s32 red_step = 15;
    s32 blue_step = 23;
    s32 full_red = 0x7F;
    s32 angle;
    s32 timer;
    s32 step;
    s32 color;
    s32 i;
    u32 link;

    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    for (i = 7; i >= 0; i--) {
        packet = work->draw_buffer->packetCursor;
        work->draw_buffer->packetCursor = packet + 1;
        setlen(packet, 4);
        packet->code = 0x50;

        scratch->start_x = effect->saved.x.w.i;
        scratch->start_y = effect->saved.y.w.i;
        scratch->start_z = effect->saved.z.w.i;
        angle = (i * 3 % 8) << 9;
        scratch->end_x = effect->target[0].w.i + ((rsin(angle) * 2) >> 8);
        scratch->end_y = effect->target[1].w.i + ((rcos(angle) * 2) >> 8);
        scratch->end_z = effect->target[2].w.i;

        switch (effect->timer - 1) {
        case 0: case 1: case 2: case 3: case 4: case 5: case 6:
            delta.w.i = scratch->end_x - scratch->start_x;
            delta.w.frac = 0;
            delta.v >>= 3;
            delta.v *= effect->timer + 1;
            scratch->end_x = scratch->start_x + delta.w.i;
            delta.w.i = scratch->end_y - scratch->start_y;
            delta.w.frac = 0;
            delta.v >>= 3;
            delta.v *= effect->timer + 1;
            scratch->end_y = scratch->start_y + delta.w.i;
            delta.w.i = scratch->end_z - scratch->start_z;
            delta.w.frac = 0;
            delta.v >>= 3;
            delta.v *= effect->timer + 1;
            scratch->end_z = scratch->start_z + delta.w.i;
            color = 0x40;
            timer = effect->timer;
            packet->r0 = color;
            packet->g0 = color;
            packet->b0 = color;
            packet->g1 = color - (7 - timer) * 8;
            packet->r1 = 0x40 + (timer + 1) * red_step;
            packet->b1 = 0x40 + (timer + 1) * blue_step;
            break;
        case 7:
            packet->r0 = 0x40;
            packet->g0 = 0x40;
            packet->b0 = 0x40;
            packet->r1 = full_red;
            packet->g1 = 0;
            packet->b1 = 0xFF;
            break;
        case 8: case 9: case 10: case 11: case 12: case 13: case 14:
            delta.w.i = scratch->end_x - scratch->start_x;
            delta.w.frac = 0;
            delta.v >>= 3;
            delta.v *= effect->timer - 7;
            scratch->start_x += delta.w.i;
            delta.w.i = scratch->end_y - scratch->start_y;
            delta.w.frac = 0;
            delta.v >>= 3;
            delta.v *= effect->timer - 7;
            scratch->start_y += delta.w.i;
            delta.w.i = scratch->end_z - scratch->start_z;
            delta.w.frac = 0;
            delta.v >>= 3;
            delta.v *= effect->timer - 7;
            scratch->start_z += delta.w.i;
            timer = effect->timer;
            step = timer - 7;
            packet->r1 = full_red;
            packet->g1 = 0;
            timer = red_step - timer;
            timer *= 8;
            packet->b1 = 0xFF;
            packet->r0 = 0x40 + step * red_step;
            packet->g0 = timer;
            packet->b0 = 0x40 + step * blue_step;
            break;
        }

        depth_cue = &scratch->depth_cue;
        gte_flag = &scratch->gte_flag;
        scratch->start_depth = RotTransPers(&scratch->start_x, &scratch->screen[0].word, depth_cue, gte_flag);
        scratch->end_depth = RotTransPers(&scratch->end_x, &scratch->screen[1].word, depth_cue, gte_flag);
        packet->x0 = scratch->screen[0].parts.x;
        packet->y0 = scratch->screen[0].parts.y;
        packet->x1 = scratch->screen[1].parts.x;
        packet->y1 = scratch->screen[1].parts.y;

        scratch->mean_depth = (scratch->start_depth + scratch->end_depth) / 2;
        if ((u32)scratch->mean_depth < 0x1E0) {
            link = scratch->ordering_table[scratch->mean_depth];
            packet->tag = (packet->tag & 0xFF000000) | (link & 0x00FFFFFF);
            scratch->ordering_table[scratch->mean_depth] = (scratch->ordering_table[scratch->mean_depth] & 0xFF000000) | ((u32)packet & 0x00FFFFFF);
        }
    }
    return 0;
}
