#include "common.h"
#include "frontend/card/menu.h"
#include "frontend/card/service.h"
#include "main/data.h"
#include "frontend/card.h"
#include "shared/object_node.h"
#include "frontend/libcard/state.h"


/* Formats the selected card, trying up to seven times while it fails, then shows the success, no card or format
 * failure notice. */
void card_boot_format_card_and_show_result(CardChooserBody *chooser) {
    s32 retry_status;
    s32 status;
    s32 retries;
    ObjectNodeHeader *context;

    retries = 0;
    retry_status = CARD_STATUS_FAILED;
    do {
        status = card_dev_format_card_and_wait(chooser->selected_channel);
        if (status != retry_status) {
            break;
        }
    } while (retries++ < 6);

    chooser->wait_notice_state = 0;
    card_dev_recheck_selected_channel();
    if (status == CARD_STATUS_READY) {
        context = NODE_HEADER(chooser);
        chooser->resume_input = card_boot_handle_menu_selection_input;
        card_dev_show_format_success_notice(context);
        context->update_callback = card_boot_poll_status_and_dismiss_dialog;
    } else if (status == CARD_STATUS_NO_CARD) {
        context = NODE_HEADER(chooser);
        chooser->resume_input = card_boot_handle_menu_selection_input;
        card_dev_show_no_memory_card_notice(context);
        context->update_callback = card_sme_resume_input_when_task_done;
    } else {
        context = NODE_HEADER(chooser);
        chooser->resume_input = card_boot_handle_menu_selection_input;
        card_dev_show_format_failure_notice(context);
        context->update_callback = card_boot_poll_status_and_dismiss_dialog;
    }
}
