#include "common.h"
#include "m2c_compat.h"

#include "engine/node.h"

/* Call register_node on the block's node header when the header has no draw registration yet. */
void register_node_if_unregistered(void *block_data, void *registration_id) {
    if (NODE_HEADER(block_data)->draw_prev == 0) {
        register_node(NODE_HEADER(block_data), registration_id);
    }
}
