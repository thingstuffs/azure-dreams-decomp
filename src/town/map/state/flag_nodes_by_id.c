#include "common.h"
#include "shared/object_flags.h"
#include "town/map/door/entry_and_transitions.h"
#include "town/map/state.h"

/* Marks every active node that runs the given update routine for removal, and the list status with it. */
void remove_nodes_by_update_callback(void (*update_callback)()) {
    ObjectNodeHeader *node = active_node_list_head;

    if (node != NULL) {
        do {
            if (node->update_callback == update_callback) {
                node->flags |= NODE_REMOVE;
                object_removal_flags |= OBJECT_REMOVE_PENDING;
            }
            node = node->next;
        } while (node != NULL);
    }
}
