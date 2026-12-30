#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_menu.h"
#include "frontend/card/server_imports.h"

/* Release the text drawing commands for slot window entries 1 through 3 and clear their pointers. Clear entry 4's
 * pointer without releasing it. */
void card_dev_release_slot_window_texts(CardDevMenu10 *window) {
    s32 i;

    for (i = 0; i < 3; i++) {
        func_80051FBC(window->entries[i + 1]->display.draw_commands);
        window->entries[i + 1]->display.draw_commands = NULL;
    }
    window->entries[DEV_SLOT_TOWER_COUNT]->display.draw_commands = NULL;
}
