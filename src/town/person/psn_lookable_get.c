#include "engine/message/data.h"
#include "common.h"
#include "engine/object.h"
#include "town/person.h"
#include "shared/object_node.h"
#include "shared/town_object.h"
#include "engine/node.h"

/* psn_lookable_get: find the first eligible person node with the requested ID. */
ObjectNodeHeader *psn_lookable_get(s16 person_id) {
    ObjectNodeHeader *node;
    ObjectNodeHeader *next;
    TownObjectRecord *person;

    for (node = active_node_list_head; node != NULL; node = next) {
        next = node->next;
        if ((s32)node->update_callback < 0 && !(node->flags & NODE_SKIP_CALLBACK)) {
            person = NODE_BODY(node);
            if ((node->update_callback == message_motion_type_a || node->update_callback == message_motion_type_b) &&
                person->slot == person_id &&
                is_node_registered(person) != 0) {
                return node;
            }
        }
    }
    return NULL;
}
