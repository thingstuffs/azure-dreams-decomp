#include "town/player/position_handlers.h"
#include "common.h"
#include "shared/entity.h"
#include "sdk/libc.h"
#include "town/player.h"
#include "town/data.h"
#include "town/player/probe_offset_data.h"

/* Queries the input and, for a large offset, returns the larger original or shifted result. */
s16 get_probe_max_result(ObjectPosition *position) {
    s32 sample[6];
    s16 original_result;
    s32 **probe_offset_slot;
    ObjectPosition *source;
    s16 shifted_result;
    s32 offset;

    probe_offset_slot = &town_probe_adjustment_samples;
    source = position;
    sample[0] = source->x.v;
    sample[1] = source->y.v;
    sample[2] = source->z.v;
    original_result = find_greatest_surface_x_over_probes(sample, *probe_offset_slot, 6);
    offset = town_primary_probe_offset;
    if (abs(offset) <= 0x140000) {
        return original_result;
    }

    sample[0] = source->x.v - (offset / 2);
    shifted_result = find_greatest_surface_x_over_probes(sample, *probe_offset_slot, 6);
    if (original_result < shifted_result) {
        return shifted_result;
    }
    return original_result;
}
