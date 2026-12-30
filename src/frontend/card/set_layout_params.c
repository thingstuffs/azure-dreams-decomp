#include "frontend/card/message_display.h"
#include "common.h"
#include "frontend/card.h"

/* Stores the card message dialog's owner, layout index, mode and result slot. */
void set_layout_params(CardDevDialogDisplay *dialog, struct ObjectNodeHeader *owner, s32 layout_index, s32 mode,
                       s32 *result_slot) {
    dialog->owner = owner;
    dialog->layout_index = layout_index;
    dialog->mode = mode;
    dialog->result_slot = result_slot;
}
