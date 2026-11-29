#include "common.h"
#include "town/map/surface_queries.h"
#include "dungeon/system.h"




typedef struct S_8008C570_0 {
    s32 unk_00;
    s32 unk_04;
    s32 unk_08;
} S_8008C570_0;   /* arg0 in query_offset_position_minus_x */

typedef struct S_8008C570_1 {
    s32 unk_00;
    s32 unk_04;
    s32 unk_08;
} S_8008C570_1;

/* Evaluates the summed vector and subtracts the entry's integer first component on success. */
s32 query_offset_position_minus_x(S_8008C570_0 *vector, s32 entry_base, s32 entry_index) {
    struct { SurfaceQueryPosition position; s32 work[2]; } summed_vector;
    s32 entry_offset;
    s32 result;
    s32 first_fixed;
    s32 first_integer;
    S_8008C570_1 *entry;

    entry_offset = entry_index * 0x10;
    entry = entry_offset + entry_base;
    summed_vector.position.x.v = vector->unk_00 + entry->unk_00;
    summed_vector.position.y.v = vector->unk_04 + entry->unk_04;
    summed_vector.position.z.v = vector->unk_08 + entry->unk_08;
    result = find_greatest_cell_intersection_at(&summed_vector.position);
    if ((result << 0x10) == 0) {
        return 0;
    }
    first_fixed = entry->unk_00;
    first_integer = first_fixed >> 0x10;
    if (first_fixed < 0) {
        first_fixed += 0xFFFF;
        first_integer = first_fixed >> 0x10;
    }
    return (s16) (result - first_integer);
}
