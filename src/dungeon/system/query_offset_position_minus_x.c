#include "common.h"
#include "town/map/surface_queries.h"
#include "dungeon/system.h"




/* Evaluates the summed vector and subtracts the entry's integer first component on success. */
s32 query_offset_position_minus_x(SurfaceQueryOffset *vector, s32 entry_base, s32 entry_index) {
    struct { SurfaceQueryPosition position; s32 work[2]; } summed_vector;
    s32 entry_offset;
    s32 result;
    s32 first_fixed;
    s32 first_integer;
    SurfaceQueryOffset *entry;

    entry_offset = entry_index * 0x10;
    entry = entry_offset + entry_base;
    summed_vector.position.x.v = vector->x + entry->x;
    summed_vector.position.y.v = vector->y + entry->y;
    summed_vector.position.z.v = vector->z + entry->z;
    result = find_greatest_cell_intersection_at(&summed_vector.position);
    if ((result << 0x10) == 0) {
        return 0;
    }
    first_fixed = entry->x;
    first_integer = first_fixed >> 0x10;
    if (first_fixed < 0) {
        first_fixed += 0xFFFF;
        first_integer = first_fixed >> 0x10;
    }
    return (s16) (result - first_integer);
}
