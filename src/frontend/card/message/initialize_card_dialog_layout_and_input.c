#include "shared/object_node.h"
#include "frontend/card/message_display.h"
#include "common.h"
#include "main/data.h"
#include "frontend/card/message.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card.h"
#include "frontend/libcard/message_dialog.h"

/* Builds the card message dialog with its default choice, then hands over to the button handler, or in mode 2 to a
 * wait for the result slot to clear. */
void init_card_dialog_layout_and_input(CardDevDialogDisplay *dialog, struct ObjectPosition *unused_position,
                                       MenuDisplayNode *unused_template) {
    void (*callback)(CardDevDialogDisplay *);

    card_boot_build_four_layout_command_groups(dialog->command_buffer, dialog);
    card_boot_position_four_display_items(dialog);
    dialog->selection = card_dev_dialog_layouts[dialog->layout_index].default_choice;
    layout_last_row_item(dialog);
    callback = card_boot_handle_menu_actions_and_repeat;
    if (dialog->mode == CARD_DIALOG_PROGRESS) {
        callback = dismiss_card_message_when_result_zero;
    }
    NODE_HEADER(dialog)->update_callback = callback;
}
