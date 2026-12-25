#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/node.h"

/* Sets a "used"/flag bit (0x8000) both on the node's 16-bit flags field and
 * on the global 32-bit flags word, when the node pointer is non-NULL. */

/* The node flags are the same ones updated by flag_all_active_nodes. */

/* Asks for the removal of the node, if there is one. */
void flag_node_for_removal(ObjectNodeHeader *node)
{
    if (node != 0) {
        node->flags |= NODE_REMOVE;
        object_removal_flags |= OBJECT_REMOVE_PENDING;
    }
}
