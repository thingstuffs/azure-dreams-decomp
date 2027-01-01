#include "common.h"
#include "frontend/libcard.h"

/* Destroy the slot menu and reopen the chooser with the menu's request in mode 0. */
void card_boot_return_from_slot_menu(CardSlotMenuState *menu) {
    card_boot_destroy_slot_selection_menu(NODE_HEADER(menu));
    card_boot_create_or_reset_chooser(menu->request, CARD_REQUEST_MANAGE);
}
