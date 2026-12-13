#ifndef TOWN_MENU_CATALOG_H
#define TOWN_MENU_CATALOG_H

/* The two catalog cursor handlers dispatch these phases from object +4.
 * They populate the entry number, hide the cursor, then position it. */
enum CatalogCursorPhase {
    CATALOG_CURSOR_NUMBER = 1,
    CATALOG_CURSOR_HIDE = 2,
    CATALOG_CURSOR_POSITION = 3,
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
    u16 transition_frame;
    s16 transition_duration;
    u16 scroll_blink_timer;
    u8 phase; /* catalog dispatch phase, stored through both byte views */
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
    /* Detail input indexes either of the adjacent selection bytes. */
    u8 choices[2];
    u8 pad_19[7];
    /* 0x20 */ MenuDisplayBlock block;
    /* 0x30 */ ItemMenuDisplayPosition vector;
    u8 pad_3C[0xC];
    /* 0x48 */ CatalogViewLinks links;
    struct ItemMenuPart *last_node;
    /* Both views describe the same 98-pointer table. Slot 97 is the cursor. */
    union {
        struct ItemMenuPart **nodes;
        struct CatalogNodeSlots *table;
    } parts;
    /* 0x5C */ u16 *allocations[1]; /* first slot of the null-terminated release list */
} CatalogDisplay;

void initialize_catalog_view_records(CatalogViewLinks *header, MenuDisplayBlock *primary_record,
                                     ItemMenuDisplayPosition *secondary_record);
void handle_catalog_grid_input(CatalogDisplay *display);
void finish_catalog_grid_transition(CatalogDisplay *display);
void close_catalog_and_restore_textures(CatalogDisplay *display);
void interpolate_catalog_grid_cursor(CatalogDisplay *display);
void select_paired_value_tables(CatalogDisplay *selection);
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
void draw_cached_catalog_text(u8 *text, s16 x, s16 y);
void draw_vram_glyph_text(u8 *text, s16 x, s16 y);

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

#endif
