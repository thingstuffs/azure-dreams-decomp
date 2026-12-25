#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "engine/scene.h"



/* Sets the removal flag (0x8000) on every active node whose update callback is the given routine, and the global flags' removal-pending bit. */
void flag_nodes_with_callback_for_removal(void (*update_callback)())
{
    ObjectNodeHeader *node = active_node_list_head;

    while (node != 0) {
        if (node->update_callback == update_callback) {
            node->flags |= NODE_REMOVE;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
        }
        node = node->next;
    }
}
