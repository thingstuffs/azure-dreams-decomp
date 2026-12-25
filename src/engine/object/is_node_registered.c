#include "common.h"
#include "shared/object_node.h"

#include "engine/object.h"

/* Checks whether the node of record_data has a draw registration (its draw backlink is set). */
s32 is_node_registered(struct TownObjectRecord *object) {
    return NODE_HEADER(object)->draw_prev != 0;
}
