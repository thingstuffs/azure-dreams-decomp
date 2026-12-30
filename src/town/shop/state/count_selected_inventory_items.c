#include "shared/item_ids.h"
#include "common.h"
#include "town/shop/state.h"

#include "shared/dungeon_item_entries.h"

/* Counts the list's entries selected in the shop, leaving out buildings and furniture. */
s32 count_selected_inventory_items(DungeonItemEntry *entries) {
    s32 count;
    DungeonItemEntry *entry;
    u8 item_kind;

    item_kind = entries->kind;
    count = 0;
    if (item_kind != 0) {
        entry = entries;
        do {
            if ((entry->flags & SHOP_ENTRY_SELECTED) &&
                (item_kind < ITEM_KIND_BUILDING || item_kind > ITEM_KIND_FURNITURE)) {
                count += 1;
            }
            entry++;
            item_kind = entry->kind;
        } while (item_kind != 0);
    }
    return count;
}
