#include "frontend/card/slot_details.h"
#include "common.h"
#include "frontend/card.h"
#include "town/devkit/memory_task.h"

/* Make the card information panel, if it exists, show the given slot: clear its contents and build the saved or empty
 * slot details. */
void card_info_set_value_and_refresh(ObjectNodeHeader *object, s32 selected_slot) {
    CardDevSlotDetails *embedded_data;

    if (object != 0) {
        embedded_data = NODE_BODY(object);
        embedded_data->selected_slot = selected_slot;
        card_dev_release_slot_detail_texts(embedded_data);
        card_build_slot_or_empty_text(embedded_data);
    }
}
