#include "shared/object_node.h"
#include "common.h"
#include "frontend/libcard/format_operation.h"
#include "frontend/libcard.h"
#include "main/data.h"

/* Acts on the format answer: a nonzero answer returns to card input; zero shows the formatting progress dialog and
 * formats after a short wait. */
void card_boot_handle_format_answer(CardFormatOperationBody *operation) {
    void (*handler)(CardChooserBody *);

    if (operation->format_answer != 0) {
        handler = card_boot_update_card_chooser_input;
    } else {
        operation->format_countdown = 1;
        card_boot_show_formatting_progress(NODE_HEADER(operation), &operation->wait_notice_state);
        operation->wait_notice_state = CARD_WAIT_HOLD;
        handler = card_boot_wait_before_formatting_card;
    }
    NODE_HEADER(operation)->update_callback = handler;
}
