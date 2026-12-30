#include "common.h"

#include "engine/movie.h"

/* Walk from the supplied head to the tail, attach the new node and clear its next link. */
void append_list_tail(MovieListNode *list_head, MovieListNode *new_node) {
    MovieListNode *tail;

    tail = list_head;
    if (tail->next != NULL) {
        do {
            tail = tail->next;
        } while (tail->next != NULL);
    }
    tail->next = new_node;
    new_node->next = NULL;
}
