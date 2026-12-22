#include "common.h"
#include "town/player.h"


/* Pass the input to correct_fixed_point_value_at_boundaries, then clamp_x_to_probe_bounds. */
void correct_boundaries_then_clamp_x(ObjectPosition *position) {
    correct_fixed_point_value_at_boundaries(position);
    clamp_x_to_probe_bounds((position));
}
