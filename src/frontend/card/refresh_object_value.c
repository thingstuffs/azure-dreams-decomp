#include "common.h"
#include "shared/object_node_flags.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"
#include "shared/object_flags.h"

/* Refresh the linked value and request removal. */
void store_card_result_and_mark_for_removal(ObjectNodeHeader *node) {
    if (node != NULL) {
        CardDevLinkedValue *body = NODE_BODY(node);

        *body->result_slot = func_800484A4(body->operation_index + 6, body->result_slot);
        node->flags |= NODE_REMOVE;
        card_ui_dirty_flags |= OBJECT_REMOVE_PENDING;
    }
}
