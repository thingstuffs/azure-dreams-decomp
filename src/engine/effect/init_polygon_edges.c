#include "common.h"

#include "engine/effect.h"

/* Initialize four polygon edges for rasterization and return the aligned minimum y. */
s32 init_polygon_edges(SVECTOR *vertex_data, ScanEdge *edges, u16 *edge_count) {
    long bottom_vertex = (long)vertex_data;
    s32 min_y;
    s32 edge_index;      /* t1 */
    s32 grid_mask;  /* t5 */
    s32 *edge_state;    /* t0 */
    SVECTOR *vertex; /* t2 */
    long top_vertex;
    SVECTOR *vertices = vertex_data;
    s32 top_y;     /* a3 */
    s32 edge_value;
    ScanEdge *edge;
    s32 edge_scratch;
    s32 signed_dx;

    edge = edges;
    min_y = 0x7FFF;
    edge_index = 0;
    grid_mask = -0x40;
    edge_state = &edges->state;
    vertex = vertices;

loop_0:
    {
        top_vertex = vertex[0].vy;
        top_vertex = top_vertex - vertex[1].vy;

        if (top_vertex == 0) {
            *edge_state = -1;
            *edge_count -= 1;
        } else {
            if (top_vertex < 0) {
                top_vertex = edge_index;
                bottom_vertex = edge_index + 1;
            } else {
                top_vertex = edge_index + 1;
                bottom_vertex = edge_index;
            }

            top_vertex <<= 3;
            top_vertex += (long)vertices;
            edge->x = ((s16 *)top_vertex)[0];
            top_y = (s16)(*(u16 *)(top_vertex + 2) & grid_mask);
            top_y = (top_y << 16) >> 16;
            edge_state[-1] = top_y;
            if (top_y < min_y) {
                min_y = top_y;
            }

            bottom_vertex <<= 3;
            bottom_vertex += (long)vertices;
            edge_scratch = ((s16 *)bottom_vertex)[1];
            edge_scratch -= top_y;
            edge_state[-4] = edge_scratch;
            edge_state[-3] = edge_scratch;
            edge_value = edge_state[-4];
            edge_value <<= 7;
            edge_state[-6] = edge_value;

            edge_value = ((s16 *)bottom_vertex)[0];
            edge_scratch = edge->x;
            edge_value = edge_value - edge_scratch;
            edge_state[-2] = edge_value;
            edge_value = __builtin_abs(edge_value);
            edge_state[1] = edge_value;
            signed_dx = edge_state[-2];
            edge_state[-5] = edge_value << 7;
            if (signed_dx > 0) {
                edge_state[-2] = 0x40;
            } else if (signed_dx < 0) {
                edge_state[-2] = grid_mask;
            }
            *edge_state = 0;
            edge_value = edge_state[1] + 0x20;
            edge_state[1] = edge_value;
            edge_state[2] = edge_value;
        }
        vertex++;
        edge_index += 1;
        edge_state += sizeof(*edges) / sizeof(*edge_state);
        edge++;
    }
    if (edge_index < 4)
        goto loop_0;

    return min_y & -0x40;
}
