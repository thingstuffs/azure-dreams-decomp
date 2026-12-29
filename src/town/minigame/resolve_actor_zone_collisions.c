#include "common.h"
#include "sdk/libc.h"
#include "shared/entity.h"
#include "town/minigame/keima.h"

/* RaceTrackZone.kind names the straight's axis or the first corner tested on a bend. */
enum KeimaZoneKind {
    KEIMA_STRAIGHT_Y = 0,
    KEIMA_STRAIGHT_X = 1,
    KEIMA_BEND_TOP_LEFT = 2,
    KEIMA_BEND_TOP_RIGHT = 3,
    KEIMA_BEND_BOTTOM_LEFT = 4,
    KEIMA_BEND_BOTTOM_RIGHT = 5
};

enum KeimaCollision {
    KEIMA_CLEAR = 0,
    KEIMA_BOUNCED = 1,    /* recoil on both axes */
    KEIMA_CORRECTION = 2  /* box stop or off-course recovery */
};

enum {
    KEIMA_ZONE_COUNT = 16,
    KEIMA_ZONE_FOUND = -1, /* first search only, after committing the index */
    KEIMA_BOX_TOP_Z = -32,
    KEIMA_EDGE_INSET = 8,
    KEIMA_OUTER_CUT = 0x100,
    KEIMA_INNER_CUT = 0x70,
    KEIMA_LIGHT_PUSH = WORLD_UNITS(8),
    KEIMA_MEDIUM_PUSH = WORLD_UNITS(16),
    KEIMA_HEAVY_PUSH = WORLD_UNITS(32),
    KEIMA_RECOIL = 3
};

/* The four macros of this file compile to other code as inline functions. */
#define IN_TRACK_ZONE(actor, zone)             \
    ((actor)->x.w.i >= (zone).x &&             \
     (actor)->y.w.i >= (zone).y &&             \
     (zone).x + (zone).w >= (actor)->x.w.i &&  \
     (zone).y + (zone).h >= (actor)->y.w.i)

/* Take the velocity off this axis's impulse, which cancels the next step and leaves a fading push back,
 * and snap to the entry edge. With zero velocity choose the closer edge, taking the larger coordinate
 * on a tie. */
#define STOP_AT_BOX_EDGE(position, velocity, offset, start, length) {               \
    *(offset) -= (velocity);                                                        \
    if ((velocity) > 0) {                                                           \
        (position) = (start);                                                       \
    } else if ((velocity) < 0) {                                                    \
        (position) = (start) + (length);                                            \
    } else if (abs((position) - (start)) < abs((start) + (length) - (position))) {  \
        (position) = (start);                                                       \
    } else {                                                                        \
        (position) = (start) + (length);                                            \
    }                                                                               \
}

/* Both diagonals have the form y = intercept + slope * x, with slope +1 or -1.
 * A positive gap puts the runner on the side with greater Y. */
static __inline__ s32 distance_from_edge(s32 actor_y, s32 slope_times_x, u32 intercept) {
    s32 edge_y = slope_times_x + intercept;

    return actor_y - edge_y;
}

/* Push along the slower axis. Equal speeds take the X push. */
#define PUSH_RUNNER(actor, offset_x, offset_y, push_x, push_y) {  \
    s32 speed_x = abs((actor)->velocity_x.v);                     \
    s32 speed_y = abs((actor)->velocity_y.v);                     \
    if (speed_y < speed_x) {                                      \
        *(offset_y) += (push_y);                                  \
    } else {                                                      \
        *(offset_x) += (push_x);                                  \
    }                                                             \
}

/* Apply recoil even when this coordinate is already inside the zone. */
#define RECOVER_AXIS(position, velocity, offset, start, length) {  \
    s32 coordinate = (position);                                   \
    s32 edge = (start);                                            \
    if (coordinate < edge) {                                       \
        (position) = (start) + KEIMA_EDGE_INSET;                   \
    } else if (edge + (length) < coordinate) {                     \
        (position) = (start) + (length) - KEIMA_EDGE_INSET;        \
    }                                                              \
    *(offset) -= (velocity) * KEIMA_RECOIL;                        \
}

