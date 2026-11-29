#include "common.h"
#include "town/map/surface_queries.h"
#include "m2c_compat.h"
#include "dungeon/system.h"


typedef struct S_8008C610_0 {
    s32 unk_00;
    s32 unk_04;
    s32 unk_08;
} S_8008C610_0;   /* arg0 in evaluate_summed_position_minus_y_offset */

typedef struct S_8008C610_1 {
    s32 unk_00;
    s32 unk_04;
    s32 unk_08;
} S_8008C610_1;

/* Evaluates the summed position and subtracts the offset's integer Y component. */
s16 evaluate_summed_position_minus_y_offset(S_8008C610_0 *base_pos, s32 offsets_addr, s32 offset_index) {
    struct { SurfaceQueryPosition position; s32 work[2]; } position;
    s32 sample_result;
    s32 offset_bytes;
    s32 offset_y;
    s32 whole_y;
    S_8008C610_1 *offset;

    offset_bytes = offset_index * 0x10;
    offset = offset_bytes + offsets_addr;
    position.position.x.v = base_pos->unk_00 + offset->unk_00;
    position.position.y.v = base_pos->unk_04 + offset->unk_04;
    position.position.z.v = base_pos->unk_08 + offset->unk_08;
    sample_result = find_lowest_surface_height_at(&position.position);
    if ((s16) sample_result == 0x7FFF) {
        return 0x7FFF;
    }
    offset_y = offset->unk_04;
    whole_y = offset_y >> 0x10;
    if (offset_y < 0) {
        offset_y += 0xFFFF;
        whole_y = offset_y >> 0x10;
    }
    return sample_result - whole_y;
}
