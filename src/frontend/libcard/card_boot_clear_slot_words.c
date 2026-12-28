#include "common.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"
#include "slus.h"

/*
 * Clears the draw commands of slot details entries 4 to 20, passing those of entries 4 to 6 to
 * noop_release_notification first.
 */
void card_boot_clear_slot_words(CardBootSlotDetails *panel) {
    s32 slot_index;

    for (slot_index = 0; slot_index < 3; slot_index++) {
        noop_release_notification(panel->pointers[4 + slot_index]->display.draw_commands);
        panel->pointers[4 + slot_index]->display.draw_commands = 0;
    }

    slot_index = 0;
    for (; slot_index < 4; slot_index++) {
        panel->pointers[7 + slot_index]->display.draw_commands = 0;
    }

    slot_index = 0;
    for (; slot_index < 0xA; slot_index++) {
        panel->pointers[11 + slot_index]->display.draw_commands = 0;
    }
}
