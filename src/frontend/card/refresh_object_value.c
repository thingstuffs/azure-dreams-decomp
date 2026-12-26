#include "common.h"
#include "shared/object_node_flags.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"
#include "shared/object_flags.h"

/* Refresh the linked value and request removal. */
void refresh_object_value(ObjectNodeHeader *node)
{
    if (node != 0) {
        CardDevLinkedValue *body = NODE_BODY(node);

        *body->value = func_800484A4(body->index + 6, body->value);
        node->flags |= NODE_REMOVE;
        card_ui_dirty_flags |= OBJECT_REMOVE_PENDING;
    }
}
