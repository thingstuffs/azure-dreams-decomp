#include "common.h"
#include "town/devkit.h"
#include "frontend/card/server_imports.h"
#include "frontend/card.h"

/* Set the card effect mode to 1, initialize the card server and open the chooser in mode 0 to load or manage saves. */
void start_card_dev_slot_screen_mode_zero(struct ObjectNodeHeader *request) {
    card_dev_effect_mode = 1;
    card_dev_init();
    card_dev_create_or_reset_chooser(request, CARD_REQUEST_MANAGE);
}
