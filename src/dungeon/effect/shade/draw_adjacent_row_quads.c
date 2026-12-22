#include "common.h"
#include "shared/game_work.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "dungeon/effect/shade/row_quad_colors.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgpu_packets.h"
#include "shared/gpu_packets.h"

typedef struct EmptyCallArg {
} EmptyCallArg;

#include "dungeon/data.h"

extern u32 RotTransPers4(
    u32 *, u32 *, u32 *, u32 *, u32 *, u32 *, u32 *, u32 *, u32 *, u32 *,
    EmptyCallArg);

/* Builds shaded quads from adjacent vertex rows and adds them to the ordering table. */
s32 draw_adjacent_row_quads(void)
{
    s32 quad_index = 0;
    PackedShadedQuadScratch *scratch = PACKED_SHADED_QUAD_SCRATCH;
    GpuContext *state = g_game_work.draw_buffer;
    u8 *packet_start = state->packetCursor;
    RotatingQuadVertex *vertices;
    RotatingQuadVertex *vertex_record;

    scratch->ordering_table = &state->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->packet_cursor = packet_start;

            /* This address is needed only by the loop's terminal writeback. */
    {
        GpuContext **state_slot = &g_game_work.draw_buffer;

        if (particle_quad_count > 0) {
            vertices = particle_quad_vertices;
            vertex_record = vertices;

            do {
                POLY_G4 *quad;
                u32 *row_left;
                u32 *row_right;
                u32 *next_row_left;
                u32 *next_row_right;
                RotatingQuadVertex *next_row;
                RotatingQuadVertex *next_right_ptr;
                u32 next_right_xy;
                s32 row_start;
                s32 next_row_index;
                u16 row_z;
                u16 next_row_z;
                EmptyCallArg late_stores;

                row_left = &scratch->vertices[0].xy;
                row_start = quad_index & ~0xF;
                quad = scratch->packet_cursor;
                row_right = &scratch->vertices[1].xy;
                next_row_left = &scratch->vertices[2].xy;
                scratch->packet_cursor = quad + 1;
                scratch->vertices[0].xy = vertex_record->xy.word;
                scratch->vertices[1].xy = vertices[row_start + ((quad_index + 1) & 0xF)].xy.word;
                next_row = vertices + 16;
                next_right_ptr = (RotatingQuadVertex *)(((u32)row_start + (u32)((quad_index + 1) & 0xF)) * 8 + (unsigned long)next_row);
                scratch->vertices[2].xy = next_row[quad_index].xy.word;
                next_right_xy = next_right_ptr->xy.word;
                next_row_right = &scratch->vertices[3].xy;
                row_z = vertex_record->z;
                scratch->vertices[0].z = row_z;
                scratch->vertices[1].z = row_z;
                next_row_index = quad_index + 16;
                next_row_z = vertices[next_row_index].z;

                /* BYTES: The trailing argument keeps the final corner stores after the output addresses. */
                scratch->ot_index = RotTransPers4(
                    row_left, row_right, next_row_left, next_row_right,
                    (u32 *)&quad->x0, (u32 *)&quad->x1,
                    (u32 *)&quad->x2, (u32 *)&quad->x3,
                    (u32 *)&scratch->depth_cue, (u32 *)&scratch->gte_flag,
                    (scratch->vertices[3].xy = next_right_xy,
                     scratch->vertices[2].z = next_row_z,
                     scratch->vertices[3].z = next_row_z,
                     late_stores));
                scratch->ot_index -= 8;

                if (scratch->ot_index < 0x1E0U) {
                    DR_MODE *draw_mode;

                    if ((quad_index % 32) < 16) {
                        /* BYTES: Each vertex RGB value and its following byte are stored together in one word. Separate members write the bytes individually. */
                        *(u32 *)&quad->red1 = row_quad_top_color;
                        /* BYTES: Each vertex RGB value and its following byte are stored together in one word. Separate members write the bytes individually. */
                        *(u32 *)&quad->red0 = row_quad_top_color;
                        /* BYTES: Each vertex RGB value and its following byte are stored together in one word. Separate members write the bytes individually. */
                        *(u32 *)&quad->red3 = row_quad_bottom_color;
                        /* BYTES: Each vertex RGB value and its following byte are stored together in one word. Separate members write the bytes individually. */
                        *(u32 *)&quad->red2 = row_quad_bottom_color;
                    } else {
                        /* BYTES: Each vertex RGB value and its following byte are stored together in one word. Separate members write the bytes individually. */
                        *(u32 *)&quad->red3 = row_quad_top_color;
                        /* BYTES: Each vertex RGB value and its following byte are stored together in one word. Separate members write the bytes individually. */
                        *(u32 *)&quad->red2 = row_quad_top_color;
                        /* BYTES: Each vertex RGB value and its following byte are stored together in one word. Separate members write the bytes individually. */
                        *(u32 *)&quad->red1 = row_quad_bottom_color;
                        /* BYTES: Each vertex RGB value and its following byte are stored together in one word. Separate members write the bytes individually. */
                        *(u32 *)&quad->red0 = row_quad_bottom_color;
                    }

                    SetPolyG4(quad);
                    quad->code |= 2;
                    AddPrim(scratch->ordering_table + scratch->ot_index, quad);

                    draw_mode = scratch->packet_cursor;
                    scratch->packet_cursor = draw_mode + 1;
                    SetDrawMode(draw_mode, 0, 0,
                                  (u16)GetTPage(0, 1, 0, 0), 0);
                    AddPrim(scratch->ordering_table + scratch->ot_index,
                                  draw_mode);
                }

                vertex_record++;
                quad_index++;
            } while (quad_index < particle_quad_count);
        }
        (*state_slot)->packetCursor = scratch->packet_cursor;
    }
    return 0;
}
