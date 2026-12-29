#ifndef FRONTEND_LIBCARD_DISPLAY_NODE_H
#define FRONTEND_LIBCARD_DISPLAY_NODE_H
#include "common.h"
#include "shared/menu_display.h"
/* Leading members of a display node: its command list and the block that places it. The full nodes, with their
 * vector and next link, are MenuDisplayNode and the entry records that embed this one. */
typedef struct CardMenuDisplayNode {
    void *draw_commands; /* template or generated command list; null hides the node */
    MenuDisplayBlock *block;
} CardMenuDisplayNode;

/* Display node of the card panels: a MenuDisplayNode whose vector is a copy of display_vector_defaults. The head
 * node places the whole panel, and its chain links the parts: window pieces, labels, markers and the texts of a
 * save slot. */
typedef struct CardChoiceDisplayNode {
    void *draw_commands; /* template or generated command list; null hides the node */
    MenuDisplayBlock *block;
    DisplayPositionWords *vector;
    struct ItemMenuPart *next; /* first part of the panel, or the next part; null at the end */
} CardChoiceDisplayNode;

#endif
