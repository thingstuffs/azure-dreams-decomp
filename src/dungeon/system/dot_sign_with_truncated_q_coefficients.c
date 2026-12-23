#include "common.h"
#include "dungeon/system.h"

// Returns the sign of a weighted sum of the selected entry's first two components divided by 4096.
#include "sdk/libgte.h"
s32 sign_of_q12_dot_product(VECTOR *entries, s32 entry_index, s16 *weights) {
    s32 weighted_sum;

    weighted_sum = (weights[0] * (entries[entry_index].vx / 4096)) +
                   (weights[1] * (entries[entry_index].vy / 4096));
    if (weighted_sum == 0) {
        return 0;
    }
    if (weighted_sum < 0) {
        return -1;
    }
    return 1;
}
