/* Paged selection refresh. */
#include "town/shop/paged_selection_refresh_g00598.h"
#include "town/shop.h"

/* Counts four-byte entries until an entry's second byte is zero. */
s32 count_leading_typed_records(DungeonItemEntry *entries) {
    s32 count;
    DungeonItemEntry *entry;

    entry = entries;
    count = 0;
    if (entry->kind != 0) {
        do {
            entry++;
            count += 1;
        } while (entry->kind != 0);
    }
    return count;
}

/* Refresh the entry count, clamp the selection, and update five-entry page indices. */
void refresh_paged_selection_state(GridMenuObject *grid) {
    if (grid != 0) {
        if ((grid->entry_count = count_leading_typed_records(grid->entry_base)) != 0) {
            grid->last_page = (grid->entry_count - 1) / 5;
            if (grid->selected_index >= grid->entry_count) {
                grid->selected_index = grid->entry_count - 1;
            }
        } else {
            grid->selected_index = 0;
            grid->last_page = 0;
        }
        grid->selected_row = grid->selected_index / 5;
    }
}
