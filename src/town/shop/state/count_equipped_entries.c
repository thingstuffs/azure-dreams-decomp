#include "shared/item_ids.h"
#include "common.h"
#include "town/shop/state.h"

#include "shared/dungeon_item_entries.h"

/* Counts the list's entries selected in the shop, leaving out buildings and furniture. */
s32 count_selected_inventory_items(DungeonItemEntry *entries) {
    s32 count;
    DungeonItemEntry *entry;
    u8 entry_id;

    entry_id = entries->kind;
    count = 0;
    if (entry_id != 0) {
        entry = entries;
        do {
            if ((entry->flags & SHOP_ENTRY_SELECTED) && (entry_id < ITEM_KIND_BUILDING || entry_id > ITEM_KIND_FURNITURE)) {
                count += 1;
            }
            entry++;
            entry_id = entry->kind;
        } while (entry_id != 0);
    }
    return count;
}
