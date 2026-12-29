#include "common.h"
#include "shared/object_node.h"
#include "frontend/libcard/format_operation.h"
#include "frontend/libcard/state.h"
#include "frontend/libcard.h"

/* Store the format answer handler in the chooser, open the question and start polling card status. */
void card_boot_enter_format_confirmation(CardChooserBody *chooser) {
    chooser->resume_input = card_boot_handle_format_answer;
    card_boot_show_format_confirmation(NODE_HEADER(chooser), &chooser->format_answer);
    NODE_HEADER(chooser)->update_callback = card_boot_poll_status_and_dismiss_dialog;
}
