#include "common.h"
#include "frontend/libcard.h"
#include "frontend/libcard/slot_list.h"
#include "slus.h"

/* Pass the texts of entries 1 to 3 to the empty release hook and clear the draw commands of entries 1 to 4. */
void card_boot_release_slot_window_texts(CardSlotWindow *window) {
    s32 slotIndex;

    for (slotIndex = 0; slotIndex < 3; slotIndex++) {
        noop_release_notification(window->pointers[slotIndex + BOOT_SLOT_TITLE]->draw_commands);
        window->pointers[slotIndex + BOOT_SLOT_TITLE]->draw_commands = 0;
    }
    window->pointers[BOOT_SLOT_TOWER_COUNT]->draw_commands = 0;
}
