#ifndef FRONTEND_CARD_COMMAND_PANEL_H
#define FRONTEND_CARD_COMMAND_PANEL_H
#include "common.h"
#include "frontend/card/server_menu.h"

/* The factory builds a marker, a resource and four groups of four rows. */
enum {
    CARD_OPTION_MARKER = 0,
    CARD_OPTION_RESOURCE = 1,
    CARD_OPTION_LEFT = 2,
    CARD_OPTION_RIGHT = 6,
    CARD_OPTION_MIDDLE = 10,
    CARD_OPTION_LOWER = 14,
    CARD_OPTION_ENTRIES = 18
};

/* CARD_DEV's four-row panel has a distinct pointer-table layout. */
typedef struct CardDevCommandPanel {
    struct ObjectNodeHeader *owner;
    u8 highlight_packets[0x78];
    u8 row_offsets[4];
    s32 frames;
    s32 frame;
    s32 target_row;
    s32 start_row;
    u8 labels[4][0x3C];
    MenuDisplayBlock primary;
    DisplayPositionWords secondary;
    s32 settings[3];
    MenuDisplayNode template_node;
    CardMenuDisplayNode *entries[CARD_OPTION_ENTRIES];
    CardDevMenuEntry entry_blocks[CARD_OPTION_ENTRIES];
    MenuDisplayBlock primitives[CARD_OPTION_ENTRIES];
} CardDevCommandPanel;

void card_dev_init_options_menu_entries(CardDevCommandPanel *state, s32 entry_count);

#endif
