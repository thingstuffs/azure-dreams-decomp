#include "common.h"
#include "town/player/position_upper_bound_g00540.h"

/* Returns the maximum evaluated value across count entries, starting at -0x7FFF. */
s16 find_greatest_surface_z_over_probes(LocalVec *position, TownProbeSample *offsets, s32 count) {
    s16 value;
    s16 max_value;
    s32 index;

    max_value = -0x7FFF;
    index = 0;
    if (count > 0) {
        do {
            value = query_offset_position_minus_z(position, offsets, index);
            if ((value << 0x10) > (max_value << 0x10)) {
                max_value = value;
            }
            index += 1;
        } while (index < count);
    }
    return max_value;
}
