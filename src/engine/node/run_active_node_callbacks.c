#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "engine/node.h"

/* head of the active node list (only the head word is read) */

/* Calls the update routine of every active node, except while NODE_SKIP_CALLBACK is set or the routine pointer's bit
 * 31 is clear, as on a suspended node. */
void run_active_node_callbacks(void)
{
    ObjectNodeHeader *node;
    ObjectNodeHeader *next_node;

    for (node = active_node_list_head; node != 0; node = next_node) {
        next_node = node->next;
        if ((s32)node->update_callback < 0 && !(node->flags & NODE_SKIP_CALLBACK)) {
            node->update_callback(NODE_BODY(node), node->position, node->sprite);
        }
    }
}
