#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgte.h"



#define BLACK_GLOW_CORNER(poly, n) {                                         \
    (poly)->r##n = 0;                                                        \
    (poly)->g##n = 0;                                                        \
    (poly)->b##n = 0;                                                        \
}

#define SET_GLOW_QUADRANT(v, centre, outer_x, outer_y, outer_z) {            \
    u16 coord;                                                               \
                                                                             \
    coord = (centre)->x.w.i;                                                 \
    (v)[0].vx = (v)[2].vx = coord;                                           \
    coord = (outer_x);                                                       \
    (v)[1].vx = (v)[3].vx = coord;                                           \
    coord = (centre)->y.w.i;                                                 \
    (v)[0].vy = (v)[2].vy = coord;                                           \
    coord = (outer_y);                                                       \
    (v)[1].vy = (v)[3].vy = coord;                                           \
    coord = (centre)->z.w.i;                                                 \
    (v)[0].vz = (v)[1].vz = coord;                                           \
    coord = (outer_z);                                                       \
    (v)[2].vz = (v)[3].vz = coord;                                           \
}

#define COPY_GLOW_POINT(poly, points, n) {                                   \
    (poly)->x##n = (points)[n].parts.x;                                      \
    (poly)->y##n = (points)[n].parts.y;                                      \
}

#define BUILD_GLOW_MODE(state, mode, window, size, depth, blend) {                \
    GpuContext *buffer = (state)->draw_buffer;                                    \
                                                                                  \
    (window).h = (size);                                                          \
    (window).w = (size);                                                          \
    (mode) = buffer->packetCursor;                                                \
    buffer->packetCursor = (mode) + 1;                                            \
    SetDrawMode(mode, 0, GPU_DITHER_OFF,                                                       \
                GetTPage((depth), (blend), GLOW_PAGE_X, GLOW_PAGE_Y), &(window)); \
}

/* Draw the glow, while it grows and shrinks, as four camera-facing quads lit at their shared centre. */
s32 draw_four_shaded_quads(OffsetColorEffectBody *effect, ObjectPosition *position, SpriteFrameState *unused_sprite)
{
    ProjectedQuadScratch *scratch;
    POLY_GT4 *packet;
    DR_MODE *restore_mode;
    DR_MODE *tile_mode;
    GpuContext *render_ctx;
    GameWork *render_state;
    u32 y_extent;
    u32 x_extent;
    u32 depth;
    s32 quad_index;
    s32 angle;
    u16 texture_v;
    RECT tile_window;
    RECT full_window;

    render_state = &g_game_work;
    scratch = PROJECTED_QUAD_SCRATCH;
    angle = render_state->view.camera_rotation.parts.viewAngle;
    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    x_extent = (u32)((rcos(angle) >> 4) * (s16)effect->extent) >> 8;
    y_extent = (u32)((rsin(angle) >> 4) * (s16)effect->extent) >> 8;
    texture_v = (effect->elapsed_ticks % GLOW_FRAMES) << GLOW_V_SHIFT;

    quad_index = GLOW_LOWER_RIGHT;
    do {
        render_ctx = render_state->draw_buffer;
        packet = render_ctx->packetCursor;
        render_ctx->packetCursor = packet + 1;

        setlen(packet, GPU_POLY_GT4_LENGTH);
        packet->code = GPU_POLY_GT4 | GPU_CODE_SEMI_TRANS;
        packet->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, GLOW_PAGE_X, GLOW_PAGE_Y);
        packet->clut = effect->clut;
        packet->u0 = 0;
        packet->v0 = texture_v;
        packet->u1 = GLOW_LAST_TEXEL;
        packet->v1 = texture_v;
        packet->u2 = GLOW_LAST_TEXEL;
        packet->v2 = texture_v + GLOW_LAST_TEXEL;
        packet->v3 = texture_v + GLOW_LAST_TEXEL;
        packet->u3 = 0;

        packet->r0 = effect->brightness;
        packet->g0 = effect->brightness;
        packet->b0 = effect->brightness;
        BLACK_GLOW_CORNER(packet, 1);
        BLACK_GLOW_CORNER(packet, 2);
        BLACK_GLOW_CORNER(packet, 3);

        switch (quad_index) {
        case GLOW_LOWER_RIGHT:
            SET_GLOW_QUADRANT(scratch->vertices, position,
                              position->x.w.i + x_extent,
                              position->y.w.i - y_extent,
                              position->z.w.i + effect->extent);
            break;
        case GLOW_LOWER_LEFT:
            SET_GLOW_QUADRANT(scratch->vertices, position,
                              position->x.w.i - x_extent,
                              position->y.w.i + y_extent,
                              position->z.w.i + effect->extent);
            break;
        case GLOW_UPPER_RIGHT:
            SET_GLOW_QUADRANT(scratch->vertices, position,
                              position->x.w.i + x_extent,
                              position->y.w.i - y_extent,
                              position->z.w.i - effect->extent);
            break;
        case GLOW_UPPER_LEFT:
            SET_GLOW_QUADRANT(scratch->vertices, position,
                              position->x.w.i - x_extent,
                              position->y.w.i + y_extent,
                              position->z.w.i - effect->extent);
            break;
        }

        depth = RotAverage4(
            &scratch->vertices[0], &scratch->vertices[1],
            &scratch->vertices[2], &scratch->vertices[3],
            &scratch->screen[0].word, &scratch->screen[1].word,
            &scratch->screen[2].word, &scratch->screen[3].word,
            &scratch->depth_cue, &scratch->gte_flag);
        scratch->ot_index = depth;
        COPY_GLOW_POINT(packet, scratch->screen, 0);
        COPY_GLOW_POINT(packet, scratch->screen, 1);
        COPY_GLOW_POINT(packet, scratch->screen, 2);
        COPY_GLOW_POINT(packet, scratch->screen, 3);

        if (scratch->ot_index < GPU_ORDER_DEPTH_LIMIT) {
            /* Links prepend, so the GPU sees the tile window, quad, then reset. */
            full_window.x = full_window.y = 0;
            BUILD_GLOW_MODE(render_state, restore_mode, full_window, GLOW_FULL_WINDOW,
                            TEXTURE_4BIT, BLEND_RATE_ADD);

            addPrim(&scratch->ordering_table[scratch->ot_index], restore_mode);
            addPrim(&scratch->ordering_table[scratch->ot_index], packet);

            tile_window.x = 0;
            tile_window.y = GLOW_WINDOW_Y;
            BUILD_GLOW_MODE(render_state, tile_mode, tile_window, GLOW_TILE_SIZE,
                            TEXTURE_4BIT, BLEND_RATE_ADD);

            addPrim(&scratch->ordering_table[scratch->ot_index], tile_mode);
        }

        quad_index++;
    } while (quad_index < GLOW_QUADRANTS);

    return 0;
}
