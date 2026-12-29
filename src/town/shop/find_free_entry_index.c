#include "common.h"
#include "town/shop.h"
#include "shared/item_ids.h"

/* Return the first free four-byte entry index, or -1 if none is available. */
s32 find_free_entry_index(const DungeonItemEntry *item, s32 entry_count) {
    s32 entry_index = 0;

    if (entry_count > 0) {
        do {
            if (item[entry_index].kind == ITEM_KIND_NONE) {
                return entry_index;
            }
            entry_index++;
        } while (entry_index < entry_count);
    }
    return -1;
}
