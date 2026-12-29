#include "frontend/libcard/message_dialog.h"
#include "frontend/libcard/display_node.h"
#include "common.h"

#include "frontend/libcard/message.h"

/* Set the linked coordinates to (160, 120) and bind the object's data. */
void card_boot_center_message_dialog_display(CardMessageDialogBody *dialog) {
    CardChoiceDisplayNode *window_entry;

    window_entry = dialog->entries[5];
    window_entry->block->fields.x = 0xA0;
    window_entry->block->fields.y = 0x78;
    window_entry->draw_commands = dialog->window_packets;
}
