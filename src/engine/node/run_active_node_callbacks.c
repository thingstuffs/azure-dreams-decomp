#include "common.h"
#include "shared/object_node.h"
#include "engine/node.h"

/* head of the active node list (8 bytes to D_800814A0; only the head word is read) */
extern ObjectNodeHeader *active_node_list_head;

/* Calls the update routine of every active node, except while flag 0x400 is set or bit 31 of the routine's address is
 * clear: a suspended node keeps its routine with that bit off. */
void run_active_node_callbacks(void)
{
    ObjectNodeHeader *node;
    ObjectNodeHeader *next_node;
    s32 callback_address;

    node = active_node_list_head;
    if (node != 0) {
        do {
            callback_address = *(s32 *)&node->update_callback;
            next_node = node->next;
            if (callback_address >= 0 || (node->flags & NODE_SKIP_CALLBACK)) {
                ;
            } else {
                node->update_callback(NODE_BODY(node), node->position, node->sprite);
            }
            node = next_node;
        } while (node != 0);
    }
}
