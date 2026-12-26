#ifndef ENGINE_OBJECT_RUNTIME_LINKED_NODE_H
#define ENGINE_OBJECT_RUNTIME_LINKED_NODE_H

#include "common.h"

struct WindowNodeHead;

/* Window nodes store their enclosing window body. The controller embeds a
 * sentinel with the same two links; its object word is unused by the list. */
typedef struct RuntimeLinkedNode {
    struct WindowNodeHead *object;
    struct RuntimeLinkedNode *backlink;
    struct RuntimeLinkedNode *next;
} RuntimeLinkedNode;

#endif
