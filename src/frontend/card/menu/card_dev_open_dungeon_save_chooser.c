#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"

/* Sets card_dev_effect_mode to 1, runs card_dev_init and opens the card slot screen in mode 2.
 */
void card_dev_open_dungeon_save_chooser(struct ObjectNodeHeader *request) {
    card_dev_effect_mode = 1;
    card_dev_init();
    card_dev_create_or_reset_chooser(request, CARD_REQUEST_DUNGEON_SAVE);
}
