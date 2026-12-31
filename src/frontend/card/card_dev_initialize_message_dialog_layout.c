#include "frontend/card/message_display.h"
#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"

/*
 * Devkit version of card_boot_initialize_message_dialog_layout: stores the dialog's owner, layout, mode and result
 * slot, then builds it.
 */
void card_dev_initialize_message_dialog_layout(CardDevDialogDisplay *dialog, struct ObjectNodeHeader *owner,
                                               s32 layout_index, s32 mode, s32 *result_slot) {
    set_layout_params(dialog, owner, layout_index, mode, result_slot);
    card_dev_init_view_defaults(&dialog->template_node, &dialog->template_block, &dialog->template_vector);
    init_dialog_object(dialog);
}
