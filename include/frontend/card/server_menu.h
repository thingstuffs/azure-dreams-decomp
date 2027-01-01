#ifndef FRONTEND_CARD_SERVER_MENU_H
#define FRONTEND_CARD_SERVER_MENU_H
/* Menu entry tables of the devkit card server's objects (the card UI's init_menu_entry_pointers fills the same
 * shape in CardDevDialogDisplay). */
#include "frontend/libcard/display_node.h"

typedef struct CardDevMenuEntry {
    CardMenuDisplayNode display;
    s32 *settings;
    struct MenuDisplayNode *next; /* next entry of the linked chain (func_80047358); the frame entry's holds the chain head */
} CardDevMenuEntry;

typedef MenuDisplayBlock CardDevMenuPrimitive;

/* The devkit save destination screen creates this four-entry heading. Its factory clears 0x180 bytes on reuse and
 * fills the pointer table at +0xF0. */
typedef struct CardDevMenu4Prefix {
    struct CardDevSaveDestinationNode *owner;
    u8 first_payload[0x78];
    u8 heading_glyphs[0x3C];
    MenuDisplayBlock frame_block;
    s32 frame_position[3];
    s32 settings[3];
    CardDevMenuEntry frame;
    CardDevMenuEntry *entries[4];
} CardDevMenu4Prefix;

typedef struct CardDevMenu4 {
    CardDevMenu4Prefix prefix;
    CardDevMenuEntry entry_blocks[4];
    CardDevMenuPrimitive primitives[4];
} CardDevMenu4;

void card_dev_init_sme_menu_entries(CardDevMenu4 *menu, s32 entry_count);

/* Each slot occupies 0x360 bytes including its 0x20-byte node header.
 * The factory clears this body and initializes its ten entries and blocks. */
typedef struct CardDevMenu10 {
    s32 slot_index;
    struct ObjectNodeHeader *owner;
    u8 title_text[0x48];
    u8 label_text[0x0C];
    u8 saved_mode_label_glyphs[0x24];
    u8 tower_count_glyphs[0x30];
    u8 slot_packets[0x78];
    u8 saved_mode_panel_packets[0x78];
    MenuDisplayBlock frame_block;
    s32 frame_position[3];
    s32 settings[3];
    CardDevMenuEntry frame;
    CardDevMenuEntry *entries[10];
    CardDevMenuEntry entry_blocks[10];
    CardDevMenuPrimitive primitives[10];
} CardDevMenu10;

/* CardDevMenu10.entries selects the parts of one slot window. */
enum DevSlotEntry {
    DEV_SLOT_TITLE = 1, /* Show the saved name or the empty slot message */
    DEV_SLOT_DUNGEON_LABEL = 3, /* Label a save made in the dungeon */
    DEV_SLOT_TOWER_COUNT = 4, /* Show how many times the tower was entered */
    DEV_SLOT_GRAPHIC = 5, /* Draw the occupied or empty slot graphic */
    DEV_SLOT_DUNGEON_GRAPHIC = 6, /* Add the extra graphic for a dungeon save */
    DEV_SLOT_WIDE_PANEL = 7, /* Draw the wide panel behind the slot information */
    DEV_SLOT_SMALL_PANEL = 8, /* Draw the small panel for the dungeon label */
    DEV_SLOT_MARKER = 9, /* Mark the selected slot or the source of a copy */
};

void card_dev_init_slot_window_menu_entries(CardDevMenu10 *menu, s32 entry_count);

/* One 12-byte entry of a card-grid row in the devkit server. */
typedef struct CardDevRowEntry {
    u8 bytes[12];
} CardDevRowEntry;

void card_dev_highlight_dialog_text_range(CardDevRowEntry *entries, s32 first, s32 count);

#endif
