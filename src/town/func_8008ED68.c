/* Recovered retail twin. */
#include "common.h"
#include "town/map/surface_queries.h"
#include "town/map.h"

typedef struct {
    s32 x;
    s32 y;
    s32 z;
    s32 pad;
} S_8008ECC0;

typedef struct {
    SurfaceQueryPosition position;
    s32 pad[3];
} S_8008ECC0_Vec;

/* Queries a surface X bound at an indexed offset, subtracting that offset's X unless the result is 0x7FFF. */
s16 evaluate_summed_vector_minus_base(S_8008ECC0 *position, S_8008ECC0 *offsets, s32 offset_index)
{
    S_8008ECC0_Vec query_position;
    S_8008ECC0 *offset;
    s16 result;

    offset_index *= sizeof(S_8008ECC0);
    offset = (S_8008ECC0 *)(offset_index + (unsigned long)offsets);
    query_position.position.x.v = position->x + offset->x;
    query_position.position.y.v = position->y + offset->y;
    query_position.position.z.v = position->z + offset->z;
    result = find_smallest_surface_x_at(&query_position.position);

    if (result == (s16)0x7FFF) {
        return (u16)0x7FFF;
    }
    return result - offset->x / 0x10000;
}
