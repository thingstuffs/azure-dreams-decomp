#include "common.h"
#include "m2c_compat.h"
#include "shared/object_node.h"

#include "engine/object.h"

/* Checks whether the node of record_data has a draw registration (its draw backlink is set). */
s32 is_node_registered(void *record_data) {
    return NODE_HEADER(record_data)->draw_prev != 0;
}
