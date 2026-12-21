/* Recovered retail twin. */
#include "common.h"
#include "town/map/surface_queries.h"
#include "town/map.h"

#include "shared/vector.h"
#include "town/scene/secondary_probe_samples_data.h"

/* Queries a surface X bound at an indexed offset, subtracting that offset's X unless the result is 0x7FFF. */
s16 evaluate_summed_vector_minus_base(IntVector3 *position,
                                        TownProbeSample *offsets,
                                        s32 offset_index)
{
    SurfaceQueryScratch query_position;
    TownProbeSample *offset;
    s16 result;

    /* Keep the scaled index first in the address calculation. */
    offset = offsets - (-offset_index);

    query_position.position.x.v = position->x + offset->x;
    query_position.position.y.v = position->y + offset->y;
    query_position.position.z.v = position->z + offset->z;

    result = find_smallest_surface_x_at(&query_position.position);

    /* Preserve the sentinel when no surface intersects the sample. */
    if (result == (s16)0x7FFF) {
        return (u16)0x7FFF;
    }

    /* Convert the fixed-point displacement to whole units toward zero. */
    return result - offset->x / 0x10000;
}
