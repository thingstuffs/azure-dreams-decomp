#ifndef FRONTEND_LIBCARD_SAVE_HEADING_H
#define FRONTEND_LIBCARD_SAVE_HEADING_H
#include "frontend/libcard/display_node.h"
#include "frontend/libcard/paired_choice.h"

enum {
    SAVE_HEADING_LEFT,
    SAVE_HEADING_RIGHT,
    SAVE_HEADING_VALUE,
    SAVE_HEADING_TITLE,
    SAVE_HEADING_COUNT
};

/* create_save_heading clears this 0x180-byte body. The four links at
 * +0xF0 refer to the display prefixes of the nodes starting at +0x100. */
typedef struct CardHeadingDrawState {
    struct ObjectNodeHeader *owner;
    u8 value_text[0x78];
    u8 heading_text[0x3C];
    MenuDisplayBlock display_block;
    DisplayPositionWords display_vector;
    DisplayPositionWords common;
    u8 display_data[0xC];
    struct S_800491F4 *chain;
    CardChoiceDisplayNode *links[SAVE_HEADING_COUNT];
    CardChoiceDisplayNode nodes[SAVE_HEADING_COUNT];
    MenuDisplayBlock blocks[SAVE_HEADING_COUNT];
} CardHeadingDrawState;

extern MenuDisplayBlock D_8002E5D8;
extern DisplayPositionWords D_8002E5E8;

#endif
