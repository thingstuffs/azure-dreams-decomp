#include "frontend/libcard/slot_list.h"
#include "common.h"
#include "frontend/libcard.h"

/* Clear the ten values referenced by the pointer table at offset 0x25C. */
void card_boot_clear_ten_display_slots(CardSlotWindow *window) {
    s32 slot;
    for (slot = 0; slot < 10; slot++) {
        window->pointers[slot]->draw_commands = 0;
    }
}
