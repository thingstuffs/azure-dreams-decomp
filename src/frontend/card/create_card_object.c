#include "common.h"
#include "frontend/card/server_imports.h"
#include "frontend/card.h"
#include "main/data.h"


/* Creates an object with initialization data, runs its selected initializer, and sets its callback. */
CardDevAllocatedObject *create_card_object(s32 unused, s32 *result_slot, s32 init_index) {
    CardDevAllocatedObject *object;

    object = card_server_allocate_flagged_object_node(0);
    if (object != NULL) {
        object->body.result_slot = result_slot;
        object->body.operation_index = init_index;
        card_object_callbacks[init_index](object);
        object->node.update_callback = update_card_object_and_linked_value;
    }
    return object;
}
