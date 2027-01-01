#include "shared/object_node.h"
#include "common.h"
#include "shared/game_work.h"

#include "frontend/libcard/save_slot_files.h"
#include "frontend/libcard.h"
#include "frontend/libcard/state.h"
#include "main/data.h"
#include "main.h"
#include "shared/pad_state.h"

/* Waits for the card status: Circle switches card and returns to chooser input, a status goes to its handler, a
 * running load shows the wait notice once. */
void card_boot_poll_card_chooser_status(CardChooserBody *chooser) {
    s32 callback_index;
    void (*callback)(CardChooserBody *);

    if ((g_game_work.controller.held != 0) && (g_game_work.controller.pressed & PAD_CIRCLE)) {
        card_boot_toggle_channel();
        chooser->wait_notice_state = CARD_WAIT_RELEASE;
        (NODE_HEADER(chooser))->update_callback = card_boot_update_card_chooser_input;
        return;
    }

    callback_index = card_boot_debounce_card_status_events();
    noop_card_input_hook();
    if (callback_index != CARD_STATUS_PENDING) {
        chooser->wait_notice_state = CARD_WAIT_RELEASE;
        chooser->slot_status = callback_index;
        callback = card_chooser_status_callbacks[callback_index];
        chooser->status_callback_index = callback_index;
        (NODE_HEADER(chooser))->update_callback = callback;
        return;
    }

    if ((card_boot_get_operation_state() == CARD_OPERATION_LOAD) &&
        (chooser->wait_notice_state == CARD_WAIT_RELEASE)) {
        card_boot_show_please_wait_notice(NODE_HEADER(chooser), &chooser->wait_notice_state);
        chooser->wait_notice_state = CARD_WAIT_HOLD;
    }
}
