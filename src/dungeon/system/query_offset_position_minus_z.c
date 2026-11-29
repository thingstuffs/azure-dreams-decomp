#include "common.h"
#include "town/map/surface_queries.h"
#include "m2c_compat.h"
#include "dungeon/system.h"


typedef struct S_8008C420_0 {
    s32 unk_00;
    s32 unk_04;
    s32 unk_08;
} S_8008C420_0;   /* arg0 in query_offset_position_minus_z */

typedef struct S_8008C420_1 {
    s32 unk_00;
    s32 unk_04;
    s32 unk_08;
} S_8008C420_1;

/* Queries the combined position and subtracts the offset's integer Z component. */
s16 query_offset_position_minus_z(S_8008C420_0 *origin, s32 offset_table, s32 offset_index) {
    struct { SurfaceQueryPosition position; s32 work[2]; } position;
    s32 query_result;
    s32 offset_bytes;
    s32 offset_z;
    s32 offset_z_int;
    S_8008C420_1 *offset;

    offset_bytes = offset_index * 0x10;
    offset = offset_bytes + offset_table;
    position.position.x.v = origin->unk_00 + offset->unk_00;
    position.position.y.v = origin->unk_04 + offset->unk_04;
    position.position.z.v = origin->unk_08 + offset->unk_08;
    query_result = find_highest_surface_within_range_at(&position.position);
    if ((s16) query_result == -0x7FFF) {
        return -0x7FFF;
    }
    offset_z = offset->unk_08;
    offset_z_int = offset_z >> 0x10;
    if (offset_z < 0) {
        offset_z += 0xFFFF;
        offset_z_int = offset_z >> 0x10;
    }
    return query_result - offset_z_int;
}
