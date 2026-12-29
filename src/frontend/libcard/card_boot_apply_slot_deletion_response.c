#include "common.h"
#include "shared/object_node.h"

#include "modules/main_server_ship_interfaces.h"
#include "frontend/card.h"
#include "frontend/libcard.h"

/* On a zero answer deletes the selected save and refreshes the five slot windows, or shows the delete failure notice;
 * else returns to slot selection. */
void card_boot_apply_slot_deletion_response(CardSlotMenuState *menu) {
    s32 entry_index;

    if (menu->dialog_response != 0) {
        NODE_HEADER(menu)->update_callback = card_boot_handle_slot_selection_input;
        return;
    }

    if (card_boot_erase_slot_file(menu->selected_slot) != 0) {
        NODE_HEADER(menu)->update_callback = card_boot_handle_slot_selection_input;
        for (entry_index = 0; entry_index < CARD_SLOT_COUNT; entry_index++) {
            card_boot_refresh_slot_window(menu->slots[entry_index]);
        }
    } else {
        menu->saved_callback = card_boot_handle_slot_selection_input;
        card_boot_show_delete_failure_notice(NODE_HEADER(menu));
        NODE_HEADER(menu)->update_callback = card_boot_restore_saved_selection_callback;
    }

    card_boot_recheck_selected_channel();
    menu->progress_dialog_active = 0;
}
