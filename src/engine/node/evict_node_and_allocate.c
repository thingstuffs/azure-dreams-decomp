#include "shared/object_node.h"
#include "common.h"
#include "engine/node.h"
#include "slus.h"

/* Removes the first eligible active node other than the owner of list_head, then retries allocation. */
ObjectNodeHeader *evict_node_and_allocate(s32 allocation_flags, ObjectNodeHeader **list_head) {
    ObjectNodeHeader *node;

    node = active_node_list_head;
    if (node != NULL) {
        do {
            if ((node->flags & NODE_EVICTABLE) && list_head != &node->next) {
                unlink_node(node);
                unlink_active_node(node);
                if (!(node->flags & NODE_KEEP_STORAGE)) {
                    push_node_onto_free_list(node);
                }
                if (list_head != NULL) {
                    node = alloc_list_node(allocation_flags, list_head);
                } else {
                    node = alloc_flagged_object_node(allocation_flags);
                }
                return node;
            }
            node = node->next;
        } while (node != NULL);
    }
    return NULL;
}
