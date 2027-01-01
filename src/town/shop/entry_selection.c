#include "common.h"
#include "shared/audio_commands.h"
#include "shared/dungeon_item_entries.h"
#include "shared/game_state.h"
#include "shared/item_ids.h"
#include "shared/object_node.h"
#include "engine/message.h"
#include "engine/message/data.h"
#include "engine/script.h"
#include "slus.h"
#include "town/shop.h"
#include "town/shop/grid_menu.h"
#include "town/shop/object.h"
#include "town/shop/state.h"
#include "town/shop/twin_shop_input.h"
#include "town/system.h"

/* Marks shop entries, sums their prices, checks the carrying limit and confirms the selection.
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
s32 sum_selected_shop_item_prices(DungeonItemEntry *item, s32 mode) {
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
    if (sum_selected_shop_item_prices(grid->entry_base, grid->price_mode) != 0) {
        runtime_script_state.script_data.variables[SHOP_RESULT_VARIABLE] = 1;
        return;
    }
    runtime_script_state.script_data.variables[SHOP_RESULT_VARIABLE] = 0;
}

/* Counts the list's entries selected in the shop, leaving out buildings and furniture. */
s32 count_selected_inventory_items(DungeonItemEntry *entries) {
    s32 count;
    DungeonItemEntry *entry;
    u8 item_kind;

    item_kind = entries->kind;
    count = 0;
    if (item_kind != ITEM_KIND_NONE) {
        entry = entries;
        do {
            if ((entry->flags & SHOP_ENTRY_SELECTED) &&
                (item_kind < ITEM_KIND_BUILDING || item_kind > ITEM_KIND_FURNITURE)) {
                count += 1;
            }
            entry++;
            item_kind = entry->kind;
        } while (item_kind != ITEM_KIND_NONE);
    }
    return count;
}

/* Count nonzero words in the fixed table until its zero terminator. */
s32 count_town_items_at_fixed_table(void) {
    DungeonItemEntry **entry;
    s32 count;

    entry = GAME_STATE->item_list;
    count = 0;
    if (entry[0] != NULL) {
        do {
            entry++;
            count++;
        } while (entry[0] != NULL);
    }
    return count;
}

/* Returns whether the item may be selected: in price mode 0, carried plus selected items must be under 20; buildings
 * and furniture are exempt. */
s32 has_room_for_shop_item(GridMenuObject *grid) {
    s32 total;

    if (grid->price_mode == SHOP_PRICE_BUY) {
        if (grid->entry_base[grid->selected_index].kind >= ITEM_KIND_BUILDING &&
            grid->entry_base[grid->selected_index].kind <= ITEM_KIND_FURNITURE) {
            return 1;
        }
        total = count_town_items_at_fixed_table();
        total += count_selected_inventory_items(grid->entry_base);
        return total < CARRIED_ITEM_COUNT;
    }
    return 1;
}

/* Shop confirm: toggles an item if the limits allow, refuses a locked or over limit one, and on the pay button closes
 * the shop. */
void confirm_selected_entry(GridMenuObject *grid) {

    if (grid->entry_base[grid->selected_index].kind != ITEM_KIND_SHOP_BUTTON) {
        if (!(grid->entry_base[grid->selected_index].flags & SHOP_ENTRY_UNAVAILABLE)) {
            if (has_room_for_shop_item(grid) != 0) {
                SD_Call(AUDIO_MENU_CONFIRM);
                toggle_selected_entry_flag(grid);
                apply_shop_object_slot_colors(grid->window_node);
                return;
            }
            SD_Call(AUDIO_REFUSED);
            submit_script_with_registered_context(shop_confirm_limit_reject_script);
            return;
        }
        SD_Call(AUDIO_REFUSED);
        if (grid->price_mode == SHOP_PRICE_SELL) {
            submit_script_with_registered_context(shop_confirm_locked_item_script);
            return;
        }
    } else {
        close_twin_shop(NODE_HEADER(grid));
        set_status_from_flagged_total(grid);
    }
}
