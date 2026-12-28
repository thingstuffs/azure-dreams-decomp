#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"

/*
 * Sets card_dev_effect_mode to one, runs card_dev_init, and creates or reuses the effect with
 * selector 0.
 */
void card_dev_open_file_management_chooser(struct ObjectNodeHeader *request) {
    card_dev_effect_mode = 1;
    card_dev_init();
    create_card_dev_chooser(request, 0);
}
