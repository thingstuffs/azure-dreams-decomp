/* Toggle shop entry flags and sum the values of selected entries. */

#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "town/shop/grid_menu.h"
#include "slus.h"
#include "town/system.h"



/* Toggle the selected entry flag 0x20 when flag 0x80 is clear. */

/* Toggles bit 0x20 in the selected four-byte entry unless its byte-3 flags include 0x80. */
void toggle_selected_entry_flag(GridMenuObject *grid) {
    DungeonItemEntry *entries = grid->entry_base;
    s32 index = grid->selected_index;
    u8 flags = entries[index].flags;
    if (!(flags & SHOP_ENTRY_UNAVAILABLE)) {
        entries[index].flags = flags ^ SHOP_ENTRY_SELECTED;
    }
}


/* Sum results for flagged entries using the selected mode. */
s32 sum_flagged_entry_prices(DungeonItemEntry *item, s32 mode) {
    s32 total;

    total = 0;
    if (item->kind != 0) {
        do {
            if (item->flags & SHOP_ENTRY_SELECTED) {
                if (mode == 0) {
                    total += get_item_buy_money(item);
                } else {
                    total += get_item_sell_money(item);
                }
            }
            item++;
        } while (item->kind != 0);
    }
    return total;
}
