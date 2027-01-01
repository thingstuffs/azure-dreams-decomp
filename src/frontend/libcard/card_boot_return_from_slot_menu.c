#include "common.h"
#include "frontend/libcard.h"

/* Destroy the slot menu and reopen the chooser with the menu's request in mode 0. */
void card_boot_return_from_slot_menu(CardSlotMenuState *menu) {
    card_boot_destroy_slot_selection_menu(NODE_HEADER(menu));
    init_card_boot_request_object(menu->request, CARD_REQUEST_MANAGE);
}
