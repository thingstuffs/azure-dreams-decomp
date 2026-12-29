#include "common.h"
#include "frontend/libcard.h"
/* Release the save menu and restart the card chooser with the same request and mode. */
void card_boot_return_from_save_menu(CardSaveMenuBody *menu) {
    card_boot_remove_save_menu(NODE_HEADER(menu));
    init_card_boot_request_object(menu->request, menu->mode);
}
