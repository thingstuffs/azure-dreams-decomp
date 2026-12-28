#include "common.h"
#include "shared/game_work.h"
#include "town/menu.h"
#include "town/menu/catalog.h"
#include "town/data.h"
#include "slus.h"
#include "town/menu/catalog_detail_data.h"
#include "dungeon/menu.h"
#include "shared/pad_state.h"

/* Handles selection navigation, scrolling, transitions, and the idle toggle timer. */
void handle_catalog_detail_input(CatalogDisplay *display)
{
    u32 buttons;
    s32 max_scroll;
    u8 current_index;
    u8 previous_index;
    u8 side_choice;

    if (g_game_work.pressed_buttons & PAD_CIRCLE) {
        SD_Call(0x702);
        reset_catalog_scroll_indicators(display);
        display->phase = CATALOG_BACK_TO_GRID;
        display->transition_frame = 1;
        display->transition_duration = 0x19;
        return;
    }

    buttons = g_game_work.buttons;
    if (buttons & PAD_UP) {
        u8 *selection = catalog_detail_scroll_state;

        if (selection[9] >= 4) {
            display->phase = CATALOG_SCROLL_UP;
            selection[9] -= 4;
        } else {
            selection[9] = 0;
        }
        reset_catalog_scroll_indicators(display);
        update_catalog_scroll_availability(display);
        return;
    }

    if (buttons & PAD_DOWN) {
        u8 *selection;

        max_scroll = (catalog_detail_texts[display->selected_entry].count - 3) << 4;
        selection = catalog_detail_scroll_state;
        if (((max_scroll & 0xF0) - 4) >= selection[9]) {
            display->phase = CATALOG_SCROLL_DOWN;
            selection[9] += 4;
        } else {
            selection[9] = max_scroll;
        }
        reset_catalog_scroll_indicators(display);
        update_catalog_scroll_availability(display);
        return;
    }

    if (buttons & PAD_LEFT) {
        u8 index_count = 0x32;
        display->previous_entry = display->selected_entry;
        do {
            if (display->selected_entry == 0) {
                display->selected_entry = index_count;
            }
            display->selected_entry--;
        } while (!(is_catalog_entry_available(display->selected_entry) & 0xFF) &&
            display->selected_entry != display->previous_entry);

        if (display->selected_entry == 0x31) {
            display->column_index = 1;
            display->row_index = 0;
            display->page_index = display->selected_entry >> 4;
        } else {
            u32 packed_index;
            u32 index_bits;

            packed_index = display->selected_entry;
            index_bits = packed_index;
            packed_index >>= 4;
            index_bits >>= 3;
            display->page_index = packed_index;
            display->column_index = index_bits & 1;
            display->row_index = display->selected_entry & 7;
        }

        current_index = display->selected_entry;
        previous_index = display->previous_entry;
        if (current_index < previous_index) {
            SD_Call(0x702);
            reset_catalog_scroll_indicators(display);
            display->active_detail_slot ^= 1;
            select_active_and_alternate_catalog_values(display);
            side_choice = display->loaded_detail_entries[display->active_detail_slot];
            if (side_choice != display->selected_entry) {
                display->phase = CATALOG_LOAD_NEIGHBOUR;
                return;
            }
            display->phase = CATALOG_PREVIOUS_DETAIL;
            display->transition_frame = 1;
            display->transition_duration = 0x19;
            return;
        }
        if (previous_index < current_index) {
            SD_Call(0x702);
            reset_catalog_scroll_indicators(display);
            display->active_detail_slot ^= 1;
            select_active_and_alternate_catalog_values(display);
            if (display->loaded_detail_entries[display->active_detail_slot] == display->selected_entry) {
                display->phase = CATALOG_NEXT_DETAIL;
                display->transition_frame = 1;
                display->transition_duration = 0x19;
                return;
            }
            display->phase = CATALOG_LOAD_NEIGHBOUR;
        }
        return;
    }

    if (buttons & PAD_RIGHT) {
        s32 wrap_limit = 0x32;
        display->previous_entry = display->selected_entry;
        do {
            if ((++display->selected_entry & 0xFF) == wrap_limit) {
                display->selected_entry = 0;
            }
        } while (!(is_catalog_entry_available(display->selected_entry) & 0xFF) &&
            display->selected_entry != display->previous_entry);

        if (display->selected_entry == 0x31) {
            display->column_index = 1;
            display->row_index = 0;
            display->page_index = display->selected_entry >> 4;
        } else {
            u32 packed_index;
            u32 index_bits;

            packed_index = display->selected_entry;
            index_bits = packed_index;
            packed_index >>= 4;
            index_bits >>= 3;
            display->page_index = packed_index;
            display->column_index = index_bits & 1;
            display->row_index = display->selected_entry & 7;
        }

        current_index = display->selected_entry;
        previous_index = display->previous_entry;
        if (current_index < previous_index) {
            SD_Call(0x702);
            reset_catalog_scroll_indicators(display);
            display->active_detail_slot ^= 1;
            select_active_and_alternate_catalog_values(display);
            if (display->loaded_detail_entries[display->active_detail_slot] != display->selected_entry) {
                display->phase = CATALOG_LOAD_NEIGHBOUR;
                return;
            }
            display->phase = CATALOG_PREVIOUS_DETAIL;
            display->transition_frame = 1;
            display->transition_duration = 0x19;
            return;
        }
        if (previous_index < current_index) {
            SD_Call(0x702);
            reset_catalog_scroll_indicators(display);
            display->active_detail_slot ^= 1;
            select_active_and_alternate_catalog_values(display);
            if (display->loaded_detail_entries[display->active_detail_slot] == display->selected_entry) {
                display->phase = CATALOG_NEXT_DETAIL;
                display->transition_frame = 1;
                display->transition_duration = 0x19;
                return;
            }
            display->phase = CATALOG_LOAD_NEIGHBOUR;
        }
        return;
    }

    display->scroll_blink_timer++;
    if (display->scroll_blink_timer >= 8) {
        display->scroll_blink_timer = 0;
        display->scroll_indicator_visible ^= 1;
    }

    update_catalog_scroll_availability(display);

}
