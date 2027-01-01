#include "common.h"
#include "shared/entity.h"
#include "shared/game_state.h"
#include "shared/town_building_ids.h"
#include "slus/map_state.h"
#include "slus/town_map_selection_data.h"
#include "town/data.h"
#include "town/map/variant_data.h"
#include "town/player.h"
#include "town/player/position.h"
#include "town/player/state.h"
#include "town/player/state_fields.h"

/* The bounds and blocking rectangles of the town player's movement: setting them up and holding a position to
 * them.
 *
 * Inferred to be one original file, not proven: the routines stand side by side on the disc, and those that others
 * call are called only from near by. */

/* Expands fixed-point bounds to include the inset rectangle. */
void expand_bounds_to_inset_rectangle(PlayerMotionBounds *bounds, TownRectangle *rect) {
    s32 left;
    s32 top;
    s32 right;
    s32 bottom;

    left = (s16)rect->origin_x + rect->x_offset;
    top = (s16)rect->origin_y + rect->y_offset;
    right = left + rect->width;
    bottom = top + rect->height;
    top <<= 16;
    right <<= 16;
    bottom <<= 16;
    left = (left << 16) + 0x1FFFFF;
    top += 0x1FFFFF;
    right += -0x200000;
    bottom += -0x140000;
    if (left < bounds->min_x) {
        bounds->min_x = left;
    }
    if (top < bounds->min_y) {
        bounds->min_y = top;
    }
    if (bounds->max_x < right) {
        bounds->max_x = right;
    }
    if (bounds->max_y < bottom) {
        bounds->max_y = bottom;
    }
}

/* Build player movement bounds from the null-terminated list of inset rectangles. Set a blocking rectangle on maps 8
 * and 11 and an empty list elsewhere. */
void init_place_motion_bounds(struct TownRectangle **entries) {
    s16 map_index;

    player_motion_bounds.min_x = 0x1FFFFFFF;
    player_motion_bounds.min_y = 0x1FFFFFFF;
    player_motion_bounds.max_x = 0;
    player_motion_bounds.max_y = 0;
    for (; *entries != NULL; entries++) {
        expand_bounds_to_inset_rectangle(&player_motion_bounds, *entries);
    }
    map_index = map_runtime_state.map_index;
    if (map_index == 8) {
        player_blocking_rects[PLAYER_RECT_MIN_X] = 0x03000000;
        player_blocking_rects[PLAYER_RECT_MAX_X] = 0x04000000;
        player_blocking_rects[PLAYER_RECT_MAX_Y] = 0x02A00000;
        player_blocking_rects[PLAYER_RECT_MIN_Y] = 0;
        player_blocking_rects[PLAYER_RECT_WORDS] = PLAYER_RECTS_END;
        return;
    }
    if (map_index == 0xB) {
        player_blocking_rects[PLAYER_RECT_MIN_X] = 0;
        player_blocking_rects[PLAYER_RECT_MAX_X] = 0x04A00000;
        player_blocking_rects[PLAYER_RECT_MAX_Y] = 0x03B00000;
        player_blocking_rects[PLAYER_RECT_MIN_Y] = 0;
        player_blocking_rects[PLAYER_RECT_WORDS] = PLAYER_RECTS_END;
        return;
    }
    player_blocking_rects[PLAYER_RECT_MIN_X] = PLAYER_RECTS_END;
}

/* Sets the player's movement bounds and blocking rectangles, adding one more rectangle when the Circuit stands on its
 * lot. */
void init_default_town_motion_bounds(void) {

    player_motion_bounds.min_x = 0x025FFFFF;
    player_motion_bounds.min_y = 0x01000000;
    player_motion_bounds.max_x = 0x1DA00000;
    player_motion_bounds.max_y = 0x1DA00000;
    player_blocking_rects[PLAYER_RECT_MIN_X] = 0xF0000000;
    player_blocking_rects[PLAYER_RECT_MAX_X] = 0x0FE00000;
    player_blocking_rects[PLAYER_RECT_MIN_Y] = 0;
    player_blocking_rects[PLAYER_RECT_MAX_Y] = 0x04000000;
    player_blocking_rects[PLAYER_RECT_WORDS] = 0x10200000;
    player_blocking_rects[5] = 0x30000000;
    player_blocking_rects[6] = 0;
    player_blocking_rects[7] = 0x04000000;
    player_blocking_rects[8] = 0xF0000000;
    player_blocking_rects[9] = 0x0F500000;
    player_blocking_rects[10] = 0;
    player_blocking_rects[11] = 0x065FFFFF;
    player_blocking_rects[12] = 0x10B00000;
    player_blocking_rects[13] = 0x30000000;
    player_blocking_rects[14] = 0;
    player_blocking_rects[15] = 0x065FFFFF;
    player_blocking_rects[16] = 0xF0000000;
    player_blocking_rects[17] = 0x0F980000;
    player_blocking_rects[18] = 0x05E80000;
    player_blocking_rects[19] = 0x065FFFFF;
    player_blocking_rects[20] = 0x10680000;
    player_blocking_rects[21] = 0x30000000;
    player_blocking_rects[22] = 0x05E80000;
    player_blocking_rects[23] = 0x065FFFFF;
    player_blocking_rects[24] = 0x1A100000;
    player_blocking_rects[25] = 0x30000000;
    player_blocking_rects[26] = 0;
    player_blocking_rects[27] = 0x09EFFFFF;
    if (GAME_STATE->building_slots[TOWN_LOT_CIRCUIT][BUILDING_SLOT_CURRENT] == TOWN_BUILDING_CIRCUIT) {
        player_blocking_rects[29] = 0x05F00000;
        player_blocking_rects[28] = 0xF0000000;
        player_blocking_rects[30] = 0;
        player_blocking_rects[31] = 0x09EFFFFF;
        player_blocking_rects[32] = PLAYER_RECTS_END;
    } else {
        player_blocking_rects[28] = PLAYER_RECTS_END;
    }
}

