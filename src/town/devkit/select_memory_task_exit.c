#include "frontend/card/slot_details.h"
#include "town/devkit/memory_task.h"
#include "frontend/card/save_slot.h"
#include "town/devkit.h"
#include "frontend/card.h"

/*
 * Builds selected-slot details for a nonzero cached card header, or the memory-task text for an
 * empty header.
 */
void select_memory_task_exit(CardDevSlotDetails *panel) {
    if (card_slot_header_cache[panel->selected_slot].marker) {
        card_build_selected_slot_details(panel);
    } else {
        build_memory_task_text(panel);
    }
}
