#include "common.h"
#include "shared/object_node.h"

#include "engine/object.h"

/* Returns whether the object's node is registered for drawing (its draw_prev is set). */
s32 is_node_registered(struct TownObjectRecord *object) {
    return NODE_HEADER(object)->draw_prev != NULL;
}
