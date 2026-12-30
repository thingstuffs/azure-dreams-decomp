#include "common.h"
#include "town/data.h"
#include "town/player.h"

/* Push the point to the nearest edge of each containing rectangle and return the hit side flags. */
s32 push_point_to_containing_edges(s32 *x, s32 *y) {
    s32 nearest_side[2];
    s32 edge_dist[PLAYER_RECT_WORDS];
    s32 *bounds;
    s32 hit_sides;
    s32 bounds_index;
    s32 first_min_x;
    s32 min_y_side;

    first_min_x = player_blocking_rects[PLAYER_RECT_MIN_X];
    hit_sides = 0;
    if (first_min_x != PLAYER_RECTS_END) {
        min_y_side = PLAYER_RECT_MIN_Y;
        for (bounds_index = 0; player_blocking_rects[bounds_index] !=
                               PLAYER_RECTS_END;
             bounds_index += PLAYER_RECT_WORDS) {
            bounds = &player_blocking_rects[bounds_index];
            edge_dist[PLAYER_RECT_MIN_X] = *x - bounds[PLAYER_RECT_MIN_X];
            if (edge_dist[PLAYER_RECT_MIN_X] > 0) {
                edge_dist[PLAYER_RECT_MAX_X] = bounds[PLAYER_RECT_MAX_X] - *x;
                if (edge_dist[PLAYER_RECT_MAX_X] > 0) {
                    edge_dist[PLAYER_RECT_MIN_Y] = *y - bounds[PLAYER_RECT_MIN_Y];
                    if (edge_dist[PLAYER_RECT_MIN_Y] > 0) {
                        edge_dist[PLAYER_RECT_MAX_Y] = bounds[PLAYER_RECT_MAX_Y] - *y;
                        if (edge_dist[PLAYER_RECT_MAX_Y] > 0) {
                            if (edge_dist[PLAYER_RECT_MAX_X] < edge_dist[PLAYER_RECT_MIN_X]) {
                                edge_dist[PLAYER_RECT_MIN_X] = edge_dist[PLAYER_RECT_MAX_X];
                                nearest_side[0] = PLAYER_RECT_MAX_X;
                            } else {
                                nearest_side[0] = PLAYER_RECT_MIN_X;
                            }
                            if (edge_dist[PLAYER_RECT_MIN_Y] > edge_dist[PLAYER_RECT_MAX_Y]) {
                                edge_dist[PLAYER_RECT_MIN_Y] = edge_dist[PLAYER_RECT_MAX_Y];
                                nearest_side[1] = PLAYER_RECT_MAX_Y;
                            } else {
                                nearest_side[1] = min_y_side;
                            }
                            if (edge_dist[0] > edge_dist[2]) {
                                if (nearest_side[1] == min_y_side) {
                                    hit_sides |= 0x100;
                                    *y = bounds[PLAYER_RECT_MIN_Y];
                                } else {
                                    hit_sides |= 0x1000;
                                    *y = bounds[PLAYER_RECT_MAX_Y];
                                }
                            } else if (nearest_side[0] == PLAYER_RECT_MIN_X) {
                                hit_sides |= 1;
                                *x = bounds[PLAYER_RECT_MIN_X];
                            } else {
                                hit_sides |= 0x10;
                                *x = bounds[PLAYER_RECT_MAX_X];
                            }
                        }
                    }
                }
            }
        }
    }
    return hit_sides;
}
