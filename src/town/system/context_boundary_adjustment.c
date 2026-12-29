/* Context boundary adjustment and its file-private helper. */
#include "common.h"
#include "town/scene/collision.h"
#include "town/scene/motion/offset_queries.h"
static void clamp_position_x_to_bounds(struct MovingCollider *collider, ObjectPosition *position);
#include "town.h"

#include "town/scene/flags.h"
#include "town/scene/motion.h"




/* Applies the X bounds adjustment and then the Y bounds clamp to the position. */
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

    upper_bound = min_sampled_position_minus_x_offset(position) << 0x10;
    if (position->x.v >= upper_bound) {
        stop_at_max_x(collider, position, upper_bound);
    }
    lower_bound = (query_position_with_first_component_offset(position) << 0x10) - 1;
    if (lower_bound >= position->x.v) {
        stop_at_min_x(collider, position, lower_bound);
    }
}
