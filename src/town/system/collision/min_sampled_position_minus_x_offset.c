#include "town/data.h"
#include "common.h"
#include "town/scene/motion/offset_queries.h"
#include "town/map.h"
#include "town/scene/motion.h"
#include "town/scene/motion/offset_sample_data.h"

/*
 * Copies the position with its stored X offset subtracted and returns the minimum indexed query
 * over two town_x_probe_offsets entries.
 */
s16 min_sampled_position_minus_x_offset(ObjectPosition *position) {
    TownPositionQueryScratch record;

    record.position.x = position->x.v - position->velocity_x.v;
    record.position.y = position->y.v;
    record.position.z = position->z.v;
    return find_smallest_surface_x_over_probes(&record.position, town_x_probe_offsets, 2);
}
