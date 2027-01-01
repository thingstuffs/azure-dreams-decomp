#include "common.h"
#include "frontend/card/save_operation.h"
#include "frontend/card.h"

/* Keep the request so the load and management screen can return to the card chooser. */
void card_dev_set_slot_menu_request(CardSaveOperationBody *menu, struct ObjectNodeHeader *request) {
    menu->request = request;
}
