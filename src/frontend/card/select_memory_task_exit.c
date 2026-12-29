#include "frontend/card/slot_details.h"
#include "frontend/card/save_slot.h"
#include "common.h"
#include "frontend/card.h"
#include "town/devkit/memory_task.h"

/* Build details for an occupied slot. For an empty slot, show how many saves still fit or warn when fewer than three
 * blocks remain.
 */
void card_build_slot_or_empty_text(CardDevSlotDetails *panel) {
    if (card_slot_header_cache[panel->selected_slot].marker) {
        card_build_selected_slot_details(panel);
    } else {
        card_dev_build_remaining_saves_text(panel);
    }
}
