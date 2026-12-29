#include "common.h"
#include "frontend/card.h"
#include "frontend/card/save_operation.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"
#include "shared/object_node.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"


/* If present, release the load and management screen's children and mark the screen for removal. */
void release_card_screen_parts(ObjectNodeHeader *node) {
    CardSaveOperationBody *body;
    s32 window_index;

    body = NODE_BODY(node);
    if (node != NULL) {
        card_dev_mark_node_for_removal(body->background);
        card_dev_destroy_command_panel(body->options);
        card_dev_refresh_info_object(body->information);
        for (window_index = 0; window_index < CARD_SLOT_COUNT; window_index++) {
            card_dev_refresh_slot_window(body->windows[window_index]);
        }
        node->flags |= NODE_REMOVE;
        card_ui_dirty_flags |= OBJECT_REMOVE_PENDING;
    }
}
