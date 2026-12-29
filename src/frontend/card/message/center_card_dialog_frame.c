#include "common.h"
#include "frontend/card/message_display.h"
#include "frontend/card.h"

/* Set the linked coordinates to (160, 120) and reference the object's embedded data. */
void center_card_dialog_frame(CardDevDialogDisplay *dialog) {
    CardChoiceDisplayNode *item = dialog->entries[4];

    item->block->fields.x = 0xA0;
    item->block->fields.y = 0x78;
    item->draw_commands = dialog->command_buffer;
}
