#include "common.h"
#include "frontend/card/command_panel.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/command_panel.h"

/* Passes the draw commands of the last four text entries to card_server_noop_release_notification. */
void card_dev_release_command_panel_text(CardDevCommandPanel *panel) {
    s32 i;

    for (i = 0; i < CARD_OPTION_COUNT; i++) {
        card_server_noop_release_notification(panel->entries[CARD_OPTION_LABELS + i]->draw_commands);
    }
}
