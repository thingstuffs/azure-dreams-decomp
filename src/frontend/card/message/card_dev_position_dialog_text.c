#include "frontend/card/message_display.h"
#include "common.h"
#include "frontend/card/message.h"
#include "frontend/card/server_imports.h"
#include "engine/text.h"

/* Position the dialog's four text rows and bind the draw commands of their text. */
void card_dev_position_dialog_text(CardDevDialogDisplay *dialog) {
    s32 item_index;
    CardChoiceDisplayNode *item;

    for (item_index = 0; item_index < 4; item_index++) {
        item = dialog->entries[item_index];
        item->block->fields.x = 292 - (dialog->width / 2);
        item->block->fields.y = item_index * 17 - (dialog->height / 2) + 252;
        item->draw_commands = card_server_decode_fullwidth_text(
            dialog->text_buffers[item_index],
            card_layout_text_items[dialog->layout_index][item_index],
            CARD_TEXT_NORMAL);
    }
}
