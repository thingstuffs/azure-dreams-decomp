#include "common.h"
#include "frontend/card/command_panel.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/command_panel.h"

/* Release the draw handle in each of the last four text entries. */
void card_dev_release_command_panel_text(CardDevCommandPanel *panel) {
    s32 i;

    for (i = 0; i < CARD_OPTION_COUNT; i++) {
        func_80051FBC(panel->entries[CARD_OPTION_LABELS + i]->draw_commands);
    }
}
