#include "shared/object_node.h"
#include "common.h"
#include "shared/object_links.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"
#include "shared/object_node_flags.h"

/* Updates the object, and refreshes its value once the task it started is done. */
void update_card_object_and_linked_value(CardDevLinkedValue *body, s32 first_value, s32 second_value) {
    CardDevAllocatedObject *object = (CardDevAllocatedObject *)NODE_HEADER(body);

    func_80047938(&object->body, first_value, second_value);
    if (object->node.flags & NODE_TASK_DONE) {
        refresh_object_value(object);
    }
}
