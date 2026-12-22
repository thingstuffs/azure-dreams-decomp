#include "common.h"
#include "frontend/libcard.h"


/* Sets both record fields to one. */
void set_record_pair_to_one(CardSlotMenuState *menu) {
    menu->slot_focus = 1;
    menu->unk_4C = 1;
}
