#include "town/map/surface_queries.h"

/* Recovered retail twin. */
typedef unsigned long uptr;


/* Queries the highest valid surface at an indexed offset and removes its Y offset, preserving zero. */
s16 adjust_summed_vector_by_entry_component(SurfaceQueryOffset *vector, SurfaceQueryOffset *entries, s32 entry_index)
{
    SurfaceQueryScratch sum;
    s32 offset = entry_index * 16;
    SurfaceQueryOffset *entry = (SurfaceQueryOffset *)((uptr)offset + (uptr)entries);
    s32 result;

    sum.position.x.v = vector->x + entry->x;
    sum.position.y.v = vector->y + entry->y;
    sum.position.z.v = vector->z + entry->z;
    result = find_highest_valid_cell_height_at(&sum.position);

    if ((result << 16) == 0) {
        return 0;
    }
    return (s16)(result - (entry->y / 0x10000));
}
