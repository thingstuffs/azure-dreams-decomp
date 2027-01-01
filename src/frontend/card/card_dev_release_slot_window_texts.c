#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_menu.h"
#include "frontend/card/server_imports.h"

/* Passes the draw commands of slot window entries 1 through 3 to card_server_noop_release_notification and clears
 * them; those of entry 4 are only cleared. */
void card_dev_release_slot_window_texts(CardDevMenu10 *window) {
    s32 i;

    for (i = 0; i < 3; i++) {
        card_server_noop_release_notification(window->entries[i + DEV_SLOT_TITLE]->display.draw_commands);
        window->entries[i + DEV_SLOT_TITLE]->display.draw_commands = NULL;
    }
    window->entries[DEV_SLOT_TOWER_COUNT]->display.draw_commands = NULL;
}
