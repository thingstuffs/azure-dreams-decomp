#include "town/map/surface_queries.h"

typedef unsigned long uptr;


/* Evaluate the vector sum and adjust a nonzero result by the entry's integer x component. */
s16 query_offset_position_minus_x(SurfaceQueryOffset *vector, SurfaceQueryOffset *entries, s32 entry_index)
{
    SurfaceQueryScratch sum;
    s32 offset = entry_index * 16;
    SurfaceQueryOffset *entry = (SurfaceQueryOffset *)((uptr)offset + (uptr)entries);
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
