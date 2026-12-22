#include "common.h"
#include "shared/object_node.h"
#include "engine/scene.h"
#include "shared/object_node_flags.h"

extern ObjectNodeHeader *free_node_list_head;
extern ObjectNodeHeader *active_node_list_head;

/* Returns whether free nodes plus active nodes flagged 0x200 reach the limit. */
s32 has_enough_available_nodes(s32 limit) {
    ObjectNodeHeader *node;
    s32 count;

    count = 0;
    node = free_node_list_head;
    while (node != 0) {
        count++;
        if (!(count < limit)) {
            return 1;
        }
        node = node->next;
    }

    node = active_node_list_head;
    if (node != 0) {
        do {
            if (node->flags & NODE_EVICTABLE) {
                count++;
                if (!(count < limit)) {
                    return 1;
                }
            }
            node = node->next;
        } while (node != 0);
    }
    return 0;
}
