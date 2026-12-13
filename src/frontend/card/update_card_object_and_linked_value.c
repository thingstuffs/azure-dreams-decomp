#include "shared/object_node.h"
#include "common.h"
#include "shared/object_links.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"

/* Run the object update and invoke its follow-up when flag 0x2000 is set. */
void update_card_object_and_linked_value(void *object_data, s32 first_value, s32 second_value) {
    CardDevLinkedValue *body = object_data;
    u16 object_flags;

    func_80047938(body, first_value, second_value);
    object_flags = NODE_HEADER(body)->flags;
    object_data = NODE_HEADER(body);
    if (object_flags & 0x2000) {
        refresh_object_value(object_data);
    }
}
