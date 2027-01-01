#include "common.h"
#include "frontend/card/save_operation.h"
#include "frontend/card.h"

/* Invoke card_dev_set_slot_menu_request. */
void card_dev_forward_load_screen_request(CardSaveOperationBody *menu, struct ObjectNodeHeader *request) {
    card_dev_set_slot_menu_request(menu, request);
}
