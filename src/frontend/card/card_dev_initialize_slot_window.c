#include "common.h"
#include "frontend/card/slot_marker.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"

/*
 * Devkit version of card_boot_initialize_slot_window: stores the slot index and owner, builds the frame and lays out
 * the slot's entries.
 */
void card_dev_initialize_slot_window(CardDevMenu10 *window, struct ObjectNodeHeader *owner, s32 slot_index) {
    card_dev_set_slot_index_and_owner(window, owner, slot_index);
    card_dev_init_row_view(&window->frame, &window->frame_block, window->frame_position, slot_index);
    layout_slot_window_entries(window);
}
