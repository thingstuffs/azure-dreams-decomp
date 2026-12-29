#include "town/player/position_handlers.h"
#include "common.h"
#include "sdk/libc.h"
#include "shared/entity.h"
#include "town/player.h"
#include "town/scene/motion/offset_queries.h"
#include "town/scene/secondary_probe_samples_data.h"

#include "town/player/probe_offset_data.h"

/* Return the smaller probe result, probing again half the displacement back on Y when it is over 20 units. */
s32 get_probe_min_y_result(ObjectPosition *input_pos) {
    TownPositionQueryScratch probe_pos;
    s16 initial_result;
    s32 result;
    s32 probe_offset;

    probe_pos.position.x = input_pos->x.v;
    probe_pos.position.y = input_pos->y.v;
    probe_pos.position.z = input_pos->z.v;
    initial_result = find_smallest_surface_y_over_probes(&probe_pos.position, town_secondary_probe_samples, 6);
    probe_offset = town_secondary_probe_offset;
    if (abs(probe_offset) <= 0x140000) {
        return initial_result;
    }
    probe_pos.position.y = input_pos->y.v - (probe_offset / 2);
    result = find_smallest_surface_y_over_probes(&probe_pos.position, town_secondary_probe_samples, 6);
    if (result < initial_result) {
        return result;
    }
    return initial_result;
}
