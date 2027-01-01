#include "frontend/card/slot_details.h"
#include "common.h"
#include "frontend/card.h"
#include "town/devkit/memory_task.h"

/* Make the card information panel, if it exists, show the given slot: clear its contents and build the saved or empty
 * slot details. */
void card_info_set_value_and_refresh(ObjectNodeHeader *object, s32 selected_slot) {
    CardDevSlotDetails *panel;

    if (object != NULL) {
        panel = NODE_BODY(object);
        panel->selected_slot = selected_slot;
        card_dev_clear_slot_detail_draw_commands(panel);
        card_build_slot_or_empty_text(panel);
    }
}
