#include "common.h"
#include "engine/audio/sequence.h"
#include "frontend/libcard.h"
#include "main/data.h"

/* Writes the command panel's three labels from card_command_panel_label_messages. */
void card_boot_format_command_panel_labels(CardCommandPanelBody *panel) {
    u8 **tableEntry;
    SpritePartTexture *entry_text;
    u8 *label_message;
    s32 entriesProcessed;

    entriesProcessed = 0;
    tableEntry = card_command_panel_label_messages;
    while (entriesProcessed < 3) {
        label_message = *tableEntry;
        tableEntry += 1;
        entry_text = panel->label_text[entriesProcessed];
        entriesProcessed += 1;
        decode_fullwidth_text(entry_text, label_message, 1);
    }
}
