#include "common.h"
#include "shared/object_node.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"

#include "frontend/card/message_display.h"
#include "frontend/card/server_aliases.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* Closes the card message dialog if it is active, first marking its owner's task done when asked, and returns the
 * dialog's selection. */
s32 close_card_message_and_return_selection(s32 flag_linked_object) {
    CardDevDialogDisplay *dialog = NODE_BODY(card_message_object);

    if (card_server_find_active_list_node(NODE_HEADER(dialog)) != 0) {
        if (flag_linked_object != 0) {
            dialog->owner->flags |= NODE_TASK_DONE;
        }
        card_dev_release_dialog_texts(dialog);
        NODE_HEADER(dialog)->flags |= NODE_REMOVE;
        card_ui_dirty_flags |= OBJECT_REMOVE_PENDING;
    }
    return dialog->selection;
}
