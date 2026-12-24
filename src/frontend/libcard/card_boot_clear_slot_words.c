#include "common.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"
#include "slus.h"

/*
 * Clears the words referenced by the three-, four-, and ten-entry pointer tables, calling
 * noop_release_notification for the first three entries.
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
