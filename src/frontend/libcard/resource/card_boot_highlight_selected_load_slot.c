#include "common.h"
#include "frontend/card.h"
#include "frontend/libcard.h"
#include "frontend/libcard/resource.h"
#include "frontend/libcard/message.h"

/* Mark only the selected slot and show its details in mode 3. */
void card_boot_highlight_selected_save_slot(CardSaveMenuBody *menu) {
    s32 entry_index;

    for (entry_index = 0; entry_index < CARD_SLOT_COUNT; entry_index++) {
        if (entry_index == menu->selection) {
            card_boot_set_slot_selection_marker(menu->slots[entry_index], 1);
        } else {
            card_boot_clear_slot_selection_marker(menu->slots[entry_index]);
        }
    }
    card_boot_set_slot_details_selection(menu->slot_details, menu->selection, CARD_DETAILS_SAVE);
}
