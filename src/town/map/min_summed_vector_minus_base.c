#include "common.h"
#include "town/map.h"

#include "town/scene/secondary_probe_samples_data.h"

/* Returns the minimum indexed value, or 0x7FFF if the count is nonpositive. */
s16 find_smallest_surface_x_over_probes(IntVector3 *position, TownProbeSample *data, s32 count) {
    s16 value;
    s16 minimum;
    s32 index;

    minimum = 0x7FFF;
    index = 0;
    if (count > 0) {
        do {
            value = find_smallest_surface_x_at_probe(position, data, index);
            if ((value << 0x10) < (minimum << 0x10)) {
                minimum = value;
            }
            index += 1;
        } while (index < count);
    }
    return minimum;
}
