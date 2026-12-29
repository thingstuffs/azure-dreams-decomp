#include "common.h"
#include "frontend/libcard/command_panel.h"
#include "frontend/libcard/message.h"
#include "slus.h"

/* Passes the three command labels' texts to noop_release_notification, which does nothing. */
void card_boot_release_command_panel_text(CardCommandPanelBody *panel) {
    s32 entry_index;

    for (entry_index = 0; entry_index < CARD_COMMAND_ROWS; entry_index++) {
        noop_release_notification(panel->entries[CARD_COMMAND_LABELS + entry_index]->draw_commands);
    }
}
