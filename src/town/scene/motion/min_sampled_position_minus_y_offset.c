#include "town/data.h"
#include "common.h"
#include "town/scene/motion/offset_queries.h"
#include "town/scene/motion.h"
#include "town/scene/motion/offset_sample_data.h"

/*
 * Copies the position with its stored Y offset subtracted and returns the minimum of two samples
 * using town_y_probe_offsets.
 */
s16 min_sampled_position_minus_y_offset(ObjectPosition *source_record) {
    TownPositionQueryScratch adjusted_position;

    adjusted_position.position.x = source_record->x.v;
    adjusted_position.position.y = source_record->y.v - source_record->velocity_y.v;
    adjusted_position.position.z = source_record->z.v;
    return find_minimum_sampled_position(&adjusted_position.position, town_y_probe_offsets, 2);
}
