#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/item_ids.h"
#include "engine/message.h"
#include "engine/message/data.h"
#include "engine/script.h"
#include "slus.h"
#include "town/shop.h"
#include "town/shop/grid_menu.h"
#include "town/system.h"

/* Marks and unmarks shop entries, sums the prices of the marked ones and tells the script whether there is a total.
 *
 * Inferred to be one original file, not proven: the routines stand side by side on the disc, and those that others
 * call are called only from near by. */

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

/* Set script variable 14 to 1 if the selected items have a nonzero total price, otherwise 0. */
void set_status_from_flagged_total(GridMenuObject *grid) {
    if (sum_flagged_entry_prices(grid->entry_base, grid->price_mode) != 0) {
        runtime_script_state.script_data.variables[SHOP_RESULT_VARIABLE] = 1;
        return;
    }
    runtime_script_state.script_data.variables[SHOP_RESULT_VARIABLE] = 0;
}
