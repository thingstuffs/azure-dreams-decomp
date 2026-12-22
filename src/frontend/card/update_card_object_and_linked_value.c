#include "shared/object_node.h"
#include "common.h"
#include "shared/object_links.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"
#include "shared/object_node_flags.h"

/* Run the object update and invoke its follow-up when flag 0x2000 is set. */
void update_card_object_and_linked_value(CardDevLinkedValue *body, s32 first_value, s32 second_value) {
    CardDevAllocatedObject *object = (CardDevAllocatedObject *)NODE_HEADER(body);

    func_80047938(&object->body, first_value, second_value);
    if (object->node.flags & NODE_TASK_DONE) {
        refresh_object_value(object);
    }
}
