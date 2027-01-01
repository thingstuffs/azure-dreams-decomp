#include "shared/pad_state.h"
#include "shared/object_node.h"
#include "common.h"
#include "frontend/card/menu.h"
#include "frontend/card/service.h"
#include "main/data.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"

/* Waits for the card status: Cross switches card and returns to menu input, a status goes to its handler, a running
 * load shows the wait notice once. */
void card_boot_poll_card_status_and_dispatch(CardChooserBody *chooser) {
    s32 state_index;
    void (*next_callback)(CardChooserBody *);

    if ((boot_pad_state.held != 0) && ((boot_pad_state.pressed & PAD_CROSS) != 0)) {
        toggle_card_selection_state();
        chooser->wait_notice_state = CARD_WAIT_RELEASE;
        NODE_HEADER(chooser)->update_callback = card_boot_handle_menu_selection_input;
        return;
    }

    state_index = card_devkit_poll_and_debounce_slot_state();
    card_server_card_diagnostic_printf(dev_card_index_and_status_format, chooser->selected_channel,
                                       dev_card_slot_status_names[state_index]);
    card_dev_print_status();
    if (state_index != CARD_STATUS_PENDING) {
        chooser->wait_notice_state = CARD_WAIT_RELEASE;
        chooser->slot_status = state_index;
        next_callback = card_dev_chooser_status_callbacks[state_index];
        chooser->status_callback_index = state_index;
        NODE_HEADER(chooser)->update_callback = next_callback;
        return;
    }
    if ((card_dev_get_op_state() == CARD_OPERATION_LOAD) &&
        (chooser->wait_notice_state == CARD_WAIT_RELEASE)) {
        card_dev_show_please_wait_notice(NODE_HEADER(chooser), &chooser->wait_notice_state);
        chooser->wait_notice_state = CARD_WAIT_HOLD;
    }
}
