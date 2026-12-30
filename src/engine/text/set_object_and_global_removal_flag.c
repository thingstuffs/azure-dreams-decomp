#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node_flags.h"
#include "engine/node/scene_slot.h"
#include "engine/text.h"

/* Marks the node for removal, if there is one, and sets the same flag in object_removal_flags. */
void set_object_and_global_removal_flag(struct ObjectNodeHeader *node) {
    if (node != NULL) {
        int *const removal_flags = &object_removal_flags;
        int global_flags = *removal_flags;
        node->flags |= NODE_REMOVE;
        *removal_flags = global_flags | NODE_REMOVE;
    }
}
