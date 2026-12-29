#include "common.h"

#include "engine/effect.h"
#include "dungeon/level/movement_limits.h"

enum { SCAN_QUAD_EDGES = 4 };

/* Initialize four polygon edges for rasterization and return the aligned minimum y. */
s16 init_polygon_edges(SVECTOR *vertices, ScanEdge *edges, u16 *edge_count) {
    s32 min_y = 0x7FFF;
    s32 i;
    ScanEdge *edge = edges;

    for (i = 0; i < SCAN_QUAD_EDGES; i++, edge++) {
        s32 dy = vertices[i].vy - vertices[i + 1].vy;

        if (dy == 0) {
            edge->state = SCAN_EDGE_INACTIVE;
            *edge_count -= 1;
        } else {
            s32 top;
            s32 bottom;
            s32 top_y;

            if (dy < 0) {
                top = i;
                bottom = i + 1;
            } else {
                top = i + 1;
                bottom = i;
            }
            edge->x = vertices[top].vx;
            top_y = vertices[top].vy & -0x40;
            edge->start_y = top_y;
            if (top_y < min_y) {
                min_y = top_y;
            }
            edge->error = edge->remaining = vertices[bottom].vy - top_y;
            edge->error_dec = edge->remaining << 7;
            edge->x_inc = vertices[bottom].vx - edge->x;
            edge->remaining_x = __builtin_abs(edge->x_inc);
            edge->error_inc = edge->remaining_x << 7;
            if (edge->x_inc > 0) {
                edge->x_inc = TILE_SIZE;
            } else if (edge->x_inc < 0) {
                edge->x_inc = -0x40;
            }
            edge->remaining_x += 0x20;
            edge->pad_24 = edge->remaining_x;
            edge->state = SCAN_EDGE_WAITING;
        }
    }

    return min_y & -0x40;
}
