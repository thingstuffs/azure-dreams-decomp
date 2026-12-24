#include "frontend/card.h"
#include "shared/object_node.h"
#include "frontend/libcard/card_chooser.h"
#include "common.h"
#include "frontend/card/menu.h"
#include "main/data.h"


/* Unknown field access, like `*(type_ptr) &expr->unk_offset` */

/* Chooses the next menu callback and, when needed, initializes its message and active-state flags. */
void card_boot_init_chooser_callback(CardChooserBody *chooser) {
    if (chooser->format_answer != 0) {
        NODE_HEADER(chooser)->update_callback = card_boot_handle_menu_selection_input;
        return;
    }
    chooser->format_countdown = 1;
    card_dev_show_formatting_progress(NODE_HEADER(chooser), &chooser->wait_notice_state);
    chooser->wait_notice_state = 1;
    NODE_HEADER(chooser)->update_callback = decrement_card_menu_countdown;
}
