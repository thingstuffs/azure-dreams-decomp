#include "common.h"
#include "shared/entity.h"
#include "sdk/libc.h"
#include "town/player/position.h"
#include "dungeon/system.h"
#include "town/data.h"

#include "town/player/probe_offset_data.h"

/* Queries the input and, for a large offset, returns the larger original or shifted result. */
s16 query_larger_position_result(ObjectPosition *position) {
    ObjectPosition sample;
    s16 original_result;
    TownProbeSample **probe_offset_slot;
    ObjectPosition *source;
    s16 shifted_result;
    s32 offset;

    probe_offset_slot = &town_position_entry_samples;
    source = position;
    sample.x.v = source->x.v;
    sample.y.v = source->y.v;
    sample.z.v = source->z.v;
    original_result = get_maximum_sampled_offset_value(&sample, *probe_offset_slot, 6);
    offset = town_secondary_probe_offset;
    if (abs(offset) <= 0x140000) {
        return original_result;
    }

    sample.y.v = source->y.v - (offset / 2);
    shifted_result = get_maximum_sampled_offset_value(&sample, *probe_offset_slot, 6);
    if (original_result < shifted_result) {
        return shifted_result;
    }
    return original_result;
}
