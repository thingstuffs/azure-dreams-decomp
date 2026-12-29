
#include "common.h"
#include "shared/game_work.h"
#include "dungeon/effect/mesh.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "dungeon/effect/travel/cycle_seven_color_fade.h"

/*
 * Builds a four-color textured quad with CLUT 0x7DCF and texture page (0x300, 0x100), translating
 * the scratch vertices by effect_position_source before projection. Links it into the ordering
 * table only for depths below 0x1E0 and returns zero.
 */
s32 queue_gouraud_textured_quad(s32 color0, s32 color1, s32 color2, s32 color3) {
    POLY_GT4 *quad;
    GpuContext *context;
    s16 texture_page;
    RadialBandQuadScratch *band;
    FixedVector3 *offsets;
    s32 *screen0;
    s32 *screen1;
    s32 *screen2;
    s32 *screen3;
    void *depth_cue;
    void *transform_flags;
    void *vertex0;
    void *vertex1;
    void *vertex2;
    void *vertex3;

    context = g_game_work.draw_buffer;
    band = RADIAL_BAND_SCRATCH;
    band->ordering_table = &context->orderTag[GPU_ORDER_DEPTH_BASE];
    quad = context->packetCursor;
    context->packetCursor = quad + 1;
    setlen(quad, GPU_POLY_GT4_LENGTH);
    quad->code = GPU_POLY_GT4 | GPU_CODE_SEMI_TRANS;
    texture_page = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD_QUARTER, MESH_BAND_PAGE_X, MESH_BAND_PAGE_Y);
    screen0 = &band->screen[0].word;
    screen1 = &band->screen[1].word;
    screen2 = &band->screen[2].word;
    screen3 = &band->screen[3].word;
    quad->tpage = texture_page;
    quad->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
    quad->u0 = BAND_U_LEFT;
    quad->v0 = BAND_V_TOP;
    quad->u1 = BAND_U_RIGHT;
    quad->v1 = BAND_V_TOP;
    quad->u2 = BAND_U_LEFT;
    quad->v2 = BAND_V_BOTTOM;
    quad->u3 = BAND_U_RIGHT;
    quad->v3 = BAND_V_BOTTOM;
    quad->r0 = (color0 >> 0x10);
    quad->g0 = (color0 >> 8);
    quad->r1 = (color1 >> 0x10);
    quad->g1 = (color1 >> 8);
    quad->r2 = (color2 >> 0x10);
    quad->g2 = (color2 >> 8);
    quad->r3 = (color3 >> 0x10);
    quad->g3 = (color3 >> 8);
    quad->b0 = color0;
    quad->b1 = color1;
    quad->b2 = color2;
    quad->b3 = color3;
    offsets = effect_position_source;
    band->vertices[0].vx = (band->positions[0].vx + offsets->x.v) >> 0x10;
    band->vertices[1].vx = (band->positions[1].vx + offsets->x.v) >> 0x10;
    depth_cue = &band->depth_cue;
    band->vertices[2].vx = (band->positions[2].vx + offsets->x.v) >> 0x10;
    band->vertices[3].vx = (band->positions[3].vx + offsets->x.v) >> 0x10;
    transform_flags = &band->gte_flag;
    band->vertices[0].vy = (band->positions[0].vy + offsets->y.v) >> 0x10;
    band->vertices[1].vy = (band->positions[1].vy + offsets->y.v) >> 0x10;
    vertex0 = &band->vertices[0];
    band->vertices[2].vy = (band->positions[2].vy + offsets->y.v) >> 0x10;
    band->vertices[3].vy = (band->positions[3].vy + offsets->y.v) >> 0x10;
    vertex1 = &band->vertices[1];
    band->vertices[0].vz = (band->positions[0].vz + offsets->z.v) >> 0x10;
    band->vertices[1].vz = (band->positions[1].vz + offsets->z.v) >> 0x10;
    vertex2 = &band->vertices[2];
    band->vertices[2].vz = (band->positions[2].vz + offsets->z.v) >> 0x10;
    band->vertices[3].vz = (band->positions[3].vz + offsets->z.v) >> 0x10;
    vertex3 = &band->vertices[3];
    band->ot_index = RotAverage4(vertex0, vertex1, vertex2, vertex3, screen0, screen1, screen2, screen3,
        depth_cue, transform_flags);
    quad->x0 = band->screen[0].parts.x;
    quad->y0 = band->screen[0].parts.y;
    quad->x1 = band->screen[1].parts.x;
    quad->y1 = band->screen[1].parts.y;
    quad->x2 = band->screen[2].parts.x;
    quad->y2 = band->screen[2].parts.y;
    quad->x3 = band->screen[3].parts.x;
    quad->y3 = band->screen[3].parts.y;
    if (band->ot_index < GPU_ORDER_DEPTH_LIMIT) {
        addPrim(band->ordering_table + band->ot_index, quad);
    }
    return 0;
}
