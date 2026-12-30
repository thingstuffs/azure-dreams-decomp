#include "common.h"
#include "shared/object_node.h"
#include "engine/scene.h"
#include "shared/object_node_flags.h"

/* Returns 1 if the free nodes and the active NODE_EVICTABLE nodes together reach the limit, else 0. */
s32 has_enough_available_nodes(s32 limit) {
    ObjectNodeHeader *node;
    s32 count;

    count = 0;
    node = free_node_list_head;
    while (node != NULL) {
        count++;
        if (!(count < limit)) {
            return 1;
        }
        node = node->next;
    }

    node = active_node_list_head;
    if (node != NULL) {
        do {
            if (node->flags & NODE_EVICTABLE) {
                count++;
                if (!(count < limit)) {
                    return 1;
                }
            }
            node = node->next;
        } while (node != NULL);
    }
    return 0;
}
