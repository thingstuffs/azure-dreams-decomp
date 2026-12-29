#include "frontend/card.h"
#include "shared/object_node.h"
#include "frontend/libcard/card_chooser.h"
#include "common.h"
#include "frontend/card/menu.h"
#include "main/data.h"


/* Return to card selection on a nonzero format answer. On zero, show formatting progress, mark the notice active and
 * start a one-tick countdown. */
void card_dev_handle_format_answer(CardChooserBody *chooser) {
    if (chooser->format_answer != 0) {
        NODE_HEADER(chooser)->update_callback = card_boot_handle_menu_selection_input;
        return;
    }
    chooser->format_countdown = 1;
    card_dev_show_formatting_progress(NODE_HEADER(chooser), &chooser->wait_notice_state);
    chooser->wait_notice_state = 1;
    NODE_HEADER(chooser)->update_callback = decrement_card_menu_countdown;
}
