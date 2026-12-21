#include "town/player/position_upper_bound_g00540.h"
#include "common.h"
#include "town/map/surface_queries.h"
#include "dungeon/system.h"


/* Queries the combined position and subtracts the offset's integer Z component. */
s16 query_offset_position_minus_z(LocalVec *position, TownProbeSample *offsets, s32 offset_index)
{
    SurfaceQueryScratch query_position;
    TownProbeSample *offset;
    s16 result;

    offset = offsets - (-offset_index);
    query_position.position.x.v = position->x + offset->x;
    query_position.position.y.v = position->y + offset->y;
    query_position.position.z.v = position->z + offset->z;
    result = find_highest_surface_within_range_at(&query_position.position);

    if (result == (s16)0x8001) {
        return (u16)0x8001;
    }
    return result - offset->z / 0x10000;
}
