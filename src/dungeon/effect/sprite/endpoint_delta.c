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

/* Returns the end-minus-start difference shifted into the high halfword. */

/* Draw eight shaded lines with animated endpoints and insert them into the ordering table. */
s32 draw_animated_shaded_lines(SpiralEffectController *effect, SpriteFrameState *unused_sprite)
{
    GameWork *work = &g_game_work;
    ProjectedQuadScratch *scratch = PROJECTED_QUAD_SCRATCH;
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
        setlen(packet, GPU_LINE_G2_LENGTH);
        packet->code = GPU_LINE_G2;

        scratch->vertices[0].vx = effect->saved.x.w.i;
        scratch->vertices[0].vy = effect->saved.y.w.i;
        scratch->vertices[0].vz = effect->saved.z.w.i;
        angle = (i * 3 % 8) << 9;
        scratch->vertices[1].vx = effect->target[0].w.i + ((rsin(angle) * 2) >> 8);
        scratch->vertices[1].vy = effect->target[1].w.i + ((rcos(angle) * 2) >> 8);
        scratch->vertices[1].vz = effect->target[2].w.i;

        switch (effect->timer - 1) {
        case 0: case 1: case 2: case 3: case 4: case 5: case 6:
            delta.w.i = scratch->vertices[1].vx - scratch->vertices[0].vx;
            delta.w.frac = 0;
            delta.v >>= 3;
            delta.v *= effect->timer + 1;
            scratch->vertices[1].vx = scratch->vertices[0].vx + delta.w.i;
            delta.w.i = scratch->vertices[1].vy - scratch->vertices[0].vy;
            delta.w.frac = 0;
            delta.v >>= 3;
            delta.v *= effect->timer + 1;
            scratch->vertices[1].vy = scratch->vertices[0].vy + delta.w.i;
            delta.w.i = scratch->vertices[1].vz - scratch->vertices[0].vz;
            delta.w.frac = 0;
            delta.v >>= 3;
            delta.v *= effect->timer + 1;
            scratch->vertices[1].vz = scratch->vertices[0].vz + delta.w.i;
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
            delta.w.i = scratch->vertices[1].vx - scratch->vertices[0].vx;
            delta.w.frac = 0;
            delta.v >>= 3;
            delta.v *= effect->timer - 7;
            scratch->vertices[0].vx += delta.w.i;
            delta.w.i = scratch->vertices[1].vy - scratch->vertices[0].vy;
            delta.w.frac = 0;
            delta.v >>= 3;
            delta.v *= effect->timer - 7;
            scratch->vertices[0].vy += delta.w.i;
            delta.w.i = scratch->vertices[1].vz - scratch->vertices[0].vz;
            delta.w.frac = 0;
            delta.v >>= 3;
            delta.v *= effect->timer - 7;
            scratch->vertices[0].vz += delta.w.i;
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
        scratch->start_depth = RotTransPers(&scratch->vertices[0], &scratch->screen[0].word, depth_cue, gte_flag);
        scratch->end_depth = RotTransPers(&scratch->vertices[1], &scratch->screen[1].word, depth_cue, gte_flag);
        packet->x0 = scratch->screen[0].parts.x;
        packet->y0 = scratch->screen[0].parts.y;
        packet->x1 = scratch->screen[1].parts.x;
        packet->y1 = scratch->screen[1].parts.y;

        scratch->ot_index = (scratch->start_depth + scratch->end_depth) / 2;
        if (scratch->ot_index < GPU_ORDER_DEPTH_COUNT) {
            link = scratch->ordering_table[scratch->ot_index];
            packet->tag = (packet->tag & 0xFF000000) | (link & 0x00FFFFFF);
            scratch->ordering_table[scratch->ot_index] = (scratch->ordering_table[scratch->ot_index] & 0xFF000000) | ((u32)packet & 0x00FFFFFF);
        }
    }
    return 0;
}
