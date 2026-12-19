#include "frontend/card/slot_details.h"
#include "town/devkit/memory_task.h"
#include "frontend/card/save_slot.h"
#include "town/devkit.h"
#include "frontend/card.h"






/* Select the exit or fallback path using the indexed table entry. */
void select_memory_task_exit(CardDevSlotDetails *owner) {
    if (card_slot_header_cache[owner->selected_slot].fields.marker) {
        card_build_selected_slot_details(owner);
    } else {
        build_memory_task_text(owner);
    }
}
