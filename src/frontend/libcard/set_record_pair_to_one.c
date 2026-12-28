#include "common.h"
#include "frontend/libcard.h"


/* Sets both record fields to one. */
void card_boot_focus_slot_list(CardSlotMenuState *menu) {
    menu->slot_focus = 1;
    menu->unk_4C = 1;
}
