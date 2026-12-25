#include "common.h"
#include "frontend/card/command_panel.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/command_panel.h"

/* Release the draw handle in each of the last four text entries. */
void card_dev_fade_four_values(CardDevCommandPanel *panel)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        func_80051FBC(panel->entries[14 + i]->draw_commands);
    }
}
