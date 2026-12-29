#include "shared/gpu_packets.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "dungeon/monster/golem.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgte.h"

#include "dungeon/effect/particle/create_randomly_rotated_sprite_object.h"

/* The line_index in draw_randomized_shaded_polylines selects a midpoint displacement. */
enum GolemLineIndex {
    GOLEM_LINE_BEND_POSITIVE_X = 0, /* Bend the midpoint toward positive X and move the ends the opposite way */
    GOLEM_LINE_BEND_POSITIVE_Y = 1, /* Bend the midpoint toward positive Y and move the ends the opposite way */
    GOLEM_LINE_BEND_DOWN = 2, /* Bend the midpoint toward positive Z (down) and move the ends the opposite way */
    GOLEM_LINE_BEND_NEGATIVE_X = 3, /* Bend the midpoint toward negative X and move the ends the opposite way */
    GOLEM_LINE_BEND_NEGATIVE_Y = 4, /* Bend the midpoint toward negative Y and move the ends the opposite way */
    GOLEM_LINE_BEND_UP = 5, /* Bend the midpoint toward negative Z (up) and move the ends the opposite way */
    GOLEM_LINE_STRAIGHT = 6, /* Keep the midpoint halfway between the two endpoints */
    GOLEM_LINE_COUNT = 7, /* Draw the six bent lines and the straight line */
};

/*
 * Projects six jittered red three-point lines plus a center line between two positions, and queues
 * them by depth.
 */
void draw_randomized_shaded_polylines(ObjectPosition *start_pos, ObjectPosition *end_pos)
{
    GameWork *render_state = &g_game_work;
    ProjectedQuadScratch *scratch = PROJECTED_QUAD_SCRATCH;
    LINE_G3 *prim;
    s32 line_index = GOLEM_LINE_BEND_POSITIVE_X;
    s32 endpoint_red = 0xC0;

    GpuContext *initial_context = render_state->draw_buffer;

    scratch->ordering_table = &initial_context->orderTag[GPU_ORDER_DEPTH_BASE];

    do {
        u32 depth;
        GpuContext *context = render_state->draw_buffer;
        s32 offset;

        prim = context->packetCursor;
        context->packetCursor = prim + 1;

        prim->code = GPU_LINE_G3;
        setlen(prim, GPU_LINE_G3_LENGTH);
        prim->pad = GPU_LINE_END;
        prim->code |= GPU_CODE_SEMI_TRANS;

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
        case GOLEM_LINE_BEND_POSITIVE_X:
            scratch->vertices[0].vx -= 2;
            scratch->vertices[1].vx += offset;
            scratch->vertices[2].vx -= offset;
            break;
        case GOLEM_LINE_BEND_POSITIVE_Y:
            scratch->vertices[0].vy -= 2;
            scratch->vertices[1].vy += offset;
            scratch->vertices[2].vy -= offset;
            break;
        case GOLEM_LINE_BEND_DOWN:
            scratch->vertices[0].vz -= 2;
            scratch->vertices[1].vz += offset;
            scratch->vertices[2].vz -= offset;
            break;
        case GOLEM_LINE_BEND_NEGATIVE_X:
            scratch->vertices[0].vx += 2;
            scratch->vertices[1].vx -= offset;
            scratch->vertices[2].vx += offset;
            break;
        case GOLEM_LINE_BEND_NEGATIVE_Y:
            scratch->vertices[0].vy += 2;
            scratch->vertices[1].vy -= offset;
            scratch->vertices[2].vy += offset;
            break;
        case GOLEM_LINE_BEND_UP:
            scratch->vertices[0].vz += 2;
            scratch->vertices[1].vz -= offset;
            scratch->vertices[2].vz += offset;
            break;
        case GOLEM_LINE_STRAIGHT:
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

        scratch->ot_index = RotAverage3(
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
        if (depth < GPU_ORDER_DEPTH_COUNT) {
            addPrim(&scratch->ordering_table[scratch->ot_index], prim);
        }

        line_index++;
    } while (line_index < GOLEM_LINE_COUNT);
}
