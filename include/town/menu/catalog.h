#ifndef TOWN_MENU_CATALOG_H
#define TOWN_MENU_CATALOG_H

/* The two catalog cursor handlers dispatch these phases from object +4.
 * They populate the entry number, hide the cursor, then position it. */
enum CatalogCursorPhase {
    CATALOG_CURSOR_NUMBER = 1,
    CATALOG_CURSOR_HIDE = 2,
    CATALOG_CURSOR_POSITION = 3,
};

/* CatalogDisplay.phase: the place in the two tables of routines that update_catalog calls. */
enum CatalogPhase {
    CATALOG_GRID_BEGIN = 0,
    CATALOG_GRID = 1,                /* the player moves in the grid of entries */
    CATALOG_GRID_MOVE = 2,           /* the cursor glides to the next row, */
    CATALOG_GRID_MOVE_COLUMN = 3,    /* past the first or last row to the other column, */
    CATALOG_GRID_MOVE_LAST_PAGE = 4, /* between the two entries of the last page */
    CATALOG_LOAD_DETAIL = 5,
    CATALOG_OPEN_DETAIL = 6,
    CATALOG_DETAIL_BEGIN = 7,        /* the table holds enter_catalog_detail_input, but nothing sets this phase */
    CATALOG_DETAIL = 8,              /* the player reads the page of one entry */
    CATALOG_BACK_TO_GRID = 9,
    CATALOG_PREVIOUS_DETAIL = 10,    /* Turn the page about the Y axis to show the neighbouring entry. */
    CATALOG_NEXT_DETAIL = 11,
    CATALOG_LOAD_NEIGHBOUR = 12,     /* first, when its picture is not loaded yet */
    CATALOG_SCROLL_UP = 13,
    CATALOG_SCROLL_DOWN = 14,
    CATALOG_CLOSE = 15               /* the table holds close_catalog_and_restore_textures; nothing sets it either */
};

#include "common.h"

#include "shared/item_menu.h"
#include "shared/menu_display.h"
#include "town/menu/catalog_parts.h"

typedef struct CatalogDisplay {
    struct ObjectNodeHeader *owner;
    s16 transition_frame;
    s16 transition_duration;
    s16 scroll_blink_timer;
    u8 phase; /* enum CatalogPhase */
    u8 texture_load_phase;
    u8 scroll_indicator_visible;
    u8 texture_load_done;
    u8 scroll_direction_mask; /* enum CatalogScrollDirections */
    u8 page_index;
    u8 column_index; /* enum CatalogColumn */
    u8 row_index;
    u8 previous_row_index;
    u8 selected_entry;
    u8 previous_entry;
    u8 final_page_locked;
    u8 active_detail_slot; /* enum CatalogPictureSlot */
    /* The entry whose detail texture each of the two slots holds, 0xFF before any load. */
    u8 loaded_detail_entries[2];
    u8 pad_19[7];
    /* 0x20 */ MenuDisplayBlock block;
    /* 0x30 */ ItemMenuDisplayPosition vector;
    u8 pad_3C[0xC];
    /* 0x48 */ ItemMenuDisplayLinks links; /* node->sprite; the chain starts at the cursor, the last part */
    struct ItemMenuPart **parts; /* the 98-pointer part table (catalog_display_node_slots) */
    /* 0x5C */ void *allocations[1]; /* first slot of the null-terminated release list */
} CatalogDisplay;

/* CatalogDisplay.texture_load_phase controls the asynchronous detail picture read. */
enum CatalogTexturePhase {
    CATALOG_TEXTURE_REQUEST = 0, /* Submit the CD read and queue its completion callback */
    CATALOG_TEXTURE_WAIT = 1, /* Wait for texture_load_done before uploading the palette and picture */
};

enum CatalogScrollDirections {
    CATALOG_SCROLL_NONE = 0x0,
    CATALOG_CAN_SCROLL_UP = 0x1,
    CATALOG_CAN_SCROLL_DOWN = 0x2,
    CATALOG_CAN_SCROLL_BOTH = 0x3,
};

/* CatalogDisplay.page_index selects the displayed group of entries. */
enum CatalogPage {
    CATALOG_FIRST_PAGE = 0, /* Start here and wrap here when moving right past a locked final page */
    CATALOG_LAST_FULL_PAGE = 2, /* Skip the locked final page when wrapping left from the first page */
    CATALOG_FINAL_PAGE = 3, /* Show one entry per column and disable normal row movement */
};

