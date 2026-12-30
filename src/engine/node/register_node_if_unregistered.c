#include "common.h"

#include "engine/node.h"

/* Call register_node on the block's node header when the header has no draw registration yet. */
void register_node_if_unregistered(void *block_data, s32 (*draw_callback)()) {
    if (NODE_HEADER(block_data)->draw_prev == NULL) {
        register_node(NODE_HEADER(block_data), draw_callback);
    }
}
