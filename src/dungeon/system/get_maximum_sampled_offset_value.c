#include "common.h"
#include "town/map/surface_queries.h"
#include "dungeon/system.h"

/* Return the maximum sampled value across position offsets, with a minimum of zero. */
s32 get_maximum_sampled_offset_value(ObjectPosition *base_position, struct TownProbeSample *offsets, s32 offset_count) {
    s16 sample_value;
    s16 max_value;
    s32 offset_index;

    max_value = 0;
    offset_index = 0;
    if (offset_count > 0) {
        do {
            sample_value = adjust_summed_vector_by_entry_component(base_position, offsets, offset_index);
            if ((sample_value << 0x10) > (max_value << 0x10)) {
                max_value = sample_value;
            }
            offset_index += 1;
        } while (offset_index < offset_count);
    }
    return (s16)max_value;
}
