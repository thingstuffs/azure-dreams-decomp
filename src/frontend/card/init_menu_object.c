#include "shared/object_node.h"
#include "frontend/card/message_display.h"
#include "common.h"
#include "main/data.h"
#include "frontend/card/message.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card.h"

/* Initialize the object from its table entry and select its callback. */
void init_menu_object(CardDevDialogDisplay *dialog, struct ObjectPosition *unused_position, MenuDisplayNode *unused_template) {
    void *callback;

    card_boot_build_four_layout_command_groups(dialog->command_buffer, dialog);
    card_boot_position_four_display_items(dialog);
    dialog->selection = card_dev_dialog_layouts[dialog->layout_index * 4 + 3];
    layout_last_row_item(dialog);
    callback = card_boot_handle_menu_actions_and_repeat;
    if (dialog->mode == 2) {
        callback = clear_global_if_value_zero;
    }
    NODE_HEADER(dialog)->update_callback = callback;
}
