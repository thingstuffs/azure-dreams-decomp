#include "common.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"
#include "slus.h"

/*
 * Clears the draw commands of slot details entries 4 to 20, passing those of entries 4 to 6 to
 * noop_release_notification first.
 */
void card_boot_clear_slot_detail_draw_commands(CardBootSlotDetails *panel) {
    s32 slot_index;

    for (slot_index = 0; slot_index < 3; slot_index++) {
        noop_release_notification(panel->pointers[CARD_DETAIL_TITLE + slot_index]->draw_commands);
        panel->pointers[CARD_DETAIL_TITLE + slot_index]->draw_commands = NULL;
    }

    slot_index = 0;
    for (; slot_index < 4; slot_index++) {
        panel->pointers[CARD_DETAIL_MONEY + slot_index]->draw_commands = NULL;
    }

    slot_index = 0;
    for (; slot_index < 0xA; slot_index++) {
        panel->pointers[CARD_DETAIL_FIRST_ICON + slot_index]->draw_commands = NULL;
    }
}
