#include "common.h"
#include "town/shop.h"

/* Return the first free four-byte entry index, or -1 if none is available. */
s32 find_free_entry_index(const DungeonItemEntry *entry, s32 entry_count) {
    s32 entry_index = 0;

    if (entry_count > 0) {
        do {
            if (entry->kind == 0) {
                return entry_index;
            }
            entry_index++;
            entry++;
        } while (entry_index < entry_count);
    }
    return -1;
}
