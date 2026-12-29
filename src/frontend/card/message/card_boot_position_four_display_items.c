#include "frontend/card/message_display.h"
#include "common.h"
#include "frontend/card/message.h"
#include "frontend/card/server_imports.h"
#include "engine/text.h"

/* Position and update four display items using the selected table row. */
void card_boot_position_four_display_items(CardDevDialogDisplay *dialog)
{
    s32 item_index;
    CardChoiceDisplayNode *item;

    for (item_index = 0; item_index < 4; item_index++) {
        item = dialog->entries[item_index];
        item->block->fields.x = 0x124 - (dialog->width / 2);
        item->block->fields.y = item_index * 0x11 - (dialog->height / 2) + 0xFC;
        item->draw_commands = func_80051B50(
            dialog->text_buffers[item_index],
            card_layout_text_items[dialog->layout_index][item_index],
            CARD_TEXT_NORMAL);
    }
}
