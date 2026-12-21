#include "shared/gpu_packets.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "dungeon/monster/golem.h"
#include "sdk/libc.h"

#include "dungeon/effect/particle/create_randomly_rotated_sprite_object.h"

/* A three-point shaded polyline occupies eight words. The renderer sets
 * the length byte separately before updating the low 24 bits of the tag. */
typedef struct S_80175A90_2 {
    /* UNION: draw_randomized_shaded_polylines sets the length byte at +3 of each prim it takes from the
     * packet cursor, then rewrites the low 24 bits of the same tag word when it links that prim. Byte trial:
     * the byte store spelled on a plain u32 word (mask and or) compiles differently. */
    union { struct { u32 v; } at00; struct { u8 pad[0x3]; u8 v; } at03; } unk_00;   /* overlapping accesses */
    u8 r0, g0, b0, code;
    u16 x0, y0;
    u8 r1, g1, b1, pad_0F;
    u16 x1, y1;
    u8 r2, g2, b2, pad_17;
    u16 x2, y2;
    u32 terminator;
} S_80175A90_2;

/*
 * Projects six jittered red three-point lines plus a center line between two positions, and queues
 * them by depth.
 */
void draw_randomized_shaded_polylines(ObjectPosition *start_pos, ObjectPosition *end_pos)
{
    GameWork *render_state = &g_game_work;
    ProjectedQuadScratch *scratch = PROJECTED_QUAD_SCRATCH;
    S_80175A90_2 *prim;
    s32 line_index = 0;
    s32 endpoint_red = 0xC0;
    u32 addr_mask = 0x00FFFFFF;
    u32 length_mask = 0xFF000000;

    GpuContext *initial_context = render_state->draw_buffer;

    scratch->ordering_table = &initial_context->orderTag[GPU_ORDER_DEPTH_BASE];

    do {
        u32 depth;
        GpuContext *context = render_state->draw_buffer;
        s32 offset;

        prim = context->packetCursor;
        context->packetCursor = prim + 1;

        prim->code = 0x58;
        prim->unk_00.at03.v = 7;
        prim->terminator = 0x55555555;
        prim->code |= 2;

        scratch->vertices[0].vx = start_pos->x.w.i;
        scratch->vertices[0].vy = start_pos->y.w.i;
        scratch->vertices[0].vz = start_pos->z.w.i;

        scratch->vertices[1].vx =
            (start_pos->x.w.i + end_pos->x.w.i) / 2;
        scratch->vertices[1].vy =
            (start_pos->y.w.i + end_pos->y.w.i) / 2;
        scratch->vertices[1].vz =
            (start_pos->z.w.i + end_pos->z.w.i) / 2;

        scratch->vertices[2].vx = end_pos->x.w.i;
        scratch->vertices[2].vy = end_pos->y.w.i;
        scratch->vertices[2].vz = end_pos->z.w.i;

        offset = (rand() % 9) + 4;
        switch (line_index) {
        case 0:
            scratch->vertices[0].vx -= 2;
            scratch->vertices[1].vx += offset;
            scratch->vertices[2].vx -= offset;
            break;
        case 1:
            scratch->vertices[0].vy -= 2;
            scratch->vertices[1].vy += offset;
            scratch->vertices[2].vy -= offset;
            break;
        case 2:
            scratch->vertices[0].vz -= 2;
            scratch->vertices[1].vz += offset;
            scratch->vertices[2].vz -= offset;
            break;
        case 3:
            scratch->vertices[0].vx += 2;
            scratch->vertices[1].vx -= offset;
            scratch->vertices[2].vx += offset;
            break;
        case 4:
            scratch->vertices[0].vy += 2;
            scratch->vertices[1].vy -= offset;
            scratch->vertices[2].vy += offset;
            break;
        case 5:
            scratch->vertices[0].vz += 2;
            scratch->vertices[1].vz -= offset;
            scratch->vertices[2].vz += offset;
            break;
        case 6:
            break;
        }

        prim->g0 = 0x40;
        prim->b0 = 0x40;
        prim->r1 = 0x40;
        prim->g2 = 0x40;
        prim->b2 = 0x40;
        prim->r0 = endpoint_red;
        prim->g1 = 0;
        prim->b1 = 0;
        prim->r2 = endpoint_red;

        scratch->ot_index = func_80065530(
            &scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2],
            &scratch->screen[0].word, &scratch->screen[1].word, &scratch->screen[2].word,
            &scratch->depth_cue, &scratch->gte_flag);

        prim->x0 = scratch->screen[0].parts.x;
        prim->y0 = scratch->screen[0].parts.y;
        prim->x1 = scratch->screen[1].parts.x;
        prim->y1 = scratch->screen[1].parts.y;
        prim->x2 = scratch->screen[2].parts.x;
        prim->y2 = scratch->screen[2].parts.y;

        depth = scratch->ot_index;
        if (depth < 0x1E0) {
            prim->unk_00.at00.v =
                (prim->unk_00.at00.v & length_mask) |
                (scratch->ordering_table[depth] & addr_mask);
            scratch->ordering_table[scratch->ot_index] =
                (scratch->ordering_table[scratch->ot_index] & length_mask) |
                ((u32)prim & addr_mask);
        }

        line_index++;
    } while (line_index < 7);
}
