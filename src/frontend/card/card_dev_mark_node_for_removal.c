#include "common.h"
#include "shared/object_node_flags.h"
#include "shared/object_node.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "shared/object_flags.h"

/* Asks for the removal of the object, if there is one. */
void card_dev_mark_node_for_removal(ObjectNodeHeader *node) {
    if (node != NULL) {
        node->flags |= NODE_REMOVE;
        card_ui_dirty_flags |= OBJECT_REMOVE_PENDING;
    }
}
