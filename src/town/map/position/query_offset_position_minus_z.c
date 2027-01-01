#include "common.h"
#include "town/map/surface_queries.h"
#include "town/map.h"
#include "town/player/position/jump_ceiling_probes_and_clamp.h"

/* Query the offset position. Return -0x7FFF on a miss, otherwise subtract the offset's Z in whole units. */
s16 query_offset_position_minus_z(LocalVec *position, TownProbeSample *offsets, s32 offset_index) {
    SurfaceQueryScratch query_position;
    s16 result;

    query_position.position.x.v = position->x + offsets[offset_index].x;
    query_position.position.y.v = position->y + offsets[offset_index].y;
    query_position.position.z.v = position->z + offsets[offset_index].z;
    result = find_lowest_surface_within_range_at(&query_position.position);

    if (result == (s16)0x8001) {
        return 0x8001;
    }
    return result - offsets[offset_index].z / 0x10000;
}
