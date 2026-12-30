#include "common.h"
#include "engine/node.h"

/* Inserts node after anchor and sets NODE_ACTIVE; leaves pprev null when anchor is the head of the active list. */
void insert_active_node_after(ObjectNodeHeader *anchor, ObjectNodeHeader *node) {
    ObjectNodeHeader *next_node;

    node->flags |= NODE_ACTIVE;

    next_node = anchor->next;
    anchor->next = node;
    if (next_node != NULL) {
        next_node->pprev = &node->next;
        node->next = next_node;
    } else {
        node->next = NULL;
    }

    if (anchor == active_node_list_head) {
        node->pprev = NULL;
    } else {
        node->pprev = &anchor->next;
    }
}
