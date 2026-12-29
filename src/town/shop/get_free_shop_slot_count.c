#include "town/shop.h"
#include "common.h"

/* Returns 20 minus the value from count_town_items. */
s32 count_free_item_slots(void) {
    return CARRIED_ITEM_COUNT - count_town_items();
}
