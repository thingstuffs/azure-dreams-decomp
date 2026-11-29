#include "common.h"
#include "town/map/surface_queries.h"
#include "town/map.h"
#include "town/player/position_upper_bound_g00540.h"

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

/* Query the summed position and subtract the selected offset's integer z component. */
s16 query_offset_position_minus_z(LocalVec *position, S_8008ECC0 *offsets, s32 offset_index)
{
    S_8008ECC0_Vec query_position;
    S_8008ECC0 *offset;
    s16 result;

    offset_index *= sizeof(S_8008ECC0);
    offset = (S_8008ECC0 *)(offset_index + (unsigned long)offsets);
    query_position.position.x.v = position->x + offset->x;
    query_position.position.y.v = position->y + offset->y;
    query_position.position.z.v = position->z + offset->z;
    result = find_highest_surface_within_range_at(&query_position.position);

    if (result == (s16)0x8001) {
        return (u16)0x8001;
    }
    return result - offset->z / 0x10000;
}
