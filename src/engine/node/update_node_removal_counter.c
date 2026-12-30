#include "common.h"
#include "engine/item.h"
#include "engine/util.h"

/* Mark the node if the watched value is zero, then decrement the count and mark the node if the new count is
 * nonzero. */
void update_node_removal_counter(void *body, struct NodeRemovalCounter *counter) {
    flag_removal_when_value_zero(body, counter);
    decrement_and_flag_removal_if_nonzero(body, counter);
}