/* Resolve one runner against the course. The offsets accumulate 16.16 impulses.
 * Corrections touch only the integer halves of X and Y. The caller sets the
 * runner's speed to zero on either nonzero result. */
s32 resolve_actor_zone_collisions(ObjectPosition *runner_motion, s16 *zone_id, s32 *impulse_x, s32 *impulse_y) {
    s32 candidate = 0;
    /* These three carry several values in turn. */
    s32 zone_or_box;       /* BYTES: Separate locals for the zone and the box compile to other code. */
    u32 intercept_or_zone; /* BYTES: Separate locals for the intercept and the last zone compile to other code. */
    s32 zone_y_or_address; /* BYTES: Separate locals for the height and the address compile to other code. */

    /* Try next, current, previous. On a shared boundary the first match wins. */
    for (zone_or_box = *zone_id + 1; zone_or_box >= *zone_id - 1; zone_or_box--) {
        candidate = (zone_or_box + KEIMA_ZONE_COUNT) % KEIMA_ZONE_COUNT;
        if (IN_TRACK_ZONE(runner_motion, race_track_collision_zones[candidate])) {
            *zone_id = candidate;
            candidate = KEIMA_ZONE_FOUND;
            break;
        }
    }

    if (candidate < 0) {
        s32 bend_bound;
        /* runner Y at the box, runner X at the top-right bend */
        s32 test_y_or_x; /* BYTES: Separate locals for the two compile to other code. */
        /* box Y, top-left zone height or top-right zone index */
        s32 box_y_or_zone; /* BYTES: Separate locals for the three compile to other code. */
        s32 right_edge;

        /* Check the optional box once; break leaves it on a miss. Then bends test their limits and straights
         * are clear. Z decreases on a jump: a runner above the box top passes over. */
        zone_or_box = race_track_collision_zones[*zone_id].box_index;
        /* BYTES: The loop never repeats. A plain if compiles to other code. */
        while (zone_or_box >= 0 && runner_motion->z.w.i >= KEIMA_BOX_TOP_Z) {
            s32 box_test_x, box_x;

            box_test_x = runner_motion->x.w.i;
            box_x = race_track_linked_boxes[zone_or_box].x;
            if (box_test_x < box_x) {
                break;
            }
            test_y_or_x = runner_motion->y.w.i;
            box_y_or_zone = race_track_linked_boxes[zone_or_box].y;
            if (test_y_or_x < box_y_or_zone ||
                box_x + race_track_linked_boxes[zone_or_box].w < box_test_x ||
                box_y_or_zone + race_track_linked_boxes[zone_or_box].h < test_y_or_x) {
                break;
            }

            /* A box stops Y only on a Y straight. All other kinds stop X. */
            if (race_track_collision_zones[*zone_id].kind == KEIMA_STRAIGHT_Y) {
                STOP_AT_BOX_EDGE(runner_motion->y.w.i, runner_motion->velocity_y.v, impulse_y,
                                 race_track_linked_boxes[zone_or_box].y,
                                 race_track_linked_boxes[zone_or_box].h);
            } else {
                STOP_AT_BOX_EDGE(runner_motion->x.w.i, runner_motion->velocity_x.v, impulse_x,
                                 race_track_linked_boxes[zone_or_box].x,
                                 race_track_linked_boxes[zone_or_box].w);
            }
            return KEIMA_CORRECTION;
        }

        /* L, T, R, B are the rectangle's left, top, right and bottom coordinates.
         * Each bend tests the outer limit first, then the inner limit.
         * The first failed test adds a push before the common recoil. */
        switch (race_track_collision_zones[*zone_id].kind) {
        case KEIMA_BEND_TOP_LEFT: {
            /* L + T + outer <= x + y <= R + B - inner */
            s32 edge_distance, width_or_partial_intercept;
            s32 zone_x, cut_y;
            s32 edge_test_y, neg_actor_x;

            edge_test_y = runner_motion->y.w.i;
            zone_y_or_address = race_track_collision_zones[*zone_id].y;
            zone_x = race_track_collision_zones[*zone_id].x;
            cut_y = zone_y_or_address + KEIMA_OUTER_CUT;
            intercept_or_zone = zone_x + cut_y;
            neg_actor_x = -runner_motion->x.w.i;
            edge_distance = distance_from_edge(edge_test_y, neg_actor_x, intercept_or_zone);
            bend_bound = zone_y_or_address - KEIMA_INNER_CUT;
            if (edge_distance < 0) {
                PUSH_RUNNER(runner_motion, impulse_x, impulse_y, KEIMA_LIGHT_PUSH, KEIMA_LIGHT_PUSH);
                break;
            }

            width_or_partial_intercept = race_track_collision_zones[*zone_id].w;
            box_y_or_zone = race_track_collision_zones[*zone_id].h;
            width_or_partial_intercept = zone_x + width_or_partial_intercept + bend_bound;
            intercept_or_zone = width_or_partial_intercept + box_y_or_zone;
            edge_distance = distance_from_edge(edge_test_y, neg_actor_x, intercept_or_zone);
            if (edge_distance > 0) {
                PUSH_RUNNER(runner_motion, impulse_x, impulse_y, -KEIMA_MEDIUM_PUSH, -KEIMA_MEDIUM_PUSH);
                break;
            }
            return KEIMA_CLEAR;
        }

        case KEIMA_BEND_TOP_RIGHT: {
            /* T - R + outer <= y - x <= B - L - inner */
            s32 corner_x, line_distance;
            s32 zone_y, actor_y;

            box_y_or_zone = *zone_id;
            test_y_or_x = runner_motion->x.w.i;
            actor_y = runner_motion->y.w.i;
            bend_bound = race_track_collision_zones[box_y_or_zone].x;
            zone_y = race_track_collision_zones[box_y_or_zone].y;
            right_edge = bend_bound + race_track_collision_zones[box_y_or_zone].w;
            corner_x = right_edge - KEIMA_OUTER_CUT;
            intercept_or_zone = zone_y - corner_x;
            line_distance = distance_from_edge(actor_y, test_y_or_x, intercept_or_zone);
            bend_bound += KEIMA_INNER_CUT;
            if (line_distance < 0) {
                PUSH_RUNNER(runner_motion, impulse_x, impulse_y, -KEIMA_LIGHT_PUSH, KEIMA_LIGHT_PUSH);
                break;
            }

            intercept_or_zone = zone_y + race_track_collision_zones[box_y_or_zone].h
                                - bend_bound;
            line_distance = distance_from_edge(actor_y, test_y_or_x, intercept_or_zone);
            if (line_distance > 0) {
                PUSH_RUNNER(runner_motion, impulse_x, impulse_y, KEIMA_MEDIUM_PUSH, -KEIMA_MEDIUM_PUSH);
                break;
            }
            return KEIMA_CLEAR;
        }

        case KEIMA_BEND_BOTTOM_LEFT: {
            /* T - R + inner <= y - x <= B - L - outer */
            s32 zone_index;
            s32 actor_y, actor_x;
            s32 zone_x, zone_max_y, cut_x;
            s32 outer_distance, inner_distance;

            zone_index = *zone_id;
            actor_x = runner_motion->x.w.i;
            actor_y = runner_motion->y.w.i;
            zone_y_or_address = race_track_collision_zones[zone_index].y;
            zone_x = race_track_collision_zones[zone_index].x;
            zone_max_y = zone_y_or_address + race_track_collision_zones[zone_index].h;
            cut_x = zone_x + KEIMA_OUTER_CUT;
            intercept_or_zone = zone_max_y - cut_x;
            outer_distance = distance_from_edge(actor_y, actor_x, intercept_or_zone);
            bend_bound = zone_y_or_address + KEIMA_INNER_CUT;
            if (outer_distance > 0) {
                PUSH_RUNNER(runner_motion, impulse_x, impulse_y, KEIMA_MEDIUM_PUSH, -KEIMA_MEDIUM_PUSH);
                break;
            }

            right_edge = zone_x + race_track_collision_zones[zone_index].w;
            intercept_or_zone = bend_bound - right_edge;
            inner_distance = distance_from_edge(actor_y, actor_x, intercept_or_zone);
            if (inner_distance < 0) {
                PUSH_RUNNER(runner_motion, impulse_x, impulse_y, -KEIMA_HEAVY_PUSH, KEIMA_HEAVY_PUSH);
                break;
            }
            return KEIMA_CLEAR;
        }

        case KEIMA_BEND_BOTTOM_RIGHT: {
            /* L + T + inner <= x + y <= L + T + 2 * width - outer */
            s32 zone_x, zone_y, zone_width, collision_x;
            s32 neg_actor_x, actor_y;
            s32 corner_sum, outer_distance;
            s32 origin_sum, inner_distance;

            zone_y = race_track_collision_zones[*zone_id].y;
            zone_width = race_track_collision_zones[*zone_id].w;
            zone_x = race_track_collision_zones[*zone_id].x;
            corner_sum = zone_y + zone_width;
            collision_x = zone_x - KEIMA_OUTER_CUT;
            corner_sum += collision_x;
            /* This limit uses width twice and never reads height. */
            intercept_or_zone = corner_sum + zone_width;
            neg_actor_x = -runner_motion->x.w.i;
            actor_y = runner_motion->y.w.i;
            outer_distance = distance_from_edge(actor_y, neg_actor_x, intercept_or_zone);
            if (outer_distance > 0) {
                PUSH_RUNNER(runner_motion, impulse_x, impulse_y, -KEIMA_MEDIUM_PUSH, -KEIMA_MEDIUM_PUSH);
                break;
            }

            origin_sum = zone_y + zone_x;
            intercept_or_zone = origin_sum + KEIMA_INNER_CUT;
            inner_distance = distance_from_edge(actor_y, neg_actor_x, intercept_or_zone);
            if (inner_distance < 0) {
                PUSH_RUNNER(runner_motion, impulse_x, impulse_y, KEIMA_HEAVY_PUSH, KEIMA_HEAVY_PUSH);
                break;
            }
            return KEIMA_CLEAR;
        }

        case KEIMA_STRAIGHT_X:
        case KEIMA_STRAIGHT_Y:
            return KEIMA_CLEAR;
        default:
            /* An unknown kind gets recoil without a diagonal push. */
            break;
        }

        *impulse_x -= runner_motion->velocity_x.v * KEIMA_RECOIL;
        *impulse_y -= runner_motion->velocity_y.v * KEIMA_RECOIL;
        return KEIMA_BOUNCED;
    }

    /* No nearby zone matched. Use the old rectangle to correct only the
     * cross-track axis on a straight, both axes on a bend. */
    intercept_or_zone = *zone_id;
    if (race_track_collision_zones[intercept_or_zone].kind != KEIMA_STRAIGHT_X) {
        RECOVER_AXIS(runner_motion->x.w.i, runner_motion->velocity_x.v, impulse_x,
                     race_track_collision_zones[intercept_or_zone].x,
                     race_track_collision_zones[intercept_or_zone].w);
    }
    if (race_track_collision_zones[intercept_or_zone].kind != KEIMA_STRAIGHT_Y) {
        RECOVER_AXIS(runner_motion->y.w.i, runner_motion->velocity_y.v, impulse_y,
                     race_track_collision_zones[intercept_or_zone].y,
                     race_track_collision_zones[intercept_or_zone].h);
    }

    /* After recovery write each hit and keep scanning. The latest zone sets
     * the lower limit, even when the index wraps. */
    zone_or_box = *zone_id + 1;
    if (zone_or_box >= *zone_id - 1) {
        /* BYTES: Direct indexing gives the same result but compiles to other code. */
        zone_y_or_address = (s32)race_track_collision_zones;
        do {
            RaceTrackZone *candidate_zones = (RaceTrackZone *)zone_y_or_address;

            candidate = (zone_or_box + KEIMA_ZONE_COUNT) % KEIMA_ZONE_COUNT;
            if (IN_TRACK_ZONE(runner_motion, candidate_zones[candidate])) {
                *zone_id = candidate;
            }
            zone_or_box--;
        } while (zone_or_box >= *zone_id - 1);
    }
    return KEIMA_CORRECTION;
}
