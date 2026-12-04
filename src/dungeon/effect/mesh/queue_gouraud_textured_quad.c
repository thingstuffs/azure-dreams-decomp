/* cfail-repair: tf7-phase1-cache-v3 */
#include "common.h"
#include "shared/game_work.h"
#include "m2c_compat.h"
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
    GpuLinkTag *tag;
    GpuContext *context;
    s16 texture_page;
    RadialBandQuadScratch *band;
    MeshEffectOrigin *offsets;
    u16 *screen0;
    u16 *screen1;
    u16 *screen2;
    u16 *screen3;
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
    tag = (GpuLinkTag *)&quad->tag;
    tag->len = 0xC;
    quad->code = 0x3E;
    texture_page = GetTPage(0, 3, 0x300, 0x100);
    screen0 = &band->screen[0].x;
    screen1 = &band->screen[1].x;
    screen2 = &band->screen[2].x;
    screen3 = &band->screen[3].x;
    quad->tpage = texture_page;
    quad->clut = 0x7DCF;
    quad->u0 = 0xC0;
    quad->v0 = 0x40;
    quad->u1 = 0xFF;
    quad->v1 = 0x40;
    quad->u2 = 0xC0;
    quad->v2 = 0x7F;
    quad->u3 = 0xFF;
    quad->v3 = 0x7F;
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
    band->vertices[0].vx = (s16)((band->positions[0].vx + offsets->x.v) >> 0x10);
    band->vertices[1].vx = (s16)((band->positions[1].vx + offsets->x.v) >> 0x10);
    depth_cue = &band->depth_cue;
    band->vertices[2].vx = (s16)((band->positions[2].vx + offsets->x.v) >> 0x10);
    band->vertices[3].vx = (s16)((band->positions[3].vx + offsets->x.v) >> 0x10);
    transform_flags = &band->gte_flag;
    band->vertices[0].vy = (s16)((band->positions[0].vy + offsets->y.v) >> 0x10);
    band->vertices[1].vy = (s16)((band->positions[1].vy + offsets->y.v) >> 0x10);
    vertex0 = &band->vertices[0];
    band->vertices[2].vy = (s16)((band->positions[2].vy + offsets->y.v) >> 0x10);
    band->vertices[3].vy = (s16)((band->positions[3].vy + offsets->y.v) >> 0x10);
    vertex1 = &band->vertices[1];
    band->vertices[0].vz = (s16)((band->positions[0].vz + offsets->z.v) >> 0x10);
    band->vertices[1].vz = (s16)((band->positions[1].vz + offsets->z.v) >> 0x10);
    vertex2 = &band->vertices[2];
    band->vertices[2].vz = (s16)((band->positions[2].vz + offsets->z.v) >> 0x10);
    band->vertices[3].vz = (s16)((band->positions[3].vz + offsets->z.v) >> 0x10);
    vertex3 = &band->vertices[3];
    band->ot_index = RotAverage4(vertex0, vertex1, vertex2, vertex3, screen0, screen1, screen2, screen3,
        depth_cue, transform_flags);
    quad->x0 = band->screen[0].x;
    quad->y0 = band->screen[0].y;
    quad->x1 = band->screen[1].x;
    quad->y1 = band->screen[1].y;
    quad->x2 = band->screen[2].x;
    quad->y2 = band->screen[2].y;
    quad->x3 = band->screen[3].x;
    quad->y3 = band->screen[3].y;
    if (band->ot_index < 0x1E0U) {
        tag->addr = ((GpuLinkTag *)(band->ordering_table + band->ot_index))->addr;
        ((GpuLinkTag *)(band->ordering_table + band->ot_index))->addr = (u32)quad;
    }
    return 0;
}
