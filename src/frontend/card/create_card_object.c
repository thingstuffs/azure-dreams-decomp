#include "common.h"
#include "frontend/card/server_imports.h"
#include "frontend/card.h"
#include "main/data.h"

#ifndef NULL
#define NULL 0
#endif

/* Creates an object with initialization data, runs its selected initializer, and sets its callback. */
CardDevAllocatedObject *create_card_object(s32 unused, s32 *init_data, s32 init_index) {
    CardDevAllocatedObject *object;

    object = allocate_card_object_8003C480(0);
    if (object != NULL) {
        object->body.value = init_data;
        object->body.index = init_index;
        card_object_callbacks[init_index](object);
        object->node.update_callback = update_card_object_and_linked_value;
    }
    return object;
}
