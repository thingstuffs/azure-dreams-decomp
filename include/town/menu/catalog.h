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
    CATALOG_PREVIOUS_DETAIL = 10,    /* the page of the neighbour slides in */
    CATALOG_NEXT_DETAIL = 11,
    CATALOG_LOAD_NEIGHBOUR = 12,     /* first, when its picture is not loaded yet */
    CATALOG_SCROLL_UP = 13,
    CATALOG_SCROLL_DOWN = 14,
    CATALOG_CLOSE = 15               /* the table holds close_catalog_and_restore_textures; nothing sets it either */
};

#include "common.h"

#include "shared/menu_display.h"
#include "town/menu/catalog_parts.h"

/* Head of the catalog draw chain. The next part is the last_node field
 * immediately after these three words in CatalogDisplay. */
typedef struct CatalogViewLinks {
    s32 draw_commands;
    MenuDisplayBlock *block;
    ItemMenuDisplayPosition *vector;
} CatalogViewLinks;

typedef struct CatalogDisplay {
    struct ObjectNodeHeader *owner;
    s16 transition_frame;
    s16 transition_duration;
    s16 scroll_blink_timer;
    u8 phase; /* enum CatalogPhase */
    u8 texture_load_phase;
    u8 scroll_indicator_visible;
    u8 texture_load_done;
    u8 scroll_direction_mask;
    u8 page_index;
    u8 column_index;
    u8 row_index;
    u8 previous_row_index;
    u8 selected_entry;
    u8 previous_entry;
    u8 final_page_locked;
    u8 active_detail_slot;
    /* The entry whose detail texture each of the two slots holds, 0xFF before any load. */
    u8 loaded_detail_entries[2];
    u8 pad_19[7];
    /* 0x20 */ MenuDisplayBlock block;
    /* 0x30 */ ItemMenuDisplayPosition vector;
    u8 pad_3C[0xC];
    /* 0x48 */ CatalogViewLinks links;
    struct ItemMenuPart *last_node;
    struct ItemMenuPart **parts; /* the 98-pointer part table (catalog_display_node_slots) */
    /* 0x5C */ void *allocations[1]; /* first slot of the null-terminated release list */
} CatalogDisplay;

void initialize_catalog_view_records(CatalogViewLinks *header, MenuDisplayBlock *primary_record,
                                     ItemMenuDisplayPosition *secondary_record);
void handle_catalog_grid_input(CatalogDisplay *display);
void finish_catalog_grid_transition(CatalogDisplay *display);
void close_catalog_and_restore_textures(CatalogDisplay *display);
void interpolate_catalog_grid_cursor(CatalogDisplay *display);
void draw_catalog_entry_page(CatalogDisplay *display);
void enter_catalog_grid(CatalogDisplay *display);
void animate_catalog_grid_to_detail(CatalogDisplay *display);
void animate_catalog_detail_to_grid(CatalogDisplay *display);
void animate_catalog_next_detail(CatalogDisplay *display);
void animate_catalog_previous_detail(CatalogDisplay *display);
void refresh_catalog_entry_grid(CatalogDisplay *menu);
void refresh_catalog_primary_detail(CatalogDisplay *display);
void refresh_catalog_secondary_detail(CatalogDisplay *display);
void draw_catalog_primary_detail(CatalogDisplay *display);
void draw_catalog_secondary_detail(CatalogDisplay *display);
void swap_catalog_paired_entries(CatalogDisplay *display);

s32 initialize_catalog_display_nodes(CatalogDisplay *display);

s16 *build_filtered_catalog_glyph(s32 char_code, s16 *destination);
#include "shared/catalog_text.h"

void load_catalog_adjacent_detail_texture(CatalogDisplay *display);
void load_catalog_detail_texture(CatalogDisplay *display);
void finish_catalog_return_to_grid(CatalogDisplay *display);
void reset_catalog_grid_input(CatalogDisplay *display);
void scroll_catalog_text_up(CatalogDisplay *display);
void update_catalog(CatalogDisplay *display);
void update_catalog_scroll_indicators(CatalogDisplay *display);
void refresh_catalog_scroll_indicators(CatalogDisplay *display);
void enter_catalog_detail_input(CatalogDisplay *display);
void finish_catalog_detail_opening(CatalogDisplay *display);
void finish_catalog_detail_transition(CatalogDisplay *display);
void handle_catalog_detail_input(CatalogDisplay *display);
void reset_catalog_scroll_indicators(CatalogDisplay *display);

extern void (*catalog_initial_state_callbacks[])(CatalogDisplay *);
extern void (*catalog_callbacks[])(CatalogDisplay *);

extern u8 catalog_page_footer_text;

#endif
