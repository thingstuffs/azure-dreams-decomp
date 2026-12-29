#include "common.h"
#include "frontend/libcard/save_menu.h"

#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"

/* Shows the progress dialog of a card write and starts the short wait before the write. */
void enter_card_write_progress(CardSlotMenuState *menu) {
    menu->countdown = 1;
    card_boot_show_copying_progress(NODE_HEADER(menu), &menu->progress_dialog_active);
    menu->progress_dialog_active = 1;
    NODE_HEADER(menu)->update_callback = &card_boot_wait_before_copying_slot;
}
