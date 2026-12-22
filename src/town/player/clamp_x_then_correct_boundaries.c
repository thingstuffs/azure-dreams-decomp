#include "common.h"
#include "town/player.h"

/* Pass the input to clamp_x_to_probe_bounds, then correct_fixed_point_value_at_boundaries. */
void clamp_x_then_correct_boundaries(ObjectPosition *position) {
    clamp_x_to_probe_bounds(position);
    correct_fixed_point_value_at_boundaries(position);
}
