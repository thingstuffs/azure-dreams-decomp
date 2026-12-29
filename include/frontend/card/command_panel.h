#ifndef FRONTEND_CARD_COMMAND_PANEL_H
#define FRONTEND_CARD_COMMAND_PANEL_H
#include "common.h"
#include "frontend/card/server_menu.h"

/* The factory builds a heading, a marker and four groups of four rows. */
enum {
    CARD_OPTION_HEADING = 0,
    CARD_OPTION_MARKER = 1,
    CARD_OPTION_LEFT = 2,
    CARD_OPTION_RIGHT = 6,
    CARD_OPTION_HIGHLIGHT = 10,
    CARD_OPTION_LABELS = 14,
    CARD_OPTION_ENTRIES = 18
};

/* The devkit command panel and its cursor use the same number of rows. */
enum CardOptionCount {
    CARD_OPTION_COUNT = 4, /* Wrap the option cursor after the last visible devkit row */
};

/* CARD_DEV's four-row panel has a distinct pointer-table layout. */
typedef struct CardDevCommandPanel {
    struct ObjectNodeHeader *owner;
    u8 highlight_packets[0x78];
    u8 row_offsets[CARD_OPTION_COUNT];
    s32 frames;
    s32 frame;
    s32 target_row;
    s32 start_row;
    u8 labels[CARD_OPTION_COUNT][0x3C];
    MenuDisplayBlock template_block;
    StorageVector template_vector;
    s32 settings[3];
    MenuDisplayNode template_node;
    CardMenuDisplayNode *entries[CARD_OPTION_ENTRIES];
    CardDevMenuEntry entry_blocks[CARD_OPTION_ENTRIES];
    MenuDisplayBlock primitives[CARD_OPTION_ENTRIES];
} CardDevCommandPanel;

void card_dev_init_options_menu_entries(CardDevCommandPanel *panel, s32 entry_count);

#endif
