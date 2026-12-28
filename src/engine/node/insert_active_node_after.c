#include "common.h"
#include "engine/node.h"




/* Inserts node after anchor and sets NODE_ACTIVE; leaves pprev null when anchor is the head of the active list. */
void insert_active_node_after(ObjectNodeHeader *anchor, ObjectNodeHeader *node)
{
    ObjectNodeHeader *next_node;

    node->flags |= NODE_ACTIVE;

    next_node = anchor->next;
    anchor->next = node;
    if (next_node != 0) {
        next_node->pprev = &node->next;
        node->next = next_node;
    } else {
        node->next = 0;
    }

    if (anchor == active_node_list_head) {
        node->pprev = 0;
    } else {
        node->pprev = &anchor->next;
    }
}
