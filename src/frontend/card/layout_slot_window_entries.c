#include "frontend/libcard.h"
#include "common.h"
#include "frontend/card/slot_marker.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/save_slot.h"

/* Sizes the slot and option areas and lays out the title for an empty slot. For an occupied slot, lays out its
 * details and adds options if saved_mode is nonzero. */
void layout_slot_window_entries(CardDevMenu10 *window) {
    card_dev_set_centered_rectangle_b(window->slot_packets, 0x80, 0x18);
    card_dev_set_centered_rectangle_b(window->saved_mode_panel_packets, 0x2C, 0x14);

    if (card_slot_header_cache[window->slot_index].marker != 0) {
        card_dev_layout_occupied_slot_entries(window);
        if (card_slot_header_cache[window->slot_index].saved_mode.dev_dungeon_save_marker != 0) {
            card_dev_layout_dungeon_save_badge(window);
            return;
        }
    } else {
        card_dev_layout_title_entries(window);
    }
}
