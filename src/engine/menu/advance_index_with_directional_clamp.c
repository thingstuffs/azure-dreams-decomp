#include "common.h"
#include "engine/menu.h"
#include "slus.h"

/* Advance an index by delta and correct a single wrap in either direction. */
int advance_index_with_single_wrap(int index, int delta, int limit) {
    index += delta;
    if (delta > 0) {
        if (index < limit) {
        } else {
            index -= limit;
        }
    } else {
        index = (index >= 0) ? index : (limit + index);
    }
    return index;
}

/* Moves an index by a step, clamps in the step direction, and returns zero for an empty range. */
s32 advance_index_with_directional_clamp(s32 index, s32 step, s32 count)
{
    s32 result;
    s32 clamped_index;

    result = index;
    if (count != 0) {
        result += step;
        if (step >= 0) {
            index = result;
            count -= 1;
            if (index >= count) {
                index = count;
            }
            result = index;
        } else {
            clamped_index = result;
            if (result < 0) {
                clamped_index = 0;
            }
            result = clamped_index;
        }
    } else {
        result = 0;
    }

    return result;
}
