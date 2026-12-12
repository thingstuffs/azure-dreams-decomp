#include "frontend/libcard/message_dialog.h"
#include "common.h"
#include "frontend/libcard/interfaces.h"
#include "engine/audio/sequence.h"
#include "frontend/libcard.h"

/* Positions five entries in a vertical list and initializes their values from the selected table. */
void card_boot_layout_five_entry_list(CardMessageDialogBody *context)
{
    s32 entry_index;
    CardChoiceDisplayNode *entry;

    for (entry_index = 0; entry_index < 5; entry_index++) {
        entry = context->entries[entry_index];
        entry->block->fields.x = 0x124 - (context->width / 2);
        entry->block->fields.y = entry_index * 0x11 - (context->height / 2) + 0xFC;
        entry->payload.data = decode_fullwidth_text(context->text_buffers[entry_index],
                                     card_menu_entry_values[context->entry_index].words[entry_index], 1);
    }
}
