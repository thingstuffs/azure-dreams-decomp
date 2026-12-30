#include "common.h"
#include "engine/node.h"
#include "slus/data.h"

/* Registers a node under its draw callback, taking a free registry slot for a callback not registered yet. */
s32 register_node(ObjectNodeHeader *node, s32 (*draw_callback)()) {
    s32 slot;
    s32 first_free;
    s32 last_free;
    s32 no_slot;
    ObjectNodeHeader *head;
    s32 success;

    first_free = -1;
    last_free = 0;
    slot = last_free;
    no_slot = first_free;

    for (; slot < DRAW_CALLBACK_COUNT; slot++) {
        if (registered_draw_callbacks[slot] == draw_callback) {
            head = registered_draw_objects[slot];
            node->chain_next = head;
            if (head != NULL) {
                head->draw_prev = node;
                registered_draw_objects[slot] = node;
            } else {
                registered_draw_objects[slot] = node;
            }
            success = 1;
            node->draw_prev = &registered_draw_objects[slot];
            node->draw_slot = slot;
            return success;
        }
        if (registered_draw_callbacks[slot] == NULL) {
            if (first_free == no_slot) {
                first_free = slot;
            }
            last_free = slot;
        }
    }

    if (first_free >= 0) {
        node->chain_next = NULL;
        if (preferred_draw_callbacks[0] != NULL) {
            s32 preferred_index;
            for (preferred_index = 0; preferred_draw_callbacks[preferred_index] != NULL; preferred_index++) {
                if (preferred_draw_callbacks[preferred_index] == draw_callback) {
                    registered_draw_callbacks[first_free] = draw_callback;
                    registered_draw_objects[first_free] = node;
                    success = 1;
                    node->draw_prev = &registered_draw_objects[first_free];
                    node->draw_slot = first_free;
                    return success;
                }
            }
        }

        registered_draw_callbacks[last_free] = draw_callback;
        registered_draw_objects[last_free] = node;
        success = 1;
        node->draw_prev = &registered_draw_objects[last_free];
        node->draw_slot = last_free;
        return success;
    }
    return 0;
}
