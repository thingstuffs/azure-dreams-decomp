#include "common.h"
#include "shared/entity.h"
#include "town.h"
#include "town/data.h"
#include "town/map.h"
#include "town/scene/collision.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/scene/motion/offset_queries.h"
#include "town/scene/motion/offset_sample_data.h"

/* Keeps a moving collider inside the sampled bounds, on X and on Y.
 *
 * Inferred to be one original file, not proven: the routines stand side by side on the disc, and those that others
 * call are called only from near by. */

static void clamp_position_x_to_bounds(struct MovingCollider *collider, ObjectPosition *position);

/* Applies the X bounds adjustment and then the Y bounds clamp to the position. Three further places of this source call
 * two other routines, which clamp nothing. */
void apply_bound_adjustments(struct MovingCollider *collider, ObjectPosition *position) {
    clamp_position_x_to_bounds(collider, position);
    clamp_position_y_to_bounds(collider, position);
}

/* Keeps X within the sampled bounds: on reaching one, sets X to it, stops the X motion and flags that side on the
 * collider.
 */
static void clamp_position_x_to_bounds(struct MovingCollider *collider, ObjectPosition *position) {
    s32 upper_bound;
    s32 lower_bound;

    upper_bound = min_sampled_position_minus_x_offset(position) << 16;
    if (position->x.v >= upper_bound) {
        stop_at_max_x(collider, position, upper_bound);
    }
    lower_bound = (max_sampled_position_minus_x_offset(position) << 16) - 1;
    if (lower_bound >= position->x.v) {
        stop_at_min_x(collider, position, lower_bound);
    }
}

/* Keeps Y within the sampled bounds: on reaching one, sets Y to it, stops the Y motion and flags that side on the
 * collider. */
void clamp_position_y_to_bounds(struct MovingCollider *collider, ObjectPosition *position) {
    s32 upper_bound;
    s32 lower_bound;

    upper_bound = min_sampled_position_minus_y_offset(position) << 16;
    if (position->y.v >= upper_bound) {
        stop_at_max_y(collider, position, upper_bound);
    }
    lower_bound = (max_sampled_position_minus_y_offset(position) << 16) - 1;
    if (lower_bound >= position->y.v) {
        stop_at_min_y(collider, position, lower_bound);
    }
}

/*
 * Copies the position with its stored X offset subtracted and returns the minimum indexed query
 * over two town_x_probe_offsets entries.
 */
s16 min_sampled_position_minus_x_offset(ObjectPosition *position) {
    TownPositionQueryScratch query;

    query.position.x = position->x.v - position->velocity_x.v;
    query.position.y = position->y.v;
    query.position.z = position->z.v;
    return find_smallest_surface_x_over_probes(&query.position, town_x_probe_offsets, 2);
}
