#include "common.h"
#include "engine/node.h"

/* Takes the node out of the chain of its draw callback. What points to it is another node or a slot of the registry. */
void unlink_node(ObjectNodeHeader *node) {
    ObjectNodeHeader *draw_prev;
    ObjectNodeHeader **slot;
    ObjectNodeHeader *next_node;

    draw_prev = node->draw_prev;
    slot = node->draw_prev;
    if (draw_prev != NULL) {
        next_node = node->chain_next;
        if (next_node != NULL) {
            next_node->draw_prev = draw_prev;
        }
        if (slot >= registered_draw_objects && slot < &registered_draw_objects[DRAW_CALLBACK_COUNT]) {
            *slot = next_node;
        } else {
            draw_prev->chain_next = next_node;
        }
        node->chain_next = NULL;
        node->draw_prev = NULL;
    }
}
