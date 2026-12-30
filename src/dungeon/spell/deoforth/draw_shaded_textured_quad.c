#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/shade.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"

#include "sdk/libgpu_types.h"
#include "sdk/libgpu_packets.h"
#include "shared/gpu_packets.h"
#include "dungeon/effect/projected_quad_scratch.h"

/* Builds and queues a shaded textured quad with texture-window commands. */
s32 draw_shaded_textured_quad(MotionCopyQuadBody *quad, ObjectPosition *position,
                              struct SpriteFrameState *unused_sprite) {
    ProjectedQuadScratch *scratch = PROJECTED_QUAD_SCRATCH;
    s32 angle;
    s32 axis_offset;
    s16 texture_v;
    s32 vertex_coord;
    POLY_GT4 *poly;
    RECT texture_window;
    u32 ot_index;
    s32 tex_depth;
    s32 blend_mode;
    s32 page_x;

    angle = g_game_work.view.camera_rotation.parts.viewAngle;
    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    axis_offset = ((rcos(angle) >> 4) * 36) >> 8;
    vertex_coord = (u16)position->x.w.i - axis_offset;
    scratch->vertices[0].vx = scratch->vertices[2].vx = vertex_coord;
    vertex_coord = (u16)position->x.w.i + axis_offset;
    scratch->vertices[1].vx = scratch->vertices[3].vx = vertex_coord;
    axis_offset = ((rsin(angle) >> 4) * 36) >> 8;
    vertex_coord = (u16)position->y.w.i + axis_offset;
    scratch->vertices[0].vy = scratch->vertices[2].vy = vertex_coord;
    vertex_coord = (u16)position->y.w.i - axis_offset;
    scratch->vertices[1].vy = scratch->vertices[3].vy = vertex_coord;
    vertex_coord = (u16)position->z.w.i - 128;
    scratch->vertices[0].vz = scratch->vertices[1].vz = vertex_coord;
    vertex_coord = (u16)position->z.w.i;
    scratch->vertices[2].vz = vertex_coord;
    scratch->vertices[3].vz = vertex_coord;
    poly = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = poly + 1;
    setlen(poly, GPU_POLY_GT4_LENGTH);
    poly->code = GPU_POLY_GT4 | GPU_CODE_SEMI_TRANS;
    poly->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 640, 256);
    poly->clut = quad->clut;
    poly->r0 = 0;
    poly->g0 = 0;
    poly->b0 = 0;
    poly->r1 = 0;
    poly->g1 = 0;
    poly->b1 = 0;
    poly->r2 = quad->intensity;
    poly->g2 = quad->intensity;
    poly->b2 = quad->intensity;
    poly->r3 = quad->intensity;
    poly->g3 = quad->intensity;
    poly->b3 = quad->intensity;
    texture_v = (quad->timer % 4) << 3;
    poly->u0 = 0;
    poly->v0 = texture_v;
    poly->u1 = 63;
    poly->v1 = texture_v;
    poly->u2 = 63;
    poly->v2 = texture_v + 63;
    poly->u3 = 0;
    poly->v3 = texture_v + 63;
    ot_index = RotAverage4(
        &scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
        &scratch->screen[0].word, &scratch->screen[1].word,
        &scratch->screen[2].word, &scratch->screen[3].word,
        &scratch->depth_cue, &scratch->gte_flag);
    scratch->ot_index = ot_index;
    poly->x0 = scratch->screen[0].parts.x;
    poly->y0 = scratch->screen[0].parts.y;
    poly->x1 = scratch->screen[1].parts.x;
    poly->y1 = scratch->screen[1].parts.y;
    poly->x2 = scratch->screen[2].parts.x;
    poly->y2 = scratch->screen[2].parts.y;
    poly->x3 = scratch->screen[3].parts.x;
    poly->y3 = scratch->screen[3].parts.y;
    if (scratch->ot_index < GPU_ORDER_DEPTH_LIMIT) {
        DR_MODE *draw_mode;
        DR_MODE *draw_mode_2;
        s32 reset_depth;
        s32 reset_blend;
        s32 reset_page_y;
        reset_depth = TEXTURE_4BIT;
        reset_blend = BLEND_RATE_ADD;
        reset_page_y = 256;
        texture_window.x = texture_window.y = 0;
        texture_window.h = 255;
        texture_window.w = 255;
        draw_mode = g_game_work.draw_buffer->packetCursor;
        g_game_work.draw_buffer->packetCursor = draw_mode + 1;
        SetDrawMode(draw_mode, 0, GPU_DITHER_OFF,
                    GetTPage(reset_depth, reset_blend, 640, reset_page_y) & 0xFFFF,
                    &texture_window);
        tex_depth = TEXTURE_4BIT;
        blend_mode = BLEND_RATE_ADD;
        page_x = 640;
        addPrim(&scratch->ordering_table[scratch->ot_index], draw_mode);
        addPrim(&scratch->ordering_table[scratch->ot_index], poly);
        texture_window.y = 128;
        texture_window.x = 0;
        texture_window.h = 64;
        texture_window.w = 64;
        draw_mode_2 = g_game_work.draw_buffer->packetCursor;
        g_game_work.draw_buffer->packetCursor = draw_mode_2 + 1;
        SetDrawMode(draw_mode_2, 0, GPU_DITHER_OFF,
                    GetTPage(tex_depth, blend_mode, page_x, 256) & 0xFFFF, &texture_window);
        addPrim(&scratch->ordering_table[scratch->ot_index], draw_mode_2);
    }
    return 0;
}
