#include "frontend/card/slot_details.h"
#include "common.h"
#include "frontend/card/server_imports.h"

/* Passes the draw commands of the three texts to card_server_noop_release_notification and clears them, then clears
 * those of the details and icons. */
void card_dev_clear_slot_detail_draw_commands(CardDevSlotDetails *details) {
    s32 i;

    for (i = 0; i < 3; i++) {
        card_server_noop_release_notification(details->entries[CARD_DETAIL_TITLE + i]->display.draw_commands);
        details->entries[CARD_DETAIL_TITLE + i]->display.draw_commands = NULL;
    }
    for (i = 0; i < 4; i++) {
        details->entries[CARD_DETAIL_MONEY + i]->display.draw_commands = NULL;
    }
    for (i = 0; i < 10; i++) {
        details->entries[CARD_DETAIL_FIRST_ICON + i]->display.draw_commands = NULL;
    }
}
