#include "shared/object_node.h"
#include "shared/audio_commands.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"

#include "slus.h"
#include "town/shop.h"
#include "town/shop/object.h"
#include "town/system.h"
#include "town/shop/twin_shop_input_g00597.h"
#include "shared/item_ids.h"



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
