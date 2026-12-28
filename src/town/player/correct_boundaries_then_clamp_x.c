#include "common.h"
#include "town/player.h"


/* Pass the input to clamp_y_to_probe_bounds, then clamp_x_to_probe_bounds. */
void correct_boundaries_then_clamp_x(ObjectPosition *position) {
    clamp_y_to_probe_bounds(position);
    clamp_x_to_probe_bounds((position));
}
