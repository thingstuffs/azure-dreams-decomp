#include "common.h"
#include "frontend/card.h"
#include "frontend/card/load.h"


/* Pass the load screen and request to its initializer. */
void card_dev_forward_save_screen_request(CardDevLoadSlotScreen *screen, struct ObjectNodeHeader *request) {
    card_dev_store_save_screen_request(screen, request);
}
