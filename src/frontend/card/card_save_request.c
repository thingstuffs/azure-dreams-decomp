/* Store the caller's request node on the save menu. */

#include "common.h"
#include "frontend/card.h"

void card_boot_store_save_screen_request(CardSaveMenuBody *menu, struct ObjectNodeHeader *request) {
    menu->request = request;
}

void card_boot_forward_save_screen_request(CardSaveMenuBody *menu, struct ObjectNodeHeader *request) {
    card_boot_store_save_screen_request(menu, request);
}
