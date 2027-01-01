/* Scroll the catalog description, turn to another available entry or return to the grid. */
#include "common.h"
#include "shared/game_work.h"
#include "town/menu.h"
#include "town/menu/catalog.h"
#include "town/data.h"
#include "slus.h"
#include "town/menu/catalog_detail_data.h"
#include "dungeon/menu.h"
#include "shared/pad_state.h"

static __inline__ void set_catalog_grid_position(CatalogDisplay *display) {
    /* The last page has one entry in each column. */
    if (display->selected_entry == CATALOG_LAST_PAGE_RIGHT) {
        display->column_index = CATALOG_RIGHT_COLUMN;
        display->row_index = 0;
        display->page_index = display->selected_entry >> CATALOG_PAGE_SHIFT;
    } else {
        u32 packed_index;
        u32 index_bits;

        packed_index = display->selected_entry;
        index_bits = packed_index;
        packed_index >>= CATALOG_PAGE_SHIFT;
        index_bits >>= CATALOG_COLUMN_SHIFT;
        display->page_index = packed_index;
        display->column_index = index_bits & 1;
        display->row_index = display->selected_entry & CATALOG_ROW_MASK;
    }
}

static __inline__ void switch_catalog_detail_slot(CatalogDisplay *display) {
    SD_Call(AUDIO_CATALOG_PAGE_TURN);
    reset_catalog_scroll_indicators(display);
    display->active_detail_slot ^= 1;
    select_active_and_alternate_catalog_values(display);
}

static __inline__ void start_catalog_slide(CatalogDisplay *display, u8 phase) {
    display->phase = phase;
    display->transition_frame = 1;
    display->transition_duration = 25;
}

static __inline__ void show_catalog_neighbour(CatalogDisplay *display) {
    u8 current_index;
    u8 previous_index;

    current_index = display->selected_entry;
    previous_index = display->previous_entry;
    /* On wraparound the entry numbers still decide which way to slide. */
    if (current_index < previous_index) {
        switch_catalog_detail_slot(display);
        if (display->loaded_detail_entries[display->active_detail_slot] != display->selected_entry) {
            display->phase = CATALOG_LOAD_NEIGHBOUR;
            return;
        }
        start_catalog_slide(display, CATALOG_PREVIOUS_DETAIL);
        return;
    }
    if (previous_index < current_index) {
        switch_catalog_detail_slot(display);
        if (display->loaded_detail_entries[display->active_detail_slot] == display->selected_entry) {
            start_catalog_slide(display, CATALOG_NEXT_DETAIL);
            return;
        }
        display->phase = CATALOG_LOAD_NEIGHBOUR;
    }
}

/* Handles selection navigation, scrolling, transitions, and the idle toggle timer. */
void handle_catalog_detail_input(CatalogDisplay *display) {
    u32 buttons;
    s32 max_scroll;

    if (g_game_work.controller.pressed & PAD_CIRCLE) {
        SD_Call(AUDIO_CATALOG_PAGE_TURN);
        reset_catalog_scroll_indicators(display);
        start_catalog_slide(display, CATALOG_BACK_TO_GRID);
        return;
    }

    buttons = g_game_work.controller.held;
    if (buttons & PAD_UP) {
        u8 *scroll_state = catalog_detail_scroll_state;

        if (scroll_state[9] >= 4) {
            display->phase = CATALOG_SCROLL_UP;
            scroll_state[9] -= 4;
        } else {
            scroll_state[9] = 0;
        }
        reset_catalog_scroll_indicators(display);
        update_catalog_scroll_availability(display);
        return;
    }

    if (buttons & PAD_DOWN) {
        u8 *scroll_state;

        max_scroll = (catalog_detail_texts[display->selected_entry].count - CATALOG_VISIBLE_LINES) << 4;
        scroll_state = catalog_detail_scroll_state;
        if (((max_scroll & 0xF0) - 4) >= scroll_state[9]) {
            display->phase = CATALOG_SCROLL_DOWN;
            scroll_state[9] += 4;
        } else {
            scroll_state[9] = max_scroll;
        }
        reset_catalog_scroll_indicators(display);
        update_catalog_scroll_availability(display);
        return;
    }

    if (buttons & PAD_LEFT) {
        u8 index_count = CATALOG_ENTRY_COUNT;
        display->previous_entry = display->selected_entry;
        do {
            if (display->selected_entry == 0) {
                display->selected_entry = index_count;
            }
            display->selected_entry--;
        } while (!(is_catalog_entry_available(display->selected_entry) & 0xFF) &&
                 display->selected_entry != display->previous_entry);

        set_catalog_grid_position(display);
        show_catalog_neighbour(display);
        return;
    }

    if (buttons & PAD_RIGHT) {
        s32 wrap_limit = CATALOG_ENTRY_COUNT;
        display->previous_entry = display->selected_entry;
        do {
            if ((++display->selected_entry & 0xFF) == wrap_limit) {
                display->selected_entry = 0;
            }
        } while (!(is_catalog_entry_available(display->selected_entry) & 0xFF) &&
                 display->selected_entry != display->previous_entry);

        set_catalog_grid_position(display);
        show_catalog_neighbour(display);
        return;
    }

    display->scroll_blink_timer++;
    if (display->scroll_blink_timer >= 8) {
        display->scroll_blink_timer = 0;
        display->scroll_indicator_visible ^= 1;
    }

    update_catalog_scroll_availability(display);
}
