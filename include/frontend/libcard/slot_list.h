#ifndef FRONTEND_LIBCARD_SLOT_LIST_H
#define FRONTEND_LIBCARD_SLOT_LIST_H
#include "shared/sprite_part_command.h"
#include "shared/object_node.h"
#include "shared/menu_display.h"
#include "frontend/libcard/display_node.h"
#include "frontend/libcard/paired_choice.h"
/* Body of one node of card_boot_slot_window_nodes (card_boot_create_slot_window clears its 0x3C4 bytes). The glyph and
 * panel buffers are bounded by the next field; their own extents are not
 * established. */
typedef struct CardSlotWindow {
    /* 0x000 */ s32 slot_index;
    /* 0x004 */ struct ObjectNodeHeader *owner;
    /* 0x008 */ SpritePartTexture title_glyphs[13]; /* saved name, or the empty-slot message */
    /* 0x0A4 */ SpritePartTexture dungeon_label_glyphs[8];
    /* 0x104 */ SpritePartTexture tower_count_glyphs[4];
    /* 0x134 */ u8 wide_panel[0x78];       /* card_boot_set_centered_rectangle_b(..., 0x80, 0x18) */
    /* 0x1AC */ u8 small_panel[0x78];      /* card_boot_set_centered_rectangle_b(..., 0x2A, 0x14) */
    /* 0x224 */ MenuDisplayBlock frame_block;
    /* 0x234 */ DisplayPositionWords frame_vector;
    /* 0x240 */ DisplayPositionWords vector;
    /* 0x24C */ CardChoiceDisplayNode frame; /* the node header's sprite, with the chain head at +0x0C */
    /* 0x25C */ CardChoiceDisplayNode *pointers[10];
    /* 0x284 */ CardChoiceDisplayNode nodes[10];
    /* 0x324 */ MenuDisplayBlock blocks[10];
} CardSlotWindow;

/* CardSlotWindow.pointers selects the parts of one slot window. */
enum BootSlotEntry {
    BOOT_SLOT_TITLE = 1, /* Show the saved name or the empty slot message */
    BOOT_SLOT_TOWER_COUNT = 4, /* Show how many times the tower was entered */
    BOOT_SLOT_GRAPHIC = 5, /* Draw the occupied or empty slot graphic */
    BOOT_SLOT_DUNGEON_GRAPHIC = 6, /* Add the extra graphic for a dungeon save */
    BOOT_SLOT_WIDE_PANEL = 7, /* Draw the wide panel behind the slot information */
    BOOT_SLOT_SMALL_PANEL = 8, /* Draw the small panel for the dungeon label */
    BOOT_SLOT_MARKER = 9, /* Mark the selected slot or the source of a copy */
};

typedef struct CardSlotWindowNode {
    ObjectNodeHeader header;
    CardSlotWindow body;
} CardSlotWindowNode;
extern CardSlotWindowNode card_boot_slot_window_nodes[];

void card_boot_initialize_slot_window(CardSlotWindow *window, struct ObjectNodeHeader *owner, s32 slot_index);
void init_card_slot_list_nodes(CardSlotWindow *window, s32 count);

struct ObjectNodeHeader *card_boot_create_or_reset_slot_details(struct ObjectNodeHeader *parent, s32 selected_slot,
                                                                s32 mode);
#endif
