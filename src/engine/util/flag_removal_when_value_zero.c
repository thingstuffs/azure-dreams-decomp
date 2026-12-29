#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "engine/scene/removal_counter.h"
#include "engine/util.h"


/* When the watched value is zero, flag the node for removal and set the global removal request. */
void flag_removal_when_value_zero(void *body, NodeRemovalCounter *counter) {
    u16 *flags = &NODE_HEADER(body)->flags;

    if (*counter->watched_value == 0) {
        *flags |= NODE_REMOVE;
        object_removal_flags |= OBJECT_REMOVE_PENDING;
    }
}
