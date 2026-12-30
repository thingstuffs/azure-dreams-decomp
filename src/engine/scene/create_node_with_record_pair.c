#include "shared/object_node.h"
#include "common.h"
#include "engine/item.h"
#include "engine/scene.h"
#include "slus.h"

/* Allocates a pool node, installs its record and callback when both values exist, and returns its payload or NULL. */
void *create_node_with_optional_removal_counter(s32 *watched_value, s32 initial_count, unsigned long unused_value) {
    ObjectNodeHeader *node_or_body = alloc_flagged_object_node(0);

    if (node_or_body != NULL) {
        if (watched_value != NULL && initial_count != 0) {
            NodeRemovalCounter *counter = (NodeRemovalCounter *)node_or_body->position;
            counter->count = initial_count;
            counter->watched_value = watched_value;
            node_or_body->update_callback = update_node_removal_counter;
        }
        node_or_body = NODE_BODY(node_or_body);
    }
    return node_or_body;
}

/* Creates a node that watches no value; the last word is passed on unused. */
void create_node_without_callback(unsigned long unused_value) {
    create_node_with_optional_removal_counter(NULL, 1, unused_value);
}
