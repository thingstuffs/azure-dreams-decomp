#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgte.h"



static inline u32 *projected_ordering_entry(ProjectedQuadScratch *scratch)
{
    /* BYTES: Compute the scaled depth before adding the ordering-table base. Pointer indexing changes which temporary holds the loaded table base. */
    return (u32 *)((scratch->ot_index << 2) + (unsigned long)scratch->ordering_table);
}

/* Draw four shaded textured quads around the given position. */
s32 draw_four_shaded_quads(OffsetColorEffectBody *effect, ObjectPosition *position)
{
    ProjectedQuadScratch *scratch;
    POLY_GT4 *packet;
    DR_MODE *draw_mode;
    DR_MODE *draw_mode_2;
    GpuContext *render_ctx;
    GpuContext *full_ctx;
    GpuContext *tile_ctx;
    GameWork *render_state;
    s32 page_depth;
    s32 page_blend;
    s32 page_x;
    u32 y_extent;
    u32 x_extent;
    u32 depth;
    s32 quad_index;
    u32 far_z;
    u32 z_extent;
    u32 far_y;
    s32 angle;
    u16 texture_v;
    u16 coord;
    u8 intensity;
    RECT tile_window;
    RECT full_window;

    render_state = &g_game_work;
    scratch = PROJECTED_QUAD_SCRATCH;
    angle = render_state->view.camera_rotation.parts.viewAngle;
    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    x_extent = (u32)((rcos(angle) >> 4) * (s16)effect->extent) >> 8;
    y_extent = (u32)((rsin(angle) >> 4) * (s16)effect->extent) >> 8;
    texture_v = (effect->elapsed_ticks.s16 % 4) << 3;

    quad_index = 0;

    do {
        render_ctx = render_state->draw_buffer;
        packet = render_ctx->packetCursor;
        render_ctx->packetCursor = packet + 1;

        ((GpuLinkTag *)&packet->tag)->len = 0x0C;
        packet->code = 0x3E;
        packet->tpage = GetTPage(0, 1, 0x280, 0x100);
        packet->clut = effect->clut;
        packet->u0 = 0;
        packet->v0 = (u8)texture_v;
        packet->u1 = 0x3F;
        packet->v1 = (u8)texture_v;
        packet->u2 = 0x3F;
        packet->v2 = texture_v + 0x3F;
        packet->v3 = texture_v + 0x3F;
        packet->u3 = 0;
        packet->r0 = effect->brightness;
        packet->g0 = effect->brightness;
        intensity = effect->brightness;
        packet->r1 = 0;
        packet->g1 = 0;
        packet->b1 = 0;
        packet->r2 = 0;
        packet->g2 = 0;
        packet->b2 = 0;
        packet->r3 = 0;
        packet->g3 = 0;
        packet->b3 = 0;
        packet->b0 = intensity;

        switch (quad_index) {
        case 0:
            coord = position->x.w.i;
            scratch->vertices[2].vx = coord;
            scratch->vertices[0].vx = coord;
            coord = position->x.w.i + x_extent;
            scratch->vertices[3].vx = coord;
            scratch->vertices[1].vx = coord;
            coord = position->y.w.i;
            scratch->vertices[2].vy = coord;
            scratch->vertices[0].vy = coord;
            coord = position->y.w.i - y_extent;
            scratch->vertices[3].vy = coord;
            scratch->vertices[1].vy = coord;
            coord = position->z.w.i;
            scratch->vertices[1].vz = coord;
            scratch->vertices[0].vz = coord;
            far_z = (u16)position->z.w.i;
            z_extent = effect->extent;
            far_z = far_z + z_extent;
            scratch->vertices[3].vz = far_z;
            scratch->vertices[2].vz = far_z;
            break;
        case 1:
            coord = position->x.w.i;
            scratch->vertices[2].vx = coord;
            scratch->vertices[0].vx = coord;
            coord = position->x.w.i - x_extent;
            scratch->vertices[3].vx = coord;
            scratch->vertices[1].vx = coord;
            coord = position->y.w.i;
            scratch->vertices[2].vy = coord;
            scratch->vertices[0].vy = coord;
            coord = position->y.w.i + y_extent;
            scratch->vertices[3].vy = coord;
            scratch->vertices[1].vy = coord;
            coord = position->z.w.i;
            scratch->vertices[1].vz = coord;
            scratch->vertices[0].vz = coord;
            far_z = (u16)position->z.w.i;
            far_z = far_z + effect->extent;
            scratch->vertices[3].vz = far_z;
            scratch->vertices[2].vz = far_z;
            break;
        case 2:
            coord = position->x.w.i;
            scratch->vertices[2].vx = coord;
            scratch->vertices[0].vx = coord;
            coord = position->x.w.i + x_extent;
            scratch->vertices[3].vx = coord;
            scratch->vertices[1].vx = coord;
            coord = position->y.w.i;
            scratch->vertices[2].vy = coord;
            scratch->vertices[0].vy = coord;
            far_y = (u16)position->y.w.i - y_extent;
            scratch->vertices[3].vy = far_y;
            scratch->vertices[1].vy = far_y;
            coord = position->z.w.i;
            scratch->vertices[1].vz = coord;
            scratch->vertices[0].vz = coord;
            far_z = (u16)position->z.w.i;
            far_z -= effect->extent;
            scratch->vertices[3].vz = far_z;
            scratch->vertices[2].vz = far_z;
            break;
        case 3:
            coord = position->x.w.i;
            scratch->vertices[2].vx = coord;
            scratch->vertices[0].vx = coord;
            coord = position->x.w.i - x_extent;
            scratch->vertices[3].vx = coord;
            scratch->vertices[1].vx = coord;
            coord = position->y.w.i;
            scratch->vertices[2].vy = coord;
            scratch->vertices[0].vy = coord;
            far_y = (u16)position->y.w.i + y_extent;
            scratch->vertices[3].vy = far_y;
            scratch->vertices[1].vy = far_y;
            coord = position->z.w.i;
            scratch->vertices[1].vz = coord;
            scratch->vertices[0].vz = coord;
            far_z = (u16)position->z.w.i;
            far_z -= effect->extent;
            scratch->vertices[3].vz = far_z;
            scratch->vertices[2].vz = far_z;
            break;
        }

        {
            void *vertex0 = &scratch->vertices[0];
            void *vertex1 = &scratch->vertices[1];
            void *vertex2 = &scratch->vertices[2];
            void *vertex3 = &scratch->vertices[3];

            depth = RotAverage4(vertex0, vertex1, vertex2, vertex3,
                              (s32 *)&scratch->screen[0].x, (s32 *)&scratch->screen[1].x,
                              (s32 *)&scratch->screen[2].x, (s32 *)&scratch->screen[3].x,
                              &scratch->depth_cue, &scratch->gte_flag);
        }
        scratch->ot_index = depth;
        packet->x0 = scratch->screen[0].x;
        packet->y0 = scratch->screen[0].y;
        packet->x1 = scratch->screen[1].x;
        packet->y1 = scratch->screen[1].y;
        packet->x2 = scratch->screen[2].x;
        packet->y2 = scratch->screen[2].y;
        packet->x3 = scratch->screen[3].x;
        packet->y3 = scratch->screen[3].y;

        if (scratch->ot_index < 0x1E0U) {
            full_window.y = 0;
            full_window.x = 0;
            full_ctx = render_state->draw_buffer;
            full_window.h = 0xFF;
            full_window.w = 0xFF;
            draw_mode = full_ctx->packetCursor;
            full_ctx->packetCursor = draw_mode + 1;
            SetDrawMode(draw_mode, 0, 0, GetTPage(0, 1, 0x280, 0x100), &full_window);
            page_depth = 0;

            page_blend = 1;
            page_x = 0x280;

            {
                u32 *ot;

                ot = projected_ordering_entry(scratch);
                ((GpuLinkTag *)draw_mode)->addr = ((GpuLinkTag *)ot)->addr;
            }
            {
                u32 *ot;

                ot = projected_ordering_entry(scratch);
                ((GpuLinkTag *)ot)->addr = (u32)draw_mode;
            }
            {
                u32 *ot;

                ot = projected_ordering_entry(scratch);
                ((GpuLinkTag *)&packet->tag)->addr = ((GpuLinkTag *)ot)->addr;
            }
            {
                u32 *ot;

                ot = projected_ordering_entry(scratch);
                ((GpuLinkTag *)ot)->addr = (u32)packet;
            }

            tile_window.x = 0;
            tile_window.y = 0x80;
            tile_ctx = render_state->draw_buffer;
            tile_window.h = 0x40;
            tile_window.w = 0x40;
            draw_mode_2 = tile_ctx->packetCursor;
            tile_ctx->packetCursor = draw_mode_2 + 1;
            SetDrawMode(draw_mode_2, 0, 0, GetTPage(page_depth, page_blend, page_x, 0x100), &tile_window);

            {
                u32 *ot;

                ot = projected_ordering_entry(scratch);
                ((GpuLinkTag *)draw_mode_2)->addr = ((GpuLinkTag *)ot)->addr;
            }
            {
                u32 *ot;

                ot = projected_ordering_entry(scratch);
                ((GpuLinkTag *)ot)->addr = (u32)draw_mode_2;
            }
        }
        quad_index++;
    } while (quad_index < 4);

    return 0;
}
