#include "common.h"
#include "dungeon/item/position.h"
#include "sdk/libgte.h"

/* Returns ratan2 of the Y and X differences between the two planar positions. */
s32 calculate_planar_heading(s16 start_x, s16 start_y, s16 end_x, s16 end_y) {
    s16 heading = ratan2(end_y - start_y, end_x - start_x);

    return heading;
}
