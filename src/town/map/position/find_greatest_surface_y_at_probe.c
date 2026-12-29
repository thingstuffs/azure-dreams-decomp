#include "town/map/surface_queries.h"


/* Returns the largest surface Y found at the position plus an offset, less the offset's Y in whole units, or 0 when
 * there is none. */
s16 find_greatest_surface_y_at_probe(ObjectPosition *vector, SurfaceQueryOffset *entries, s32 entry_index)
{
    SurfaceQueryScratch sum;
    s16 result;

    sum.position.x.v = vector->x.v + entries[entry_index].x;
    sum.position.y.v = vector->y.v + entries[entry_index].y;
    sum.position.z.v = vector->z.v + entries[entry_index].z;
    result = find_greatest_surface_y_at(&sum.position);

    if (result == 0) {
        return 0;
    }
    return result - (entries[entry_index].y / 0x10000);
}
