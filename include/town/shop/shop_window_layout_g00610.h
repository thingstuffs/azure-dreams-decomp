#ifndef TOWN_SHOP_SHOP_WINDOW_LAYOUT_G00610_H
#define TOWN_SHOP_SHOP_WINDOW_LAYOUT_G00610_H
/* Shop window layout declarations. */

#include "common.h"
#include "shared/sprite_part_command.h"
#include "shared/timed_stream.h"
#include "shared/object_node.h"
#include "shared/dungeon_item_entries.h"
#include "shared/item_menu.h"

/* The shop window's display part table: pointers to item-menu display parts (the 16-byte part records
 * whose handler, position block and colour fade_color_to_gray and the layout routines write).
 * Five pointer planes begin at +0x10, +0x24, +0x38, +0x4C and +0x60.
 * The layout routine positions all five rows; the population routine stores
 * each row's lookup result, text handle and item handle through those pointers. */
typedef struct ShopWindowWidgets {
    /* 0x00 */ ItemMenuPart *window;
    /* 0x04 */ ItemMenuPart *header_panel;
    /* 0x08 */ ItemMenuPart *cursor;
    /* 0x0C */ ItemMenuPart *row_highlight;
    /* 0x10 */ ItemMenuPart *rows[5][5];
    /* 0x74 */ ItemMenuPart *left_child;
    /* 0x78 */ ItemMenuPart *right_child;
} ShopWindowWidgets;


/* Shop window state for setup, display layout, item rows and buffer management. */
typedef struct ShopWindow {
    /* 0x00 */ u8 pad_00[4];
    /* 0x04 */ s32 active; /* set to 1 by initialize_shop_window_state */
    /* 0x08 */ s32 selected_entry;
    /* 0x0C */ s32 entry_count;
    /* 0x10 */ s32 page;
    /* 0x14 */ s32 page_limit; /* upper page bound used by update_shop_page_edge_flags */
    /* 0x18 */ s32 price_mode;
    /* 0x1C */ s32 page_edge_flags; /* SHOP_PAGE_IS_ bits */
    /* 0x20 */ ObjectNodeHeader *owner;
    /* 0x24 */ DungeonItemEntry *items; /* five four-byte entries per displayed page */
    /* 0x28 */ FrameState cursor_record; /* cursor stream initialize_shop_window_layout starts on the cursor widget */
    /* 0x34 */ ShopPanelCommands header_record; /* the header panel's command list (build_shop_panel_records) */
    /* 0x94 */ MenuDisplayBlock display; /* the window's display block (initialize_shop_parts; its ramp opens the window) */
    /* 0xA4 */ ItemMenuDisplayPosition position;
    /* 0xB0 */ ItemMenuDisplayPosition vector; /* the parts' shared display vector (allocate_shop_window_widgets) */
    /* 0xBC */ ItemMenuDisplayLinks links; /* the node's sprite part: points at display and position */
    /* 0xCC */ ShopWindowWidgets *widgets; /* the part table: the pool handle allocate_shop_window_widgets stores */
    /* 0xD0 */ void *part_buffers[6]; /* part table, two buffers in each bank and the terminator */
} ShopWindow;

extern SpritePartTexture shop_window_sprite_commands[];
extern FrameNode shop_cursor_template;
extern SpritePartTexture shop_row_highlight_commands[];
extern char shop_price_suffix_text[];
void initialize_shop_parts(ItemMenuDisplayLinks *owner, MenuDisplayBlock *display, ItemMenuDisplayPosition *position);

void initialize_shop_window_layout(ShopWindow *ui);
void initialize_shop_window_state(ShopWindow *window, ObjectNodeHeader *owner, s32 selected_entry, s32 entry_count, s32 page, s32 last_page, DungeonItemEntry *items, s32 price_mode);

/* The first index of ShopWindowWidgets.rows selects the component of each shop row. */
enum ShopRowPart {
    SHOP_ROW_ICON = 0, /* Draw the item category icon */
    SHOP_ROW_SELECTION = 1, /* Show the price mode’s marker for a selected item */
    SHOP_ROW_NAME = 2, /* Display the item label in its text style */
    SHOP_ROW_PRICE = 3, /* Display the formatted buy or sell price and suffix */
    SHOP_ROW_ITEM_DETAILS = 4, /* Show equipment bonuses, curses or a ball’s remaining amount */
};

#endif
