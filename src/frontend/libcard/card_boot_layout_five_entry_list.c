#include "frontend/libcard/message_dialog.h"
#include "common.h"
#include "frontend/libcard/interfaces.h"
#include "engine/audio/sequence.h"
#include "frontend/libcard.h"
#include "engine/text.h"

/* Positions five entries in a vertical list and initializes their values from the selected table. */
void card_boot_layout_five_entry_list(CardMessageDialogBody *dialog) {
    s32 entry_index;
    CardChoiceDisplayNode *entry;

    for (entry_index = 0; entry_index < 5; entry_index++) {
        entry = dialog->entries[entry_index];
        entry->block->fields.x = 292 - (dialog->width / 2);
        entry->block->fields.y = entry_index * 17 - (dialog->height / 2) + 252;
        entry->draw_commands =
            decode_fullwidth_text(dialog->text_buffers[entry_index],
                                  card_menu_entry_values[dialog->entry_index].lines[entry_index], GLYPH_LABEL_STYLE);
    }
}
