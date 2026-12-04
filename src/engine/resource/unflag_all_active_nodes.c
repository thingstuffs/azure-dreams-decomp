#include "common.h"
#include "shared/object_node.h"
#include "engine/resource.h"

extern ObjectNodeHeader *active_node_list_head;

/* Clear flag bits 0xC00 in every node of the global list. */
void unflag_all_active_nodes(void)
{
    ObjectNodeHeader *node = active_node_list_head;

    if (node != 0) {
        do {
            node->flags &= 0xF3FF;
            node = node->next;
        } while (node != 0);
    }
}
