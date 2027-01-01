#include "common.h"
#include "frontend/libcard/format_operation.h"
#include "frontend/libcard/state.h"

#include "frontend/libcard/save_slot_files.h"
#include "frontend/libcard.h"
#include "main/data.h"
#include "frontend/card.h"

/* Formats the selected card, trying up to seven times while it fails, then shows the success, no card or format
 * failure notice. */
void card_boot_format_card_with_retry(CardFormatOperationBody *operation) {
    s32 retry_status;
    s32 status;
    s32 retry_count;
    ObjectNodeHeader *node;

    retry_count = 0;
    retry_status = CARD_STATUS_FAILED;
    do {
        status = card_boot_format_card_and_wait(operation->selected_channel);
        if (status != retry_status) {
            break;
        }
    } while (retry_count++ < 6);

    operation->wait_notice_state = CARD_WAIT_RELEASE;
    card_boot_recheck_selected_channel();
    if (status == CARD_STATUS_READY) {
        node = NODE_HEADER(operation);
        operation->resume_input = card_boot_update_card_chooser_input;
        card_boot_show_format_success_notice(node);
        NODE_HEADER(operation)->update_callback = card_boot_poll_status_and_dismiss_dialog;
    } else if (status == CARD_STATUS_NO_CARD) {
        node = NODE_HEADER(operation);
        operation->resume_input = card_boot_update_card_chooser_input;
        card_boot_show_no_memory_card_notice(node);
        NODE_HEADER(operation)->update_callback = card_boot_resume_input_when_task_done;
    } else {
        node = NODE_HEADER(operation);
        operation->resume_input = card_boot_update_card_chooser_input;
        card_boot_show_format_failure_notice(node);
        NODE_HEADER(operation)->update_callback = card_boot_poll_status_and_dismiss_dialog;
    }
}
