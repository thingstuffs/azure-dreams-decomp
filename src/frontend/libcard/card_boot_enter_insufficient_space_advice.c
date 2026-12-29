#include "common.h"
#include "frontend/libcard/save_menu.h"
#include "frontend/libcard/message.h"

#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"
#include "main/data.h"
#include "frontend/libcard/state.h"

/* Show the no-space overwrite notice and arrange to return to the slot menu input after it. */
void card_boot_enter_insufficient_space_advice(CardSaveMenuBody *menu) {
    menu->saved_callback = card_boot_update_save_slot_menu_input;
    card_boot_show_no_space_overwrite_notice(NODE_HEADER(menu));
    NODE_HEADER(menu)->update_callback = card_boot_poll_status_and_dismiss_dialog;
}
