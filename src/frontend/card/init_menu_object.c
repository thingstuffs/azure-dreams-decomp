#include "shared/object_node.h"
#include "frontend/card/message_display.h"
#include "common.h"
#include "main/data.h"
#include "frontend/card/message.h"
#include "frontend/card/server_aliases.h"

/* Initialize the object from its table entry and select its callback. */
void init_menu_object(CardDevDialogDisplay *dialog, struct ObjectPosition *unused_position, MenuDisplayNode *unused_template) {
    void *callback;
    s32 table_offset;

    card_boot_build_four_layout_command_groups(dialog->command_buffer, dialog);
    card_boot_position_four_display_items(dialog);
    table_offset = dialog->layout_index * 4;
    dialog->selection = card_dev_dialog_layouts[table_offset + 3];
    resolve_apply(dialog);
    callback = card_boot_handle_menu_actions_and_repeat;
    if (dialog->mode == 2) {
        callback = call_handler_with_zero_if_field_is_zero;
    }
    NODE_HEADER(dialog)->update_callback = callback;
}
