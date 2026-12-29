#include "common.h"

#include "modules/main_server_ship_interfaces.h"
#include "frontend/libcard/message.h"
#include "frontend/libcard/resource.h"
#include "frontend/libcard.h"
#include "shared/object_node.h"
#include "main.h"


/* Build one slot window per call. On a header read failure, show the load failure notice before returning to the
 * chooser. After five windows, enable slot input. */
void create_next_card_slot_window(CardSlotMenuState *menu) {
    s32 slot;

    slot = menu->window_index;
    if (slot < CARD_SLOT_COUNT) {
        if (card_boot_load_slot_metadata(slot) != 0) {
            menu->slots[slot] = card_boot_create_slot_window(NODE_HEADER(menu), slot);
            menu->window_index++;
        } else {
            menu->saved_callback = card_boot_return_from_slot_menu;
            card_boot_show_load_failure_notice(NODE_HEADER(menu));
            NODE_HEADER(menu)->update_callback = card_boot_restore_saved_selection_callback;
        }
    }
    if (slot == CARD_SLOT_COUNT) {
        NODE_HEADER(menu)->update_callback = card_boot_enter_slot_selection_input;
    }
}
