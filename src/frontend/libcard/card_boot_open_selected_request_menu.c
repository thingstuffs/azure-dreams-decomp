#include "common.h"
#include "frontend/libcard/card_chooser.h"

#include "frontend/libcard.h"
#include "frontend/libcard/interfaces.h"
/* Destroys the card chooser and opens the slot selection menu for mode 0, else the save slot menu, with the same
 * request. */
void card_boot_open_selected_request_menu(CardChooserBody *chooser) {
    s32 mode;

    card_boot_destroy_card_chooser(NODE_HEADER(chooser));
    mode = chooser->mode;
    if (mode == CARD_REQUEST_MANAGE) {
        card_boot_create_slot_selection_menu(chooser->request, 0);
        return;
    } else {
        card_boot_create_save_slot_menu(chooser->request, mode);
    }
}
