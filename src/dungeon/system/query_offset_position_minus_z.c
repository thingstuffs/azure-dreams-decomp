#include "common.h"
#include "town/map/surface_queries.h"
#include "dungeon/system.h"


/* Queries the combined position and subtracts the offset's integer Z component. */
s16 query_offset_position_minus_z(SurfaceQueryOffset *origin, s32 offset_table, s32 offset_index) {
    struct { SurfaceQueryPosition position; s32 work[2]; } position;
    s32 query_result;
    s32 offset_bytes;
    s32 offset_z;
    s32 offset_z_int;
    SurfaceQueryOffset *offset;

    offset_bytes = offset_index * 0x10;
    offset = offset_bytes + offset_table;
    position.position.x.v = origin->x + offset->x;
    position.position.y.v = origin->y + offset->y;
    position.position.z.v = origin->z + offset->z;
    query_result = find_highest_surface_within_range_at(&position.position);
    if ((s16) query_result == -0x7FFF) {
        return -0x7FFF;
    }
    offset_z = offset->z;
    offset_z_int = offset_z >> 0x10;
    if (offset_z < 0) {
        offset_z += 0xFFFF;
        offset_z_int = offset_z >> 0x10;
    }
    return query_result - offset_z_int;
}
