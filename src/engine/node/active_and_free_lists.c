/* The lists of active and of free nodes. */
#include "common.h"
#include "engine/node.h"
#include "slus.h"
#include "engine/resource.h"

/* Unlinks a node from the active list, clears NODE_ACTIVE and resets its links. */
void unlink_active_node(ObjectNodeHeader *node) {
    ObjectNodeHeader **prev_link = node->pprev;
    ObjectNodeHeader *next;

    node->flags &= ~NODE_ACTIVE;

    if (prev_link != NULL) {
        next = node->next;
        if (next != NULL) {
            next->pprev = prev_link;
        }
        *prev_link = next;
    } else {
        next = node->next;
        active_node_list_head = next;
        if (next != NULL) {
            next->pprev = NULL;
        }
    }

    node->next = NULL;
    node->pprev = NULL;
}

/* Push a node onto the free list and clear its second word. */
void push_node_onto_free_list(ObjectNodeHeader *node) {
    ObjectNodeHeader *old_head;
    old_head = free_node_list_head;
    free_node_list_head = node;
    node->pprev = NULL;
    node->next = old_head;
}

/* Flag every node in the active list to skip its update callback and its drawing. */
void flag_all_active_nodes(void) {
    ObjectNodeHeader *node = active_node_list_head;

    if (node != NULL) {
        do {
            node->flags |= NODE_SKIP_CALLBACK | NODE_SKIP_DRAW;
            node = node->next;
        } while (node != NULL);
    }
}

/* Clear NODE_SKIP_CALLBACK and NODE_SKIP_DRAW in every node of the active list. */
void unflag_all_active_nodes(void) {
    ObjectNodeHeader *node = active_node_list_head;

    if (node != NULL) {
        do {
            node->flags &= ~(NODE_SKIP_CALLBACK | NODE_SKIP_DRAW);
            node = node->next;
        } while (node != NULL);
    }
}

/* Return the target if it is in the active list, otherwise null. */
ObjectNodeHeader *find_active_list_node(ObjectNodeHeader *target) {
    ObjectNodeHeader *node = active_node_list_head;

    while (node != NULL) {
        if (node == target) {
            break;
        }
        node = node->next;
    }

    return node;
}
