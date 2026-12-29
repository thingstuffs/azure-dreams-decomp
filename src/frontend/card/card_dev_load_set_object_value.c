#include "common.h"
#include "frontend/card.h"
#include "frontend/card/load.h"

/* Retain the request node for return to the card chooser. */
void card_dev_store_save_screen_request(CardDevSaveDestinationScreen *screen, struct ObjectNodeHeader *request) {
    screen->request = request;
}
