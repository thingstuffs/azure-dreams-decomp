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
s32 draw_adjacent_row_quads(struct RadialColorEffectBody *unused_effect, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    s32 quad_index = 0;
    PackedShadedQuadScratch *scratch = PACKED_SHADED_QUAD_SCRATCH;
    GpuContext *draw_buffer = g_game_work.draw_buffer;

    scratch->packet_cursor = draw_buffer->packetCursor;
    scratch->ordering_table = &draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];

            /* This address is needed only by the loop's terminal writeback. */
    {
        GpuContext **state_slot = &g_game_work.draw_buffer;

        if (particle_quad_count > 0) {

            do {
                POLY_G4 *quad;
                u32 next_right_xy;
                s32 row_start;
                s32 next_column;
                s32 next_row_index;
                u16 row_z;
                u16 next_row_z;
                u32 *last_corner;
                EmptyCallArg late_stores;

                row_start = quad_index & ~PARTICLE_GRID_COLUMN_MASK;
                next_column = (quad_index + 1) & PARTICLE_GRID_COLUMN_MASK;
                quad = scratch->packet_cursor;
                scratch->packet_cursor = quad + 1;
                scratch->vertices[0].packed.xy = particle_quad_vertices[quad_index].xy.word;
                scratch->vertices[1].packed.xy = particle_quad_vertices[row_start + next_column].xy.word;
                scratch->vertices[2].packed.xy = (particle_quad_vertices + PARTICLE_GRID_COLUMNS)[quad_index].xy.word;
                next_right_xy = (particle_quad_vertices + PARTICLE_GRID_COLUMNS)[row_start + next_column].xy.word;
                row_z = particle_quad_vertices[quad_index].z;
                scratch->vertices[0].packed.z = row_z;
                scratch->vertices[1].packed.z = row_z;
                next_row_index = quad_index + PARTICLE_GRID_COLUMNS;
                next_row_z = particle_quad_vertices[next_row_index].z;

                last_corner = &scratch->vertices[3].packed.xy;
                /* BYTES: The trailing argument keeps the final corner stores after the output addresses. */
                scratch->ot_index = RotTransPers4(
                    &scratch->vertices[0].packed.xy, &scratch->vertices[1].packed.xy, &scratch->vertices[2].packed.xy, last_corner,
                    (u32 *)&quad->x0, (u32 *)&quad->x1,
                    (u32 *)&quad->x2, (u32 *)&quad->x3,
                    (u32 *)&scratch->depth_cue, (u32 *)&scratch->gte_flag,
                    (scratch->vertices[3].packed.xy = next_right_xy,
                     scratch->vertices[2].packed.z = next_row_z,
                     scratch->vertices[3].packed.z = next_row_z,
                     late_stores));
                scratch->ot_index -= 8;

                if (scratch->ot_index < GPU_ORDER_DEPTH_LIMIT) {
                    DR_MODE *draw_mode;

                    if ((quad_index % PARTICLE_GRID_COLOR_PERIOD) < PARTICLE_GRID_COLUMNS) {
                        /* BYTES: Each color and its command byte share one word store. */
                        *(u32 *)&quad->red0 = *(u32 *)&quad->red1 = row_quad_even_color.word;
                        /* BYTES: Each color and its command byte share one word store. */
                        *(u32 *)&quad->red2 = *(u32 *)&quad->red3 = row_quad_odd_color.word;
                    } else {
                        /* BYTES: Each color and its command byte share one word store. */
                        *(u32 *)&quad->red2 = *(u32 *)&quad->red3 = row_quad_even_color.word;
                        /* BYTES: Each color and its command byte share one word store. */
                        *(u32 *)&quad->red0 = *(u32 *)&quad->red1 = row_quad_odd_color.word;
                    }

                    SetPolyG4(quad);
                    quad->code |= GPU_CODE_SEMI_TRANS;
                    AddPrim(scratch->ordering_table + scratch->ot_index, quad);

                    draw_mode = scratch->packet_cursor;
                    scratch->packet_cursor = draw_mode + 1;
                    SetDrawMode(draw_mode, 0, GPU_DITHER_OFF,
                                  GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0), 0);
                    AddPrim(scratch->ordering_table + scratch->ot_index,
                                  draw_mode);
                }

                quad_index++;
            } while (quad_index < particle_quad_count);
        }
        (*state_slot)->packetCursor = scratch->packet_cursor;
    }
    return 0;
}
