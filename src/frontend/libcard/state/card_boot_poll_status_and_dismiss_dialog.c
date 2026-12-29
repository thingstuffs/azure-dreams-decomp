#include "shared/object_node.h"
#include "common.h"
#include "shared/widget_views.h"

#include "modules/main_server_ship_interfaces.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"
#include "frontend/libcard/state.h"
#include "main.h"


/* Restore the saved callback once the dialog is done; at card status no card or higher, close it and return to slot
 * selection. */
void card_boot_poll_status_and_dismiss_dialog(CardSlotMenuState *menu) {
    card_boot_restore_saved_selection_callback(menu);
    if (card_boot_debounce_card_status_events() >= CARD_STATUS_NO_CARD) {
        card_boot_close_message_dialog(0);
        NODE_HEADER(menu)->update_callback = card_boot_handle_slot_selection_input;
    }
}
