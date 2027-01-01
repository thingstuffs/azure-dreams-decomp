#include "shared/object_node.h"
#include "common.h"
#include "shared/object_links.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"
#include "shared/object_node_flags.h"

/* Updates the object, and refreshes its value once the task it started is done. */
void update_card_object_and_linked_value(CardDevLinkedValue *body, struct ObjectPosition *position,
                                         struct SpriteFrameState *sprite) {
    ObjectNodeHeader *node = NODE_HEADER(body);

    func_80047938(body, position, sprite);
    if (node->flags & NODE_TASK_DONE) {
        store_card_result_and_mark_for_removal(node);
    }
}
