#include "frontend/card.h"
#include "shared/object_node.h"
#include "frontend/libcard/card_chooser.h"
#include "common.h"
#include "frontend/card/menu.h"
#include "main/data.h"

/* On a nonzero answer, resume card selection. On zero, show the active formatting notice and start a two-tick
 * countdown. */
void card_dev_handle_format_answer(CardChooserBody *chooser) {
    if (chooser->format_answer != 0) {
        NODE_HEADER(chooser)->update_callback = card_dev_update_card_chooser_input;
        return;
    }
    chooser->format_countdown = 1;
    card_dev_show_formatting_progress(NODE_HEADER(chooser), &chooser->wait_notice_state);
    chooser->wait_notice_state = CARD_WAIT_HOLD;
    NODE_HEADER(chooser)->update_callback = card_dev_wait_before_formatting_card;
}