/* Adjust the inner X edges of the third and fourth blocking rectangles outside SCENE_PLACE. */
void adjust_blocking_rect_x_edges_by_y(ObjectPosition *position) {
    s32 y;

    if (map_runtime_state.scene_selector == SCENE_PLACE) {
        return;
    }

    y = position->y.v;
    if (y <= 0x03FFFFFF) {
        player_blocking_rects[9] = 0x0F500000;
        player_blocking_rects[12] = 0x10B00000;
    } else {
        player_blocking_rects[9] = 0x13500000 - y;
        player_blocking_rects[12] = position->y.v + 0x0CB00000;
    }
}

/* In SCENE_PLACE derive bounds from the rectangles and choose obstacles by map index. Otherwise use the town layout. */
void init_player_motion_bounds(struct TownRectangle **entries) {
    if (map_runtime_state.scene_selector == SCENE_PLACE) {
        init_place_motion_bounds(entries);
        return;
    }
    init_default_town_motion_bounds();
}

/* Clamps coordinates to the configured bounds and returns flags for the crossed edges. */
s32 clamp_coordinates_to_bounds(s32 *x_ptr, s32 *y_ptr) {
    s32 x;
    s32 y;
    s32 x_bound;
    s32 y_bound;
    s32 clamp_flags;

    x = *x_ptr;
    x_bound = player_motion_bounds.min_x;
    clamp_flags = TOWN_HIT_NONE;
    if (x < x_bound) {
        *x_ptr = x_bound;
        clamp_flags = TOWN_HIT_MIN_X;
    } else {
        if (player_motion_bounds.max_x < x) {
            *x_ptr = player_motion_bounds.max_x;
            clamp_flags = TOWN_HIT_MAX_X;
        }
    }

    y = *y_ptr;
    y_bound = player_motion_bounds.min_y;
    if (y < y_bound) {
        *y_ptr = y_bound;
        clamp_flags |= TOWN_HIT_MIN_Y;
    } else {
        s32 vertical_bound;
        vertical_bound = player_motion_bounds.max_y;
        if (vertical_bound < y) {
            *y_ptr = vertical_bound;
            clamp_flags |= TOWN_HIT_MAX_Y;
        }
    }
    return clamp_flags;
}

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
    hit_sides = TOWN_HIT_NONE;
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
                            if (edge_dist[PLAYER_RECT_MIN_X] > edge_dist[PLAYER_RECT_MIN_Y]) {
                                if (nearest_side[1] == min_y_side) {
                                    hit_sides |= TOWN_HIT_MAX_Y;
                                    *y = bounds[PLAYER_RECT_MIN_Y];
                                } else {
                                    hit_sides |= TOWN_HIT_MIN_Y;
                                    *y = bounds[PLAYER_RECT_MAX_Y];
                                }
                            } else if (nearest_side[0] == PLAYER_RECT_MIN_X) {
                                hit_sides |= TOWN_HIT_MAX_X;
                                *x = bounds[PLAYER_RECT_MIN_X];
                            } else {
                                hit_sides |= TOWN_HIT_MIN_X;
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

/* Keep the position within limits, bounds and edges, zero the X or Y velocity on a side that was hit and return the
 * hit flags. */
s32 clamp_xy_and_stop_blocked_motion(ObjectPosition *position) {
    s32 status_flags;

    adjust_blocking_rect_x_edges_by_y(position);
    status_flags = clamp_coordinates_to_bounds(&position->x.v, &position->y.v);
    status_flags |= push_point_to_containing_edges(&position->x.v, &position->y.v);
    if (status_flags & (TOWN_HIT_MAX_X | TOWN_HIT_MIN_X)) {
        position->velocity_x.v = 0;
    }
    if (status_flags & (TOWN_HIT_MAX_Y | TOWN_HIT_MIN_Y)) {
        position->velocity_y.v = 0;
    }
    return status_flags;
}
