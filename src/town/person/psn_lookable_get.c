#include "engine/message/data.h"
#include "common.h"
#include "engine/object.h"
#include "town/person.h"
#include "shared/object_node.h"
#include "shared/town_object.h"

extern struct {
    ObjectNodeHeader *head;
    s32 pad[2];
} active_node_list_head;

/* psn_lookable_get: find the first eligible person node with the requested ID. */
ObjectNodeHeader *psn_lookable_get(s16 target_id)
{
    ObjectNodeHeader *node;
    ObjectNodeHeader *next;
    s32 update_address;
    TownObjectRecord *person;

    node = active_node_list_head.head;
    if (node != 0) {
        do {
            update_address = *(s32 *)&node->update_callback;
            next = node->next;
            if (update_address < 0 && !(node->flags & 0x400)) {
                person = NODE_BODY(node);
                if ((node->update_callback == message_motion_type_a || node->update_callback == message_motion_type_b) &&
                    person->slot == target_id &&
                    is_node_registered(person) != 0) {
                    return node;
                }
            }
            node = next;
        } while (node != 0);
    }
    return 0;
}
