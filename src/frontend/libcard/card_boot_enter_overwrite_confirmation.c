#include "common.h"
#include "frontend/libcard/save_menu.h"

#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"
#include "main/data.h"
#include "frontend/libcard/state.h"

/* Ask whether to overwrite the save; card_boot_handle_overwrite_answer then acts on the answer. */
void card_boot_enter_overwrite_confirmation(CardSaveMenuBody *menu) {
    menu->saved_callback = &card_boot_handle_overwrite_answer;
    card_boot_show_overwrite_confirmation(NODE_HEADER(menu), &menu->overwrite_answer);
    NODE_HEADER(menu)->update_callback = card_boot_poll_status_and_dismiss_dialog;
}
