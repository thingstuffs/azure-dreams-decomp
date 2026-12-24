#include "engine/message/data.h"
#include "common.h"
#include "engine/object.h"
#include "town/person.h"
#include "shared/object_node.h"
#include "shared/town_object.h"
#include "engine/node.h"

extern struct {
    ObjectNodeHeader *head;
    s32 pad[2];
} active_node_list_head;

/* psn_lookable_get: find the first eligible person node with the requested ID. */
ObjectNodeHeader *psn_lookable_get(s16 target_id)
{
    ObjectNodeHeader *node;
    ObjectNodeHeader *next;
    TownObjectRecord *person;

    for (node = active_node_list_head.head; node != 0; node = next) {
        next = node->next;
        if ((s32)node->update_callback < 0 && !(node->flags & NODE_SKIP_CALLBACK)) {
            person = NODE_BODY(node);
            if ((node->update_callback == message_motion_type_a || node->update_callback == message_motion_type_b) &&
                person->slot == target_id &&
                is_node_registered(person) != 0) {
                return node;
            }
        }
    }
    return 0;
}
