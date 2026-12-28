#include "frontend/card/message_display.h"
#include "common.h"
#include "frontend/card.h"

/* Stores the card message dialog's owner, layout index, mode and result slot. */
void set_layout_params(CardDevDialogDisplay *dialog, struct ObjectNodeHeader *owner, s32 value_08, s32 value_0c, s32 *result_slot) {
    dialog->owner = owner;
    dialog->layout_index = value_08;
    dialog->mode = value_0c;
    dialog->result_slot = result_slot;
}
