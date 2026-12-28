#include "common.h"
#include "town/player.h"

#include "town/scene/secondary_probe_samples_data.h"

/* Call find_smallest_surface_x_at_probe with the input, town_primary_probe_samples, and parameter. */
s16 evaluate_primary_probe_samples(IntVector3 *position, s32 index) {
    return find_smallest_surface_x_at_probe(position, town_primary_probe_samples, index);
}
