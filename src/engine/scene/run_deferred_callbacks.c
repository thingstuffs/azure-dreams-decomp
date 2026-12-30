#include "common.h"

#include "engine/scene.h"
#include "shared/movie_list.h"

/* Walks the callback list, clearing each next link and invoking each non-null callback. */
void run_deferred_callbacks(MovieListNode *head) {
    void (*callback)(s32, s32, s32, s32);
    MovieListNode *next_node;
    MovieListNode *node;

    node = head;
    if (node != NULL) {
        do {
            next_node = node->next;
            callback = node->callback;
            node->next = NULL;
            if (callback != NULL) {
                callback(node->args[0], node->args[1], node->args[2], node->args[3]);
            }
            node = next_node;
        } while (node != NULL);
    }
}
