#include "common.h"
#include "town/shop.h"
#include "town/shop/group_index.h"


/* Convert the stored value to a zero-based group of ten, preserving zero. */
void get_zero_based_group_index(TownGroupIndex *group) {
    s32 stored_value = group->value;

    if (stored_value != 0) {
        group->index = (stored_value - 1) / 10;
        return;
    }
    group->index = 0;
}
