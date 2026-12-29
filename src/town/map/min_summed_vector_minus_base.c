#include "common.h"
#include "town/map.h"

#include "town/scene/secondary_probe_samples_data.h"

/* Returns the minimum indexed value, or 0x7FFF if the count is nonpositive. */
s16 find_smallest_surface_x_over_probes(IntVector3 *position, TownProbeSample *offsets, s32 count) {
    s16 sample_x;
    s16 minimum;
    s32 index;

    minimum = TOWN_NO_WALL_X;
    index = 0;
    if (count > 0) {
        do {
            sample_x = find_smallest_surface_x_at_probe(position, offsets, index);
            if ((sample_x << 0x10) < (minimum << 0x10)) {
                minimum = sample_x;
            }
            index += 1;
        } while (index < count);
    }
    return minimum;
}
