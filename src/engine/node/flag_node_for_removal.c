#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/node.h"

/* Asks for the removal of the node, if there is one. */
void flag_node_for_removal(ObjectNodeHeader *node) {
    if (node != NULL) {
        node->flags |= NODE_REMOVE;
        object_removal_flags |= OBJECT_REMOVE_PENDING;
    }
}
