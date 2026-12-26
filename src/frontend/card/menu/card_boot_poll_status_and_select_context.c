#include "common.h"
#include "frontend/card/menu.h"
#include "frontend/card/service.h"
#include "main/data.h"
#include "frontend/card.h"
#include "shared/object_node.h"
#include "frontend/libcard/state.h"


/* Polls the status and selects the corresponding context update and data. */
void card_boot_poll_status_and_select_context(CardChooserBody *chooser) {
    s32 retry_status;
    s32 status;
    s32 retries;
    ObjectNodeHeader *context;

    retries = 0;
    retry_status = CARD_STATUS_FAILED;
    do {
        status = card_dev_run_selected_operation(chooser->selected_channel);
        if (status != retry_status) {
            break;
        }
    } while (retries++ < 6);

    chooser->wait_notice_state = 0;
    reset_card_selection_state();
    if (status == CARD_STATUS_READY) {
        context = NODE_HEADER(chooser);
        chooser->resume_input = card_boot_handle_menu_selection_input;
        card_dev_show_format_success_notice(context);
        context->update_callback = card_boot_poll_status_and_dismiss_dialog;
    } else if (status == CARD_STATUS_NO_CARD) {
        context = NODE_HEADER(chooser);
        chooser->resume_input = card_boot_handle_menu_selection_input;
        card_dev_show_no_memory_card_notice(context);
        context->update_callback = card_sme_commit_pending_value;
    } else {
        context = NODE_HEADER(chooser);
        chooser->resume_input = card_boot_handle_menu_selection_input;
        card_dev_show_format_failure_notice(context);
        context->update_callback = card_boot_poll_status_and_dismiss_dialog;
    }
}
