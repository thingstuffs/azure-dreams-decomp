#ifndef FRONTEND_LIBCARD_SAVE_HEADING_H
#define FRONTEND_LIBCARD_SAVE_HEADING_H
#include "shared/sprite_part_command.h"
#include "shared/object_node.h"
#include "slus/display_commands.h"
#include "frontend/libcard/display_node.h"
#include "frontend/libcard/paired_choice.h"

enum {
    SAVE_HEADING_LEFT,
    SAVE_HEADING_RIGHT,
    SAVE_HEADING_HIGHLIGHT,
    SAVE_HEADING_TITLE,
    SAVE_HEADING_COUNT
};

/* create_save_heading clears this 0x180-byte body. The four links at
 * +0xF0 refer to the display prefixes of the nodes starting at +0x100. */
typedef struct CardHeadingDrawState {
    struct ObjectNodeHeader *owner;
    OutlinedGradientCommands highlight_packets;
    u8 pad_64[0x18];
    SpritePartTexture heading_glyphs[5];
    MenuDisplayBlock display_block;
    DisplayPositionWords display_vector;
    StorageVector node_vector;
    CardChoiceDisplayNode display;
    ItemMenuPart *links[SAVE_HEADING_COUNT];
    ItemMenuPart nodes[SAVE_HEADING_COUNT];
    MenuDisplayBlock blocks[SAVE_HEADING_COUNT];
} CardHeadingDrawState;

typedef struct CardSaveHeadingNode {
    ObjectNodeHeader header;
    CardHeadingDrawState body;
} CardSaveHeadingNode;
extern CardSaveHeadingNode card_save_heading_object;

#endif
