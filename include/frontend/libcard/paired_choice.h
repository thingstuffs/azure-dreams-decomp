#ifndef FRONTEND_LIBCARD_PAIRED_CHOICE_H
#define FRONTEND_LIBCARD_PAIRED_CHOICE_H
#include "shared/menu_display.h"
#include "shared/timed_stream.h"
/* Choice nodes have the shared 16-byte display layout. The payload is
 * installed as a data pointer and cleared as a full word by animation. */
typedef struct CardChoiceDisplayNode {
    union { void *data; s32 word; } payload;
    MenuDisplayBlock *block;
    DisplayPositionWords *vector;
    struct S_800491F4 *next;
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
#endif
