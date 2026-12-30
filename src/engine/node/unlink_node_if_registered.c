#include "common.h"

#include "engine/node.h"

/* Unlinks the enclosing block when its node header carries a draw registration. */
void unlink_node_if_registered(void *block_data) {
    if (NODE_HEADER(block_data)->draw_prev != NULL) {
        unlink_node(NODE_HEADER(block_data));
    }
}
