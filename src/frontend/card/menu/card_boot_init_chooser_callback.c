#include "frontend/card.h"
#include "shared/object_node.h"
#include "frontend/libcard/card_chooser.h"
#include "common.h"
#include "frontend/card/menu.h"
#include "main/data.h"


/* Unknown field access, like `*(type_ptr) &expr->unk_offset` */

/* D_80407F40 is a code address that has no function name yet. It is declared as a plain object so that the
 * store matches. */

/* Chooses the next menu callback and, when needed, initializes its message and active-state flags. */
void card_boot_init_chooser_callback(CardChooserBody *chooser) {
    if (chooser->format_answer != 0) {
        NODE_HEADER(chooser)->update_callback = card_boot_handle_menu_selection_input;
        return;
    }
    chooser->format_countdown = 1;
    forward_target_value_initcardmessageobject_parameters(NODE_HEADER(chooser), &chooser->wait_notice_state);
    chooser->wait_notice_state = 1;
    NODE_HEADER(chooser)->update_callback = D_80407F40;
}
