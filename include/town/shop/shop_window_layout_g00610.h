#ifndef TOWN_SHOP_SHOP_WINDOW_LAYOUT_G00610_H
#define TOWN_SHOP_SHOP_WINDOW_LAYOUT_G00610_H
/* Shop window layout declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800B3A28, CL:town/func_800B3C30. */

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
    /* 0x00 */ ItemMenuPart *unk_00;
    /* 0x04 */ ItemMenuPart *record_widget;
    /* 0x08 */ ItemMenuPart *cursor;
    /* 0x0C */ ItemMenuPart *row_highlight;
    /* 0x10 */ ItemMenuPart *rows[5][5];
    /* 0x74 */ ItemMenuPart *left_child;
    /* 0x78 */ ItemMenuPart *right_child;
} ShopWindowWidgets;

/* Shop window state passed by the setup routine to its positioning and row
 * population helpers. Only fields used by those helpers are described here. */
typedef struct ShopWindow {
    /* 0x00 */ u8 pad_00[4];
    /* 0x04 */ s32 active; /* set to 1 by initialize_shop_window_state */
    /* 0x08 */ s32 selected_entry;
    /* 0x0C */ s32 entry_count;
    /* 0x10 */ s32 page;
    /* 0x14 */ s32 page_limit; /* upper page bound used by update_shop_page_edge_flags */
    /* 0x18 */ s32 price_mode;
    /* 0x1C */ s32 page_edge_flags; /* low two bits mark the page bounds */
    /* 0x20 */ ObjectNodeHeader *owner;
    /* 0x24 */ DungeonItemEntry *items; /* five four-byte entries per displayed page */
    /* 0x28 */ FrameState cursor_record; /* cursor stream initialize_shop_window_layout starts on the cursor widget */
    /* 0x34 */ u8 header_record[0x60]; /* the header panel's command list (ShopPanelCommands, build_shop_panel_records) */
    /* 0x94 */ ItemMenuDisplayBlock display; /* the window's display block (initialize_shop_parts; its ramp opens the window) */
    /* 0xA4 */ ItemMenuDisplayPosition position;
    /* 0xB0 */ ItemMenuDisplayPosition vector; /* the parts' shared display vector (load_menu_display_resource) */
    /* 0xBC */ ItemMenuDisplayLinks links; /* the node's sprite part: points at display and position */
    /* 0xC8 */ ItemMenuPart *chain; /* the part chain link_shop_nodes_in_configured_order builds */
    /* 0xCC */ ShopWindowWidgets *widgets; /* the part table: the pool handle load_menu_display_resource stores */
    /* 0xD0 */ s32 part_buffers[6]; /* part table, two buffers in each bank and the terminator */
} ShopWindow;

extern SpritePartTexture shop_window_sprite_commands[];
extern FrameNode shop_cursor_template;
extern SpritePartTexture shop_row_highlight_commands[];
extern s32 D_800B0824[];
extern char shop_price_suffix_text[];
void initialize_shop_parts(ItemMenuDisplayLinks *owner, ItemMenuDisplayBlock *display, ItemMenuDisplayPosition *position);

/* Functions defined in this translation unit. */
void initialize_shop_window_layout(ShopWindow *ui);
void initialize_shop_window_state(ShopWindow *r, ObjectNodeHeader *owner, s32 value_08, s32 value_0c, s32 value_10, s32 value_14, DungeonItemEntry *items, s32 value_18);

#endif
