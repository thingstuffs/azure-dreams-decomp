#include "frontend/libcard.h"
#include "common.h"
#include "frontend/card/slot_marker.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/save_slot.h"

/* Sizes the slot and option areas and lays out the title for an empty slot. For an occupied slot, lays out its
 * details and adds options if saved_mode is nonzero. */
void layout_slot_window_entries(CardDevMenu10 *window) {
    func_80403F1C(window->slot_packets, 0x80, 0x18);
    func_80403F1C(window->option_packets, 0x2C, 0x14);

    if (card_slot_header_cache[window->slot_index].marker != 0) {
        card_dev_layout_occupied_slot_entries(window);
        if (card_slot_header_cache[window->slot_index].saved_mode.word != 0) {
            card_dev_layout_option_entries(window);
            return;
        }
    } else {
        card_dev_layout_title_entries(window);
    }
}
