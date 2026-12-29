#include "common.h"
#include "town/scene.h"
#include "town/shop.h"

/* Returns 20 minus the result of count_town_items. */
s32 get_remaining_town_item_capacity(void) { return CARRIED_ITEM_COUNT - count_town_items(); }
