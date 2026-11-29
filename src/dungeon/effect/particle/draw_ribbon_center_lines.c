#include "shared/vector.h"
#include "dungeon/effect/particle.h"
#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/game_work.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/libgte_matrix.h"
#include "engine/graphics/line_packet.h"
#include "dungeon/effect/shaded_quad_scratch.h"



/* Project edge midpoints and queue line and draw-mode packets in the ordering table. */
void draw_ribbon_center_lines(RibbonSegmentBody *geometry, ObjectPosition *position, SpriteFrameState *render_data, s32 depth_bias)
{
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    GpuContext *render_state = g_game_work.draw_buffer;
    u32 draw_flags;
    GpuContext **render_state_ref;
    ShadedLinePacket *packet;
    DR_MODE *mode;
    s8 *texture_entry;
    u32 color;
    s32 zero;
    s32 ot_index;
    s32 mid_a_x;
    s32 mid_b_x;
    s32 mid_a_y;
    s32 mid_b_y;
    s32 mid_a_z;
    s32 mid_b_z;
    SVECTOR *point_a;
    SVECTOR *point_b;
    SVECTOR *point_a_copy;
    SVECTOR *point_b_copy;
    u32 address_mask;
    u32 length_mask;
    u16 render_flags;
    s32 saved_depth_bias;
    MATRIX matrix;

    scratch->ordering_table = &render_state->orderTag[GPU_ORDER_DEPTH_BASE];
    address_mask = 0x00FFFFFF;
    scratch->local_matrix.t[0] = position->x.w.i;
    scratch->local_matrix.t[1] = position->y.w.i;
    saved_depth_bias = depth_bias;
    scratch->local_matrix.t[2] = position->z.w.i;
    render_data->flags |= 0x8000;
    render_state_ref = &g_game_work.draw_buffer;
    PushMatrix();

    scratch->scale.vz = 0x2000;
    scratch->scale.vy = 0x2000;
    scratch->scale.vx = 0x2000;
    scratch->angles.vx = render_data->angle_x;
    scratch->angles.vz = render_data->angle_z;
    scratch->angles.vy = render_data->angle_y;
    RotMatrix(&scratch->angles, &scratch->local_matrix);
    ReadRotMatrix(&matrix);
    CompMatrix(&matrix, &scratch->local_matrix, &scratch->composed_matrix);
    ScaleMatrix(&scratch->composed_matrix, &scratch->scale);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);

    texture_entry = render_data->source;
    length_mask = 0xFF000000;
    scratch->render_flags = render_data->flags;

    for (;;) {
        packet = (*render_state_ref)->packetCursor;
        (*render_state_ref)->packetCursor = packet + 1;

        point_a = &scratch->vertices[0];
        mid_a_x = (geometry->start[0][0] + geometry->start[1][0]) / 2;
        scratch->vertices[2].vx = mid_a_x;
        scratch->vertices[0].vx = mid_a_x;
        point_b = &scratch->vertices[1];
        mid_b_x = (geometry->end[0][0] + geometry->end[1][0]) / 2;
        scratch->vertices[3].vx = mid_b_x;
        scratch->vertices[1].vx = mid_b_x;
        point_a_copy = &scratch->vertices[2];
        mid_a_y = (geometry->start[0][1] + geometry->start[1][1]) / 2;
        scratch->vertices[2].vy = mid_a_y;
        scratch->vertices[0].vy = mid_a_y;
        point_b_copy = &scratch->vertices[3];
        mid_b_y = (geometry->end[0][1] + geometry->end[1][1]) / 2;
        scratch->vertices[3].vy = mid_b_y;
        scratch->vertices[1].vy = mid_b_y;
        mid_a_z = (geometry->start[0][2] + geometry->start[1][2]) / 2;
        scratch->vertices[2].vz = mid_a_z;
        scratch->vertices[0].vz = mid_a_z;
        mid_b_z = (geometry->end[0][2] + geometry->end[1][2]) / 2;
        scratch->vertices[3].vz = mid_b_z;
        scratch->vertices[1].vz = mid_b_z;

        ot_index = RotAverage4(point_a, point_b, point_a_copy, point_b_copy,
                                 (s32 *)&packet->x0, (s32 *)&packet->x1,
                                 (s32 *)&packet->x0, (s32 *)&packet->x1,
                                 &scratch->depth_cue, &scratch->gte_flag) - (s16)saved_depth_bias - 6;
        scratch->ot_index = ot_index;

        render_flags = scratch->render_flags;
        if (render_flags & 8) {
            if (render_flags & 4) {
                draw_flags = render_data->color.c.code | 2;
            } else {
                draw_flags = render_data->color.c.code & 0xFD;
            }
            render_data->color.c.code = draw_flags;
        }

        zero = 0;
        color = geometry->colors[0].unsigned_word;
        packet->tag.bytes.len = 3;
        /* BYTES: Copy the color word before setting the line command. */
        *(u32 *)&packet->r0 = color;
        packet->code = 0x42;

        packet->tag.word = (packet->tag.word & length_mask) |
            (scratch->ordering_table[scratch->ot_index] & address_mask);
        /* BYTES: The scaled bucket address keeps the link writes in order. */
        *(u32 *)((unsigned long)scratch->ordering_table
                 + scratch->ot_index * sizeof(*scratch->ordering_table)) =
            (*(u32 *)((unsigned long)scratch->ordering_table
                + scratch->ot_index * sizeof(*scratch->ordering_table)) & length_mask) |
            ((unsigned long)packet & address_mask);

        mode = (*render_state_ref)->packetCursor;
        (*render_state_ref)->packetCursor = mode + 1;
        SetDrawMode(mode, zero, zero, GetTPage(zero, 1, zero, zero) & 0xFFFF, 0);

        mode->tag = (mode->tag & length_mask) |
            (scratch->ordering_table[scratch->ot_index] & address_mask);
        /* BYTES: The scaled bucket address keeps the link writes in order. */
        *(u32 *)((unsigned long)scratch->ordering_table
                 + scratch->ot_index * sizeof(*scratch->ordering_table)) =
            (*(u32 *)((unsigned long)scratch->ordering_table
                + scratch->ot_index * sizeof(*scratch->ordering_table)) & length_mask) |
            ((unsigned long)mode & address_mask);

        if (*texture_entry < 0) {
            break;
        }
        texture_entry += 0xC;
    }

    PopMatrix();
}
