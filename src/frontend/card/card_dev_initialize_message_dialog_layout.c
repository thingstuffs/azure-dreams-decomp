#include "frontend/card/message_display.h"
#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"

/*
 * Devkit version of card_boot_initialize_message_dialog_layout: stores the dialog's owner, layout, mode and result
 * slot, then builds it.
 */
void card_dev_initialize_message_dialog_layout(CardDevDialogDisplay *dialog, struct ObjectNodeHeader *owner, s32 entry_index, s32 value_0c, s32 *result_slot)
{
    set_layout_params(dialog, owner, entry_index, value_0c, result_slot);
    func_80402974(&dialog->template_node, &dialog->template_block, &dialog->template_vector);
    init_dialog_object(dialog);
}
