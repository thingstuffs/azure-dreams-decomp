#include "frontend/card/slot_details.h"
#include "town/devkit/memory_task.h"
#include "frontend/card/save_slot.h"
#include "town/devkit.h"
#include "frontend/card.h"

/*
 * Builds selected-slot details for a nonzero cached card header, or the memory-task text for an
 * empty header.
 */
void card_build_slot_or_empty_text(CardDevSlotDetails *panel) {
    if (card_slot_header_cache[panel->selected_slot].marker) {
        card_build_selected_slot_details(panel);
    } else {
        card_dev_build_remaining_saves_text(panel);
    }
}
