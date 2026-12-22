#include "common.h"
#include "shared/object_flags.h"
#include "town/map/door.h"
#include "town/map/state.h"
extern s32 D_800814A0;

/* Marks every active node that runs the given update routine for removal, and the list status with it. */
void flag_nodes_by_id(void (*update_callback)())
{
    ObjectNodeHeader *node = active_node_list_head.head;

    if (node != 0) {
        do {
            if (node->update_callback == update_callback) {
                node->flags |= NODE_REMOVE;
                D_800814A0 |= OBJECT_REMOVE_PENDING;
            }
            node = node->next;
        } while (node != 0);
    }
}
