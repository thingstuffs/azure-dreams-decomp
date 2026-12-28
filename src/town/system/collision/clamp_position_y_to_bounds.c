#include "town/scene/flags.h"
#include "shared/entity.h"
#include "common.h"
#include "town/scene/motion/offset_queries.h"
#include "town/scene/motion.h"

/* Keeps Y within the sampled bounds: on reaching one, sets Y to it, stops the Y motion and flags that side on the
 * collider. */
void clamp_position_y_to_bounds(struct MovingCollider *collider, ObjectPosition *position) {
    s32 upper_bound;
    s32 lower_bound;

    upper_bound = min_sampled_position_minus_y_offset(position) << 0x10;
    if (position->y.v >= upper_bound) {
        stop_at_max_y(collider, position, upper_bound);
    }
    lower_bound = (query_position_with_second_component_offset(position) << 0x10) - 1;
    if (lower_bound >= position->y.v) {
        stop_at_min_y(collider, position, lower_bound);
    }
}
