#include "common.h"
#include "frontend/libcard/command_panel.h"
#include "frontend/libcard/message.h"
#include "slus.h"

/* Releases the text of the command panel's first three label nodes. */
void card_boot_release_command_panel_text(CardCommandPanelBody *panel) {
    s32 entry_index;

    for (entry_index = 0; entry_index < 3; entry_index++) {
        noop_release_notification(panel->entries[CARD_COMMAND_LABELS + entry_index]->draw_commands);
    }
}
