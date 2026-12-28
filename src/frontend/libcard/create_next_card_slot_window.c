#include "common.h"

#include "modules/main_server_ship_interfaces.h"
#include "frontend/libcard/message.h"
#include "frontend/libcard/resource.h"
#include "frontend/libcard.h"
#include "shared/object_node.h"
#include "main.h"


/* Processes the current slot and selects callbacks when unavailable or all five are done. */
void create_next_card_slot_window(CardSlotMenuState *menu) {
    s32 slot;

    slot = menu->window_index;
    if (slot < 5) {
        if (card_boot_load_slot_metadata(slot) != 0) {
            menu->slots[slot] = card_boot_create_slot_window(NODE_HEADER(menu), slot);
            menu->window_index++;
        } else {
            menu->saved_callback = card_boot_return_from_slot_menu;
            card_boot_show_load_failure_notice(NODE_HEADER(menu));
            NODE_HEADER(menu)->update_callback = card_boot_restore_saved_selection_callback;
        }
    }
    if (slot == 5) {
        NODE_HEADER(menu)->update_callback = card_boot_enter_slot_selection_input;
    }
}
