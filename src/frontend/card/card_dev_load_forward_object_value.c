#include "common.h"
#include "frontend/card.h"
#include "frontend/card/load.h"


/* Forward the request node for storage on the save destination screen. */
void card_dev_forward_save_screen_request(CardDevSaveDestinationScreen *screen, struct ObjectNodeHeader *request) {
    card_dev_store_save_screen_request(screen, request);
}
