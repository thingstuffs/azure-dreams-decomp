#include "shared/item_ids.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "town/shop.h"
#include "town/shop/state.h"

/* Checks whether the entry bypasses the limit or its combined value is below 20. */
s32 check_entry_limit_or_combined_value(GridMenuObject *grid) {
    s32 total;

    if (grid->price_mode == 0) {
        if (grid->entry_base[grid->selected_index].kind >= ITEM_KIND_BUILDING &&
            grid->entry_base[grid->selected_index].kind <= ITEM_KIND_FURNITURE) {
            return 1;
        }
        total = count_town_items_at_fixed_table();
        total += count_equipped_entries(grid->entry_base);
        return total < 20;
    }
    return 1;
}
