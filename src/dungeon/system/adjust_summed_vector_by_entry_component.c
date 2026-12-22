#include "common.h"
#include "town/map/surface_queries.h"
#include "dungeon/system.h"

/* Queries the highest valid surface at an indexed offset and removes its Y offset, preserving zero. */
s16 adjust_summed_vector_by_entry_component(SurfaceQueryOffset *vector, SurfaceQueryOffset *entries, s32 entry_index)
{
    SurfaceQueryScratch sum;
    s32 result;

    sum.position.x.v = vector->x + entries[entry_index].x;
    sum.position.y.v = vector->y + entries[entry_index].y;
    sum.position.z.v = vector->z + entries[entry_index].z;
    result = find_highest_valid_cell_height_at(&sum.position);

    if ((s16)result == 0) {
        return 0;
    }
    return (s16)(result - (entries[entry_index].y / 0x10000));
}
