#ifndef SHARED_MOVIE_LIST_H
#define SHARED_MOVIE_LIST_H

#include "common.h"

/* Deferred callback node of the town movie and transition lists (the list heads and the queued descriptors).
 * append_list_tail links a node at the tail; run_deferred_callbacks clears each link and calls the node's
 * callback with its four argument words. */
typedef struct MovieListNode {
    void (*callback)(s32, s32, s32, s32); /* 0x00: called by run_deferred_callbacks when not null, always
                                                  * with the four words; a routine declares only those that it uses */
    s32 args[4]; /* 0x04: the callback's four arguments, in order */
    struct MovieListNode *next; /* 0x14 */
} MovieListNode;

#endif