enum CatalogColumn { CATALOG_LEFT_COLUMN = 0, CATALOG_RIGHT_COLUMN = 1 };

/* CatalogDisplay.selected_entry indexes the catalog in display order. */
enum CatalogEntry {
    CATALOG_LAST_PAGE_LEFT = 0x30, /* Select the left entry for every row of the first column on the final page */
    CATALOG_LAST_PAGE_RIGHT = 0x31, /* Select the right entry of the final page and use its special graphic */
    CATALOG_ENTRY_COUNT = 0x32, /* Wrap after the last entry when stepping between available details */
};

enum CatalogPictureSlot { CATALOG_PICTURE_X576 = 0, CATALOG_PICTURE_X640 = 1 };

/* CatalogDisplay.loaded_detail_entries records which picture each cache slot holds. */
#define CATALOG_EMPTY_SLOT 0xFF /* Mark a slot that has no detail texture yet */

void init_catalog_view_records(ItemMenuDisplayLinks *header, MenuDisplayBlock *primary_record,
                               ItemMenuDisplayPosition *secondary_record);
struct ObjectNodeHeader *create_catalog_display_node(struct ObjectNodeHeader *owner);
void handle_catalog_grid_input(CatalogDisplay *display);
void finish_catalog_grid_transition(CatalogDisplay *controller);
void close_catalog_and_restore_textures(CatalogDisplay *display);
void interpolate_catalog_grid_cursor(CatalogDisplay *obj);
void draw_catalog_entry_page(CatalogDisplay *display);
void enter_catalog_grid(CatalogDisplay *controller);
void animate_catalog_grid_to_detail(CatalogDisplay *display);
void animate_catalog_detail_to_grid(CatalogDisplay *display);
void animate_catalog_next_detail(CatalogDisplay *obj);
void animate_catalog_previous_detail(CatalogDisplay *display);
void refresh_catalog_entry_grid(CatalogDisplay *menu);
void refresh_catalog_primary_detail(CatalogDisplay *obj);
void refresh_catalog_secondary_detail(CatalogDisplay *display);
void draw_catalog_primary_detail(CatalogDisplay *entry_state);
void draw_catalog_secondary_detail(CatalogDisplay *display);
void swap_catalog_paired_entries(CatalogDisplay *display);

s32 init_catalog_display_nodes(CatalogDisplay *display);

s16 *build_filtered_catalog_glyph(s32 char_code, s16 *destination);
#include "shared/catalog_text.h"

void load_catalog_adjacent_detail_texture(CatalogDisplay *display);
void load_catalog_detail_texture(CatalogDisplay *display);
void finish_catalog_return_to_grid(CatalogDisplay *controller);
void reset_catalog_grid_input(CatalogDisplay *display);
void scroll_catalog_text_up(CatalogDisplay *controller);
void update_catalog(CatalogDisplay *display);
void update_catalog_scroll_indicators(CatalogDisplay *display);
void refresh_catalog_scroll_indicators(CatalogDisplay *display);
void enter_catalog_detail_input(CatalogDisplay *display);
void finish_catalog_detail_opening(CatalogDisplay *controller);
void finish_catalog_detail_transition(CatalogDisplay *display);
void handle_catalog_detail_input(CatalogDisplay *display);
void reset_catalog_scroll_indicators(CatalogDisplay *controller);

extern void (*catalog_initial_state_callbacks[])(CatalogDisplay *);
extern void (*catalog_callbacks[])(CatalogDisplay *);

extern u8 catalog_page_footer_text[];

/* scroll_catalog_text_down.c */
void scroll_catalog_text_down(struct CatalogDisplay *controller);

/* The packed catalog entry index contains the page, column and row of a full grid. */
enum CatalogEntryBits {
    CATALOG_COLUMN_SHIFT = 3, /* Shift between a column number and its first entry on the page */
    CATALOG_PAGE_SHIFT = 4, /* Shift between a page number and its first entry in the catalog */
    CATALOG_ROW_MASK = 7, /* Keep the row within the eight positions of its column */
};

/* The catalog grid wraps page_index after moving past either end. */
#define CATALOG_PAGE_MASK 3 /* Wrap horizontal page movement using the two page bits */

#endif
