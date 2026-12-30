/* Paged selection refresh. */
#include "town/shop/shop_grid_selection_and_paging.h"
#include "town/shop.h"
#include "shared/item_ids.h"

/* Counts four-byte entries until an entry's second byte is zero. */
s32 count_leading_typed_records(DungeonItemEntry *entries) {
    s32 count;
    DungeonItemEntry *entry;

    entry = entries;
    count = 0;
    if (entry->kind != ITEM_KIND_NONE) {
        do {
            entry++;
            count += 1;
        } while (entry->kind != ITEM_KIND_NONE);
    }
    return count;
}

/* Refresh the entry count, clamp the selection, and update five-entry page indices. */
void refresh_paged_selection_state(GridMenuObject *grid) {
    if (grid != NULL) {
        if ((grid->entry_count = count_leading_typed_records(grid->entry_base)) != 0) {
            grid->last_page = (grid->entry_count - 1) / 5;
            if (grid->selected_index >= grid->entry_count) {
                grid->selected_index = grid->entry_count - 1;
            }
        } else {
            grid->selected_index = 0;
            grid->last_page = 0;
        }
        grid->page = grid->selected_index / 5;
    }
}
