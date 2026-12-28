#include "common.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"



/* Stores the selected slot and mode in the slot details and shows them anew. */
void card_boot_set_slot_details_selection(ObjectNodeHeader *object, s32 value_7c, s32 value_80) {
    CardBootSlotDetails *object_data;

    if (object != 0) {
        object_data = NODE_BODY(object);
        object_data->selected_slot = value_7c;
        object_data->mode = value_80;
        card_boot_clear_slot_words(object_data);
        card_boot_refresh_slot_details(object_data);
    }
}
