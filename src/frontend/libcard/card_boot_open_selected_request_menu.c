#include "common.h"
#include "frontend/libcard/card_chooser.h"

#include "frontend/libcard.h"
#include "frontend/libcard/interfaces.h"
/* Updates the record using its current mode and stored value. */
void card_boot_open_selected_request_menu(CardChooserBody *chooser) {
    s32 mode;

    card_boot_destroy_card_chooser(NODE_HEADER(chooser));
    mode = chooser->mode;
    if (mode == 0) {
        card_boot_create_slot_selection_menu(chooser->request, 0);
        return;
    } else {
        card_boot_create_save_slot_menu(chooser->request, mode);
    }
}
