#include "shared/item_ids.h"
#include "common.h"
#include "town/shop/state.h"

#include "shared/dungeon_item_entries.h"

/* Count entries with flag 0x20, excluding IDs 0x17 and 0x18. */
s32 count_equipped_entries(DungeonItemEntry *entries) {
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
