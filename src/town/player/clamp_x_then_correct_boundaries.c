#include "common.h"
#include "town/player.h"

/* Pass the input to clamp_x_to_probe_bounds, then clamp_y_to_probe_bounds. */
void clamp_x_then_correct_boundaries(ObjectPosition *position) {
    clamp_x_to_probe_bounds(position);
    clamp_y_to_probe_bounds(position);
}
