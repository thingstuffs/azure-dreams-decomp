/* Marks and unmarks shop entries, and sums the prices of the marked ones. */

#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "town/shop/grid_menu.h"
#include "slus.h"
#include "town/system.h"
#include "shared/item_ids.h"



/* Toggles the selected mark on the chosen item entry, unless that entry is unavailable. */
void toggle_selected_entry_flag(GridMenuObject *grid) {
    DungeonItemEntry *entries = grid->entry_base;
    s32 index = grid->selected_index;
    u8 flags = entries[index].flags;
    if (!(flags & SHOP_ENTRY_UNAVAILABLE)) {
        entries[index].flags = flags ^ SHOP_ENTRY_SELECTED;
    }
}


/* Sum the prices of the selected entries, buy prices in mode 0 and sell prices otherwise, up to the first empty
 * entry. */
s32 sum_flagged_entry_prices(DungeonItemEntry *item, s32 mode) {
    s32 total;

    total = 0;
    if (item->kind != ITEM_KIND_NONE) {
        do {
            if (item->flags & SHOP_ENTRY_SELECTED) {
                if (mode == SHOP_PRICE_BUY) {
                    total += get_item_buy_money(item);
                } else {
                    total += get_item_sell_money(item);
                }
            }
            item++;
        } while (item->kind != ITEM_KIND_NONE);
    }
    return total;
}
