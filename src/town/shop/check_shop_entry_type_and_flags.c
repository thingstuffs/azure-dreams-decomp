#include "common.h"
#include "town/shop.h"
#include "shared/item_ids.h"

/* Return whether a shop row shows a price: 0 for the pay button and for a meal with flag 8 set, else 1. */
s32 check_shop_entry_type_and_flags(DungeonItemEntry *item) {
    u8 value;

    value = item->kind;
    if (value == ITEM_KIND_SHOP_BUTTON) {
        return 0;
    }
    if (value == 0x19) {
        if (item->flags & 8) {
            return 0;
        }
    }
    return 1;
}
