#include "common.h"
#include "town/menu/catalog.h"
#include "town/menu.h"
#include "town/menu/animation.h"
#include "town/menu/state.h"
#include "dungeon/menu.h"

/* Initialize state defaults and run the associated setup routines. */
void initialize_catalog_state(CatalogDisplay *display) {
    display->transition_frame = 0;
    display->transition_duration = 0;
    display->scroll_blink_timer = 0;
    display->phase = CATALOG_GRID_BEGIN;
    display->texture_load_phase = 0;
    display->scroll_indicator_visible = 1;
    display->texture_load_done = 0;
    display->scroll_direction_mask = 0;
    display->page_index = 0;
    display->column_index = 0;
    display->row_index = 0;
    display->previous_row_index = 0;
    display->selected_entry = 0;
    display->previous_entry = 0;
    display->active_detail_slot = 0;
    display->choices[0] = 0xFF;
    display->choices[1] = 0xFF;

    if ((is_catalog_entry_available(0x31) & 0xFF) ||
        (is_catalog_entry_available(0x30) & 0xFF)) {
        display->final_page_locked = 0;
    } else {
        display->final_page_locked = 1;
    }

    initialize_catalog_view_records(&display->links, &display->block, &display->vector);
    select_paired_value_tables(display);
    initialize_catalog_slot_records();
    layout_catalog_frame();
    layout_catalog_entry_grid();
    refresh_catalog_entry_grid(display);
}
