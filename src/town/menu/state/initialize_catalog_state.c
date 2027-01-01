#include "common.h"
#include "town/menu/catalog.h"
#include "town/menu.h"
#include "town/menu/animation.h"
#include "town/menu/state.h"
#include "dungeon/menu.h"

/* Reset the catalog to its first page and entry, lock the last page unless entry 49 or 50 (index 48 or 49) is available, and lay out
 * the grid. */
void init_catalog_state(CatalogDisplay *display) {
    display->transition_frame = 0;
    display->transition_duration = 0;
    display->scroll_blink_timer = 0;
    display->phase = CATALOG_GRID_BEGIN;
    display->texture_load_phase = CATALOG_TEXTURE_REQUEST;
    display->scroll_indicator_visible = 1;
    display->texture_load_done = 0;
    display->scroll_direction_mask = CATALOG_SCROLL_NONE;
    display->page_index = CATALOG_FIRST_PAGE;
    display->column_index = CATALOG_LEFT_COLUMN;
    display->row_index = 0;
    display->previous_row_index = 0;
    display->selected_entry = 0;
    display->previous_entry = 0;
    display->active_detail_slot = CATALOG_PICTURE_X576;
    display->loaded_detail_entries[CATALOG_PICTURE_X576] = CATALOG_EMPTY_SLOT;
    display->loaded_detail_entries[CATALOG_PICTURE_X640] = CATALOG_EMPTY_SLOT;

    if ((is_catalog_entry_available(CATALOG_LAST_PAGE_RIGHT) & 0xFF) ||
        (is_catalog_entry_available(CATALOG_LAST_PAGE_LEFT) & 0xFF)) {
        display->final_page_locked = 0;
    } else {
        display->final_page_locked = 1;
    }

    init_catalog_view_records(&display->links, &display->block, &display->vector);
    select_active_and_alternate_catalog_values(display);
    init_catalog_slot_records();
    layout_catalog_frame();
    layout_catalog_entry_grid();
    refresh_catalog_entry_grid(display);
}
