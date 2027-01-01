#include "common.h"

#include "frontend/libcard/interfaces.h"
#include "frontend/card.h"
#include "frontend/libcard.h"

/* Refresh the slot menu: mark the selected slot, showing its marker only while the slots have focus (else move the
 * command row), and update the details. */
void card_boot_refresh_five_slot_selection(CardSlotMenuState *menu) {
    s32 highlight;
    s32 i;

    if (menu->slot_focus == CARD_FOCUS_SLOTS) {
        highlight = 1;
    } else {
        card_boot_start_command_selection_transition(menu->command_panel, menu->selected_command);
        highlight = 0;
    }
    for (i = 0; i < CARD_SLOT_COUNT; i++) {
        if (i == menu->selected_slot) {
            card_boot_set_slot_selection_marker(menu->slots[i], highlight);
        } else {
            card_boot_clear_slot_selection_marker(menu->slots[i]);
        }
    }
    card_boot_set_slot_details_selection(menu->slot_details, menu->selected_slot, menu->selected_command);
}
