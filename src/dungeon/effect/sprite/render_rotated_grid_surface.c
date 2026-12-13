#include "dungeon/effect/sprite/render_rotated_grid_surface.h"
#include "dungeon/effect/sprite.h"


/* Projects a rotated 16-by-16 vertex grid and queues its textured quads for each linked object. */
s32 render_rotated_grid_surface(DirectionalGridEffectBody *node) {
    GridSurfaceWorkspace frame;
    DirectionalGridEffectBody *object;
    SVECTOR *source_points;
    u8 *grid_row;
    s32 ring_x;
    GpuContext **render_context;
    s32 grid_origin;
    SVECTOR *rotated_points;
    u8 *grid;
    u32 address_mask;
    s32 point_index;
    s32 ring;
    s32 side;
    s32 span_base;
    enum { RING_BIAS = 0x10 };
    u8 *ring_cursor;
    u16 point_count;
    s32 edge_base;

    source_points = frame.source;
    rotated_points = frame.rotated;
    grid = (u8 *)frame.screen;
    render_context = &g_game_work.draw_buffer;
    grid_origin = -720;
    for (;;) {
        object = node;
        {
            s16 point_y = grid_origin + 1440;
            SVECTOR *source_point = &source_points[15];
            point_index = 15;
            do {
                source_point->vy = point_y;
                point_y -= 96;
                point_index -= 1;
                source_point--;
            } while (point_index >= 0);
        }
        ring = 7;
        frame.projection.transform.rotation.vy = 0;
        frame.projection.transform.rotation.vx = 0;
        frame.projection.transform.translation = object->origin;
        grid_row = grid + 0x1C0;
        span_base = 0xE;
        frame.projection.transform.rotation_mode = 0;
        /* Keep the entry offset on the height and angle loads. */
        ring_cursor = (u8 *)object + 7 * sizeof(GridRing);
        do {
            s32 point_offset = ring;
            s32 half_count = 8 - ring;
            /* The source vertex cursor is reused for the projected screen word on side 1. */
            void *ring_points = source_points + point_offset;
            ring_x = grid_origin + span_base * 48;
            frame.projection.transform.rotation.vz = ((GridRing *)(ring_cursor + RING_BIAS))->angle;
            frame.projection.transform.source = ring_points;
            frame.projection.transform.destination = rotated_points + ring;
            frame.projection.transform.count = half_count * 2;
            {
                s32 height = object->origin.vx;
                frame.source[0].vx = (height + ring) << 6;
            }
            point_index = ring;
            if (point_index < (point_index + (s16) (half_count * 2))) {
                s32 point_x = ring_x;
                u8 *params = ring_cursor;
                SVECTOR *point = ring_points;
                do {
                    point->vx = (s16) point_x;
                    point_index += 1;
                    point->vz = ((GridRing *)(params + RING_BIAS))->height;
                    point++;
                } while (point_index < (ring + frame.projection.transform.count));
            }
            side = 0;
            do {
                transform_rotated_vertices(&frame.projection.transform);
                switch (side) {
                case 0:
                    point_index = ring;
                    if (point_index < (ring + frame.projection.transform.count)) {
                        s32 offset;
                        u8 *grid_point;
                        SVECTOR *rotated_point;
                        offset = point_index * 4;
                        grid_point = (u8 *) (offset + (unsigned long)grid_row);
                        offset = point_index * 8;
                        rotated_point = (SVECTOR *) (offset + (unsigned long)rotated_points);
                        do {
                            void *screen_data = grid_point;
                            s32 *screen = screen_data;

                            RotTransPers(rotated_point, screen, &frame.projection.perspective, &frame.projection.clip_flags);
                            grid_point += 4;
                            rotated_point++;
                            point_index += 1;
                        } while (point_index < (ring + frame.projection.transform.count));
                    }
                    break;
                case 1:
                    point_index = ring;
                    point_count = frame.projection.transform.count;
                    if (point_index < (point_index + frame.projection.transform.count)) {
                        edge_base = span_base;
                        do {
                            s32 next_index;
                            s32 *screen;

                            ring_points = grid_cell(grid, (edge_base + (s16) point_count) - (next_index = point_index + 1), ring);
                            screen = ring_points;
                            RotTransPers(rotated_points + point_index, screen,
                                          &frame.projection.perspective, &frame.projection.clip_flags);
                            point_index = next_index;
                            point_count = frame.projection.transform.count;
                        } while (point_index < (ring + frame.projection.transform.count));
                    }
                    break;
                case 2:
                    point_index = ring;
                    point_count = frame.projection.transform.count;
                    if (point_index < (point_index + frame.projection.transform.count)) {
                        do {
                            s32 next_index;
                            void *screen_data = grid + (((ring + (s16) point_count) << 6) - 0x40)
                                          + (((span_base + (s16) point_count)
                                              - (next_index = point_index + 1)) * 4);
                            s32 *screen = screen_data;

                            RotTransPers(rotated_points + point_index, screen,
                                          &frame.projection.perspective, &frame.projection.clip_flags);
                            point_index = next_index;
                            point_count = frame.projection.transform.count;
                        } while (point_index < (ring + frame.projection.transform.count));
                    }
                    break;
                case 3:
                    point_index = ring;
                    point_count = frame.projection.transform.count;
                    if (point_index < (point_index + frame.projection.transform.count)) {
                        u8 *point_row = (u8 *) ((point_index << 6) + (unsigned long)grid);
                        SVECTOR *rotated_point = (SVECTOR *) ((point_index * 8) + (unsigned long)rotated_points);
                        do {
                            void *screen_data = point_row + (((ring + (s16) point_count) * 4) - 4);
                            s32 *screen = screen_data;

                            RotTransPers(rotated_point, screen, &frame.projection.perspective, &frame.projection.clip_flags);
                            point_row += 0x40;
                            point_index += 1;
                            point_count = frame.projection.transform.count;
                            rotated_point++;
                        } while (point_index < (ring + frame.projection.transform.count));
                    }
                    break;
                }
                side += 1;
                frame.projection.transform.rotation.vz += 0x400;
            } while (side < 4);
            grid_row -= 0x40;
            span_base -= 2;
            ring_cursor -= sizeof(GridRing);
            ring -= 1;
        } while (ring >= 0);
        {
            s32 tag_mask;

            side = 0;
            address_mask = 0xFFFFFF;
            tag_mask = (s32) 0xFF000000;
            do {
                point_index = 0;
                ring = side * 4;
                do {
                    {
                        GpuContext *context = *render_context;
                        PolyFT4 *quad = context->packetCursor;
                        u8 *top_pair;
                        u32 link;
                        u8 *src_base;
                        u8 *src_row;
                        s32 *src_pair;
                        u8 *dst_row;
                        s32 *dst_pair;
                        s32 row_offset;
                        context->packetCursor = quad + 1;
                        quad->colorCode = object->color;
                        SetPolyFT4((struct POLY_FT4 *)quad);
                        SetSemiTrans(quad, 1);
                        quad->tpage = GetTPage(0, 3, 0x300, 0x100);
                        quad->clut = GetClut(0x10, 0x1F8);
                        row_offset = point_index << 6;
                        src_base = (u8 *) (row_offset + (unsigned long)source_points);
                        src_row = src_base + 0x100;
                        src_pair = (s32 *)(ring + (unsigned long)src_row);
                        quad->xy0 = src_pair[0];
                        quad->xy1 = src_pair[1];
                        top_pair = (u8 *)frame.screen[1];
                        dst_row = top_pair + row_offset;
                        dst_pair = (s32 *)(ring + (unsigned long)dst_row);
                        quad->xy2 = dst_pair[0];
                        {
                            s32 bottom_right = dst_pair[1];
                            quad->u1 = 0xC0;
                            quad->u0 = 0xC0;
                            quad->u3 = 0xDF;
                            quad->u2 = 0xDF;
                            quad->v2 = 0;
                            quad->v0 = 0;
                            quad->v3 = 0x1F;
                            quad->v1 = 0x1F;
                            quad->xy3 = bottom_right;
                        }
                        link = ((quad->tag & tag_mask)
                            | ((*render_context)->orderTag[GPU_ORDER_DEPTH_BASE] & address_mask));
                        *(s32 *)quad = (s32)link;
                        point_index += 1;
                        (*render_context)->orderTag[GPU_ORDER_DEPTH_BASE] =
                            ((*render_context)->orderTag[GPU_ORDER_DEPTH_BASE] & tag_mask) | ((s32) quad & address_mask);
                    }
                } while (point_index < 0xF);
                side += 1;
            } while (side < 0xF);
        }
        {
            ObjectNodeHeader *next_node = NODE_HEADER(node)->chain_next;
            if (next_node != 0) {
                node = NODE_BODY(next_node);
                continue;
            }
        }
        break;
    }
    return 0;
}
