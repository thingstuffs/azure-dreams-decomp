#include "common.h"
#include "shared/object_node.h"
#include "frontend/card.h"
#include "frontend/card/service.h"
#include "frontend/card/save.h"
#include "frontend/card/save_operation.h"
#include "frontend/card/server_aliases.h"

/*
 * Acts on the delete prompt: a nonzero answer returns to the menu; 0 deletes the slot's save and updates the windows,
 * or shows the failure.
 */
void card_dev_handle_delete_answer(CardSaveOperationBody *menu) {
    s32 window_index;

    if (menu->dialog_answer != 0) {
        NODE_HEADER(menu)->update_callback = card_dev_handle_load_and_manage_input;
        return;
    }

    if (card_dev_run_slot_operation(menu->entry_index) != 0) {
        NODE_HEADER(menu)->update_callback = card_dev_handle_load_and_manage_input;
        for (window_index = 0; window_index < CARD_SLOT_COUNT; window_index++) {
            card_dev_refresh_slot_window_display(menu->windows[window_index]);
        }
    } else {
        menu->completion_callback = card_dev_handle_load_and_manage_input;
        card_dev_show_delete_failure_notice(NODE_HEADER(menu));
        NODE_HEADER(menu)->update_callback = card_dev_poll_status_and_dismiss_dialog;
    }

}
