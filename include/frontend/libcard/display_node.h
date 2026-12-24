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
#endif
