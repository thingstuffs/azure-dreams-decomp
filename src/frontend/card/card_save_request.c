/* Set and initialize the memory card save menu request. */

#include "common.h"
#include "frontend/card.h"



void card_boot_set_save_menu_request(CardSaveMenuBody *menu, struct ObjectNodeHeader *request) {
    menu->request = request;
}

void card_boot_initialize_save_menu_request(CardSaveMenuBody *menu, struct ObjectNodeHeader *request) {
    card_boot_set_save_menu_request(menu, request);
}
