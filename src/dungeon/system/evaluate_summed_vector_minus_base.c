#include "common.h"
#include "town/map/surface_queries.h"
#include "records/Rec_func_8008ACDC_arg0.h"
#include "dungeon/system.h"



/* Evaluates the summed vectors and subtracts the entry's first fixed-point component. */
s16 evaluate_summed_vector_minus_base(Rec_func_8008ACDC_arg0 *base_vector, s32 entries, s32 entry_index) {
    struct { SurfaceQueryPosition position; s32 work[2]; } vector_sum;
    s32 result;
    s32 entry_offset;
    s32 component;
    s32 integer_component;
    SurfaceQueryOffset *entry;

    entry_offset = entry_index * 0x10;
    entry = entry_offset + entries;
    vector_sum.position.x.v = base_vector->unk_00 + entry->x;
    vector_sum.position.y.v = base_vector->unk_04 + entry->y;
    vector_sum.position.z.v = base_vector->unk_08 + entry->z;
    result = find_smallest_surface_x_at(&vector_sum.position);
    if ((s16) result == 0x7FFF) {
        return 0x7FFF;
    }
    component = entry->x;
    integer_component = component >> 0x10;
    if (component < 0) {
        component += 0xFFFF;
        integer_component = component >> 0x10;
    }
    return result - integer_component;
}
