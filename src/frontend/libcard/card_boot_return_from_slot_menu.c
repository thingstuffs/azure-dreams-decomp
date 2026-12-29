#include "common.h"
#include "frontend/libcard.h"

/* Processes the object header and passes its stored value to init_card_boot_request_object. */
void card_boot_return_from_slot_menu(CardSlotMenuState *menu) {
    card_boot_destroy_slot_selection_menu(NODE_HEADER(menu));
    init_card_boot_request_object(menu->request, 0);
}
