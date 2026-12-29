#ifndef FRONTEND_LIBCARD_PAIRED_CHOICE_H
#define FRONTEND_LIBCARD_PAIRED_CHOICE_H
#include "shared/menu_display.h"
#include "shared/object_node.h"
#include "shared/timed_stream.h"
/* Display node of the card panels: a MenuDisplayNode whose vector is a copy of display_vector_defaults and whose
 * chain links item-menu parts. */
typedef struct CardChoiceDisplayNode {
    void *draw_commands; /* template or generated command list; null hides the node */
    MenuDisplayBlock *block;
    DisplayPositionWords *vector;
    struct ItemMenuPart *next;
} CardChoiceDisplayNode;

/* card_boot_create_choice_panel clears 0xF0 bytes and initializes four display nodes. */
typedef struct CardChoiceOwner {
    struct ObjectNodeHeader *owner;
    FrameState choice_cursors[2];
    u8 pad_1C[8];
    s32 selection;
    MenuDisplayBlock display_block;
    DisplayPositionWords display_vector;
    DisplayPositionWords vector;
    CardChoiceDisplayNode display;
    CardChoiceDisplayNode *pointers[4];
    CardChoiceDisplayNode nodes[4];
    MenuDisplayBlock blocks[4];
} CardChoiceOwner;

/* The one choice panel; card_boot_create_choice_panel builds it here each time. */
typedef struct CardChoicePanelNode {
    ObjectNodeHeader header;
    CardChoiceOwner body;
} CardChoicePanelNode;
extern CardChoicePanelNode card_boot_choice_panel_node;
#endif
