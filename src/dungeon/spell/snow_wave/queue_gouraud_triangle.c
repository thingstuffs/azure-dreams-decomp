#include "common.h"
#include "dungeon/effect/travel/cycle_seven_color_fade.h"
#include "shared/game_work.h"
#include "dungeon/effect/mesh.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgte.h"

/*
 * Allocates a shaded textured triangle using CLUT 0x7DCF and texture page (0x300, 0x100),
 * translates and projects its vertices, and links it into the ordering table only for depths below
 * 0x1E0.
 */
s32 queue_gouraud_triangle(s32 vertex_color0, s32 vertex_color1, s32 vertex_color2)
{
    GpuContext *draw_buffer;
    POLY_GT3 *packet;
    RadialBandQuadScratch *scratch = RADIAL_BAND_SCRATCH;
    FixedVector3 *vertex_offset;
    s32 texture_u;
    s32 texture_page;
    s32 *screen_xy1;
    s32 *screen_xy2;
    void *depth_cue_out;

    draw_buffer = g_game_work.draw_buffer;
    scratch->ordering_table = &draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    packet = draw_buffer->packetCursor;
    draw_buffer->packetCursor = packet + 1;

    setlen(packet, GPU_POLY_GT3_LENGTH);
    packet->code = GPU_POLY_GT3 | GPU_CODE_SEMI_TRANS;
    texture_page = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD_QUARTER, MESH_BAND_PAGE_X, MESH_BAND_PAGE_Y);
    screen_xy1 = &scratch->screen[1].word;
    screen_xy2 = &scratch->screen[2].word;
    depth_cue_out = &scratch->depth_cue;
    packet->tpage = texture_page;
    packet->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
    texture_u = BAND_U_LEFT;
    packet->u0 = texture_u;
    packet->v0 = BAND_V_BOTTOM;
    packet->u1 = BAND_U_RIGHT;
    packet->v1 = BAND_V_TOP;
    packet->v2 = BAND_V_TOP;
    packet->r0 = vertex_color0 >> 16;
    packet->g0 = vertex_color0 >> 8;
    packet->r1 = vertex_color1 >> 16;
    packet->g1 = vertex_color1 >> 8;
    packet->r2 = vertex_color2 >> 16;
    packet->g2 = vertex_color2 >> 8;
    packet->u0 = texture_u;
    packet->u2 = texture_u;
    packet->b0 = vertex_color0;
    packet->b1 = vertex_color1;
    packet->b2 = vertex_color2;

    vertex_offset = effect_position_source;
    scratch->vertices[0].vx = (scratch->positions[0].vx + vertex_offset->x.v) >> 16;
    scratch->vertices[1].vx = (scratch->positions[1].vx + vertex_offset->x.v) >> 16;
    scratch->vertices[2].vx = (scratch->positions[2].vx + vertex_offset->x.v) >> 16;
    scratch->vertices[0].vy = (scratch->positions[0].vy + vertex_offset->y.v) >> 16;
    scratch->vertices[1].vy = (scratch->positions[1].vy + vertex_offset->y.v) >> 16;
    scratch->vertices[2].vy = (scratch->positions[2].vy + vertex_offset->y.v) >> 16;
    scratch->vertices[0].vz = (scratch->positions[0].vz + vertex_offset->z.v) >> 16;
    scratch->vertices[1].vz = (scratch->positions[1].vz + vertex_offset->z.v) >> 16;
    scratch->vertices[2].vz = (scratch->positions[2].vz + vertex_offset->z.v) >> 16;

    scratch->ot_index = RotAverage3(
        &scratch->vertices[0], &scratch->vertices[1],
        &scratch->vertices[2], &scratch->screen[0].word,
        screen_xy1, screen_xy2, depth_cue_out, &scratch->gte_flag);

    packet->x0 = scratch->screen[0].parts.x;
    packet->y0 = scratch->screen[0].parts.y;
    packet->x1 = scratch->screen[1].parts.x;
    packet->y1 = scratch->screen[1].parts.y;
    packet->x2 = scratch->screen[2].parts.x;
    packet->y2 = scratch->screen[2].parts.y;

    if (scratch->ot_index < GPU_ORDER_DEPTH_LIMIT) {
        addPrim(&scratch->ordering_table[scratch->ot_index], packet);
    }

    return 0;
}
