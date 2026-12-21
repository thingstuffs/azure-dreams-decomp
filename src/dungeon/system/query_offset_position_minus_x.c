#include "town/map/position.h"
#include "common.h"
#include "town/map/surface_queries.h"
#include "dungeon/system.h"




/* Evaluates the summed vector and subtracts the entry's integer first component on success. */
s16 query_offset_position_minus_x(SurfaceQueryOffset *vector, SurfaceQueryOffset *entries, s32 entry_index)
{
    SurfaceQueryScratch sum;
    SurfaceQueryOffset *entry = entries - (-entry_index);
    s32 result;

    sum.position.x.v = vector->x + entry->x;
    sum.position.y.v = vector->y + entry->y;
    sum.position.z.v = vector->z + entry->z;
    result = find_greatest_cell_intersection_at(&sum.position);

    if ((result << 16) == 0) {
        return 0;
    }
    return (s16)(result - (entry->x / 0x10000));
}
