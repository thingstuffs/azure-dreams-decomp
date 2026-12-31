#include "town/shop/item_menu/item_menu_object_lifecycle.h"
#include "common.h"
#include "town/shop.h"
#include "town/shop/item_lookup.h"

/* Returns 20 minus the value reported by count_town_items_at_fixed_table_b. */
s32 get_remaining_slot_capacity(void) {
    return CARRIED_ITEM_COUNT - count_town_items_at_fixed_table_b();
}
