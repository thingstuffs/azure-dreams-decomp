#include "common.h"
#include "town/map/surface_queries.h"
#include "dungeon/system.h"


/* Evaluates the summed position and subtracts the offset's integer Y component. */
s16 evaluate_summed_position_minus_y_offset(SurfaceQueryOffset *base_pos, s32 offsets_addr, s32 offset_index) {
    struct { SurfaceQueryPosition position; s32 work[2]; } position;
    s32 sample_result;
    s32 offset_bytes;
    s32 offset_y;
    s32 whole_y;
    SurfaceQueryOffset *offset;

    offset_bytes = offset_index * 0x10;
    offset = offset_bytes + offsets_addr;
    position.position.x.v = base_pos->x + offset->x;
    position.position.y.v = base_pos->y + offset->y;
    position.position.z.v = base_pos->z + offset->z;
    sample_result = find_lowest_surface_height_at(&position.position);
    if ((s16) sample_result == 0x7FFF) {
        return 0x7FFF;
    }
    offset_y = offset->y;
    whole_y = offset_y >> 0x10;
    if (offset_y < 0) {
        offset_y += 0xFFFF;
        whole_y = offset_y >> 0x10;
    }
    return sample_result - whole_y;
}
