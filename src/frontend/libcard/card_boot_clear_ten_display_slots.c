#include "frontend/libcard/slot_list.h"
#include "common.h"
#include "frontend/libcard.h"

/* Clear the draw commands of the slot window's ten display entries. */
void card_boot_clear_ten_display_slots(CardSlotWindow *window) {
    s32 slot;
    for (slot = 0; slot < 10; slot++) {
        window->pointers[slot]->draw_commands = NULL;
    }
}
