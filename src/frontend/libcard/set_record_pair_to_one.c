#include "common.h"
#include "frontend/libcard.h"
#include "frontend/card/save_operation.h"


/* Move input focus from the commands to the five save slots and set unk_4C to 1. */
void card_boot_focus_slot_list(CardSlotMenuState *menu) {
    menu->slot_focus = CARD_FOCUS_SLOTS;
    menu->unk_4C = 1;
}
