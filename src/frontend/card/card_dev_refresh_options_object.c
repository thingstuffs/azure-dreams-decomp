#include "common.h"
#include "shared/object_node.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* If the options object exists, releases the glyph lists of four of its entries and marks it for removal. */
void card_dev_destroy_command_panel(ObjectNodeHeader *node) {
    if (node != 0) {
        card_dev_release_command_panel_text(NODE_BODY(node));
        {
            u16 *flags = &node->flags;
            *flags |= NODE_REMOVE;
        }
        card_ui_dirty_flags |= OBJECT_REMOVE_PENDING;
    }
}
