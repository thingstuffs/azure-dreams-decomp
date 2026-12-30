#include "common.h"
#include "town/player/position/jump_ceiling_probes_and_clamp.h"

/* Returns the maximum evaluated value across count entries, starting at -0x7FFF. */
s16 find_greatest_surface_z_over_probes(LocalVec *position, TownProbeSample *offsets, s32 count) {
    s16 sample_z;
    s16 max_value;
    s32 index;

    max_value = -0x7FFF;
    index = 0;
    if (count > 0) {
        do {
            sample_z = query_offset_position_minus_z(position, offsets, index);
            if ((sample_z << 0x10) > (max_value << 0x10)) {
                max_value = sample_z;
            }
            index += 1;
        } while (index < count);
    }
    return max_value;
}
