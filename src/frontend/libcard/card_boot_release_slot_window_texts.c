#include "common.h"
#include "frontend/libcard.h"
#include "frontend/libcard/slot_list.h"
#include "slus.h"

/* Pass the texts of entries 1 to 3 to the empty release hook and clear the draw commands of entries 1 to 4. */
void card_boot_release_slot_window_texts(CardSlotWindow *window) {
    s32 entry_index;

    for (entry_index = 0; entry_index < 3; entry_index++) {
        noop_release_notification(window->pointers[entry_index + BOOT_SLOT_TITLE]->draw_commands);
        window->pointers[entry_index + BOOT_SLOT_TITLE]->draw_commands = NULL;
    }
    window->pointers[BOOT_SLOT_TOWER_COUNT]->draw_commands = NULL;
}
