#include "common.h"
#include "frontend/libcard/command_panel.h"
#include "frontend/libcard/message.h"
#include "slus.h"

/* Releases the text word of the command panel's first three label nodes. */
void card_boot_release_command_panel_text(CardCommandPanelBody *panel) {
    s32 entry_index;

    entry_index = 0;
    do {
        noop_release_notification(panel->entries[CARD_COMMAND_LABELS + entry_index]->payload.word);
        entry_index += 1;
    } while (entry_index < 3);
}
