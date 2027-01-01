#include "shared/gpu_packets.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/sprite.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/libgte_matrix.h"
#include "dungeon/effect/orbit_burst_spell.h"
#include "sdk/libgpu_packets.h"
#include "engine/graphics/sprite_scratch.h"
#include "dungeon/effect.h"

static inline s32 wrap_angle(s32 angle) {
    return angle % ANGLE_FULL_TURN;
}

/* Draws a shaded, textured cylindrical wall using 16 quads. */
s32 draw_shaded_textured_cylinder(OrbitBurstSpell *spell, ObjectPosition *center, SpriteFrameState *unused_sprite,
                                  s16 rotation, s32 height, s16 radius, u8 blend_mode, u8 brightness) {
    ProjectedQuadScratch *scratch = PROJECTED_QUAD_SCRATCH;
    s16 edge_z;
    s16 segment;
    GameWork *game = &g_game_work;

    scratch->ordering_table = &game->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    edge_z = center->z.w.i - height + 1;
    scratch->vertices[0].vz = scratch->vertices[1].vz = edge_z;
    edge_z = center->z.w.i;
    scratch->vertices[2].vz = edge_z;
    scratch->vertices[3].vz = edge_z;

    for (segment = 0; segment < 16; segment++) {
        u32 depth;
        POLY_GT4 *prim;
        GpuContext *context;
        s32 angle_offset;
        s32 angle;

        context = game->draw_buffer;
        prim = context->packetCursor;

        context->packetCursor = prim + 1;
        setlen(prim, GPU_POLY_GT4_LENGTH);
        prim->code = GPU_POLY_GT4;

        if (blend_mode == CYLINDER_OPAQUE) {
            prim->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_HALF, GLOW_PAGE_X, GLOW_PAGE_Y);
        } else {
            prim->code = GPU_POLY_GT4 | GPU_CODE_SEMI_TRANS;
            prim->tpage =
                GetTPage(TEXTURE_4BIT, blend_mode, GLOW_PAGE_X, GLOW_PAGE_Y);
        }

        prim->clut = CLUT_ID(EFFECT_PALETTE_BASE_X, EFFECT_PALETTE_ROW_Y);
        prim->u0 = 0;
        prim->v0 = GLOW_WINDOW_Y;
        prim->u1 = GLOW_LAST_TEXEL;
        prim->v1 = GLOW_WINDOW_Y;
        prim->u2 = 0;
        prim->u3 = GLOW_LAST_TEXEL;
        prim->r0 = 0;
        prim->g0 = 0;
        prim->b0 = 0;
        prim->r1 = 0;
        prim->g1 = 0;
        prim->b1 = 0;
        prim->r2 = brightness;
        prim->g2 = brightness;
        prim->b2 = brightness;
        prim->r3 = brightness;
        prim->g3 = brightness;
        prim->b3 = brightness;

        angle_offset = segment * 0x100;
        prim->v2 = 191;
        prim->v3 = 191;
        angle = wrap_angle(angle_offset + rotation);

        scratch->vertices[2].vx = center->x.w.i +
                                  ((rsin(angle) >> 4) * radius >> 8);
        scratch->vertices[0].vx = scratch->vertices[2].vx;

        scratch->vertices[3].vx =
            center->x.w.i + ((rsin((((segment + 1) % 16) * 0x100 + rotation) % ANGLE_FULL_TURN) >> 4) * radius >> 8);
        scratch->vertices[1].vx = scratch->vertices[3].vx;

        scratch->vertices[2].vy = center->y.w.i +
                                  ((rcos(angle) >> 4) * radius >> 8);
        scratch->vertices[0].vy = scratch->vertices[2].vy;

        scratch->vertices[3].vy =
            center->y.w.i + ((rcos((((segment + 1) % 16) * 0x100 + rotation) % ANGLE_FULL_TURN) >> 4) * radius >> 8);
        scratch->vertices[1].vy = scratch->vertices[3].vy;

        scratch->ot_index = RotAverage4(
            &scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
            &scratch->screen[0].word, &scratch->screen[1].word, &scratch->screen[2].word, &scratch->screen[3].word,
            &scratch->depth_cue, &scratch->gte_flag);

        prim->x0 = scratch->screen[0].parts.x;
        prim->y0 = scratch->screen[0].parts.y;
        prim->x1 = scratch->screen[1].parts.x;
        prim->y1 = scratch->screen[1].parts.y;
        prim->x2 = scratch->screen[2].parts.x;
        prim->y2 = scratch->screen[2].parts.y;
        prim->x3 = scratch->screen[3].parts.x;
        prim->y3 = scratch->screen[3].parts.y;

        depth = scratch->ot_index;

        if (depth < GPU_ORDER_DEPTH_LIMIT) {
            addPrim(&scratch->ordering_table[scratch->ot_index], prim);
        }
    }

    return 0;
}
