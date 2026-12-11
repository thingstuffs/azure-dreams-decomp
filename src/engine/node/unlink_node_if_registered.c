#include "common.h"
#include "m2c_compat.h"

#include "engine/node.h"

/* Unlinks the enclosing block when its node header carries a draw registration. */
void unlink_node_if_registered(void *block_data) {
    if (NODE_HEADER(block_data)->draw_prev != 0) {
        unlink_node(NODE_HEADER(block_data));
    }
}
