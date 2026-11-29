#include "town/map/surface_queries.h"

/* Recovered retail twin. */
typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned long uptr;

typedef struct Vec4 {
    s32 x;
    s32 y;
    s32 z;
    s32 pad;
} Vec4;

typedef struct WorkVec {
    SurfaceQueryPosition position;
    s32 unused[3];
} WorkVec;


/* Queries the highest valid surface at an indexed offset and removes its Y offset, preserving zero. */
s16 adjust_summed_vector_by_entry_component(Vec4 *vector, Vec4 *entries, s32 entry_index)
{
    WorkVec sum;
    s32 offset = entry_index * 16;
    Vec4 *entry = (Vec4 *)((uptr)offset + (uptr)entries);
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
