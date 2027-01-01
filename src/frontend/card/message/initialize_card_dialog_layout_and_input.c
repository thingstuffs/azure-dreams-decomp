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

    card_dev_build_message_window_packets(dialog->command_buffer, dialog);
    card_dev_position_dialog_text(dialog);
    dialog->selection = card_dev_dialog_layouts[dialog->layout_index].default_choice;
    card_dev_update_message_choice_highlight(dialog);
    callback = card_dev_handle_message_dialog_input;
    if (dialog->mode == CARD_DIALOG_PROGRESS) {
        callback = dismiss_card_message_when_result_zero;
    }
    NODE_HEADER(dialog)->update_callback = callback;
}
