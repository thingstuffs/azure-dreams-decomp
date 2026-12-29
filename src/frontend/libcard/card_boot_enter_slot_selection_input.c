#include "common.h"
#include "shared/widget_views.h"

#include "modules/main_server_ship_interfaces.h"
#include "frontend/libcard.h"

/* Refresh the slot selection, recheck the card and install the slot selection input. */
void card_boot_enter_slot_selection_input(CardSlotMenuState *menu) {
    card_boot_refresh_five_slot_selection(menu);
    card_boot_recheck_selected_channel();
    (NODE_HEADER(menu))->update_callback = card_boot_handle_slot_selection_input;
}
