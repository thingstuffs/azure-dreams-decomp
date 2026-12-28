#include "common.h"
#include "frontend/card.h"
#include "frontend/libcard/state.h"
#include "frontend/libcard/menu_callbacks.h"
#include "frontend/libcard.h"
#include "frontend/libcard/resource.h"


/* If the selected slot holds a save, shows the loading progress and loads after a short wait; else shows the no saved
 * game notice. */
void card_boot_begin_selected_slot_load(CardSlotMenuState *menu)
{
    ObjectNodeHeader *parent;

    parent = NODE_HEADER(menu);
    if (card_save_slot_metadata[menu->selected_slot].marker != 0) {
        menu->countdown = 1;
        card_boot_show_loading_progress(parent, &menu->progress_dialog_active);
        menu->progress_dialog_active = 1;
        NODE_HEADER(menu)->update_callback = card_boot_wait_before_loading_slot;
    } else {
        menu->saved_callback = card_boot_handle_slot_selection_input;
        card_boot_show_no_saved_game_notice(parent);
        NODE_HEADER(menu)->update_callback = card_boot_poll_status_and_dismiss_dialog;
    }
}
