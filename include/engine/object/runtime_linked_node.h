#ifndef ENGINE_OBJECT_RUNTIME_LINKED_NODE_H
#define ENGINE_OBJECT_RUNTIME_LINKED_NODE_H

#include "common.h"

struct Rec_D_80081FDC;
struct WindowListObject;

/* Object nodes store their enclosing window body. The controller embeds a
 * sentinel with the same two links; its object word is unused by the list. */
typedef struct RuntimeLinkedNode {
    struct WindowListObject *object;
    struct RuntimeLinkedNode *backlink;
    struct RuntimeLinkedNode *next;
} RuntimeLinkedNode;

/* prepend_embedded_object_node links this body at +0x54. The drain clears
 * the first word of its model before removing the body's node. */
typedef struct WindowListObject {
    struct Rec_D_80081FDC *model;
    u8 pad04[0x50];
    RuntimeLinkedNode link;
} WindowListObject;

#endif
