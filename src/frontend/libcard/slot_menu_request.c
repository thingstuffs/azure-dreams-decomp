/* Store the caller's request node on the slot menu. */
#include "common.h"
#include "frontend/card.h"
#include "frontend/libcard/slot_menu.h"
static void card_boot_store_slot_menu_request(CardSlotMenuState *menu, struct ObjectNodeHeader *request) {
    menu->request = request;
}

/* Calls card_boot_store_slot_menu_request with the menu and the request. */
void card_boot_forward_load_and_manage_screen_request(struct CardSlotMenuState *menu,
                                                      struct ObjectNodeHeader *request) {
    card_boot_store_slot_menu_request(menu, request);
}
