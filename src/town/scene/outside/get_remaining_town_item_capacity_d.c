#include "town/shop.h"
#include "common.h"

/* Returns 20 minus the value from count_town_items. */
s32 get_remaining_town_item_capacity_d(void) {
    return CARRIED_ITEM_COUNT - count_town_items();
}
