#include "common.h"
#include "town/shop.h"
#include "town/shop/group_index.h"


/* Convert the stored value to a zero-based group of ten, preserving zero. */
void set_group_last_page_index(TownGroupIndex *group) {
    s32 stored_value = group->entry_count;

    if (stored_value != 0) {
        group->last_page = (stored_value - 1) / 10;
        return;
    }
    group->last_page = 0;
}
