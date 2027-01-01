#include "common.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"

/* Stores the selected slot and mode in the slot details and shows them anew. */
void card_boot_set_slot_details_selection(ObjectNodeHeader *object, s32 selected_slot, s32 mode) {
    CardBootSlotDetails *panel;

    if (object != NULL) {
        panel = NODE_BODY(object);
        panel->selected_slot = selected_slot;
        panel->mode = mode;
        card_boot_clear_slot_detail_draw_commands(panel);
        card_boot_refresh_slot_details(panel);
    }
}
