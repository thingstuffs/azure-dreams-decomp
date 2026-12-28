#include "common.h"
#include "frontend/card.h"
#include "frontend/card/save_operation.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"
#include "shared/object_node.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"


/* card_ui_dirty_flags is loaded and stored in separate steps to match the original; the simpler form does
 * not. */

/* Releases the parts of the save screen and asks for its removal, if there is one. */
void release_card_screen_parts(ObjectNodeHeader *node) {
    CardSaveOperationBody *body;
    s32 component_count;

    body = NODE_BODY(node);
    if (node != NULL) {
        card_dev_mark_node_for_removal(body->background);
        card_dev_destroy_command_panel(body->options);
        card_dev_refresh_info_object(body->information);
        for (component_count = 0; component_count < 5; component_count++) {
            card_dev_refresh_slot_window(body->windows[component_count]);
        }
        node->flags |= NODE_REMOVE;
        card_ui_dirty_flags |= OBJECT_REMOVE_PENDING;
    }
}
