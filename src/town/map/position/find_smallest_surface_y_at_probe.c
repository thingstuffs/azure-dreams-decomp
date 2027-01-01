#include "common.h"
#include "town/map/surface_queries.h"
#include "town/map/position.h"

#include "shared/vector.h"
#include "town/scene/secondary_probe_samples_data.h"

/* Returns the smallest surface Y found at the position plus an offset, less the offset's Y in whole units, or 0x7FFF
 * when there is none. */
s16 find_smallest_surface_y_at_probe(IntVector3 *position,
                                     TownProbeSample *offsets,
                                     s32 offset_index) {
    SurfaceQueryScratch query_position;
    TownProbeSample *offset;
    s16 result;

    /* Keep the scaled index first in the address calculation. */
    offset = offsets - (-offset_index);

    query_position.position.x.v = position->x + offset->x;
    query_position.position.y.v = position->y + offset->y;
    query_position.position.z.v = position->z + offset->z;

    result = find_smallest_surface_y_at(&query_position.position);

    /* Preserve the sentinel when no surface intersects the sample. */
    if (result == TOWN_NO_WALL_Y) {
        return TOWN_NO_WALL_Y;
    }

    /* Convert the fixed-point displacement to whole units toward zero. */
    return result - offset->y / 0x10000;
}
