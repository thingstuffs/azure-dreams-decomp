#include "common.h"
#include "frontend/card.h"
#include "frontend/libcard/slot_menu.h"
#include "shared/object_node.h"
#include "frontend/libcard/menu_callbacks.h"
#include "main/data.h"
#include "frontend/libcard_callbacks_api.h"
#include "frontend/libcard.h"
#include "frontend/libcard/state.h"





/* Takes the selected slot as the copy source and goes on to the choice of the destination; for a slot without a saved
 * game it shows a notice. */
void card_boot_select_copy_source_slot(CardSlotMenuState *menu) {
    s32 entry_id = menu->selected_slot;

    if (card_save_slot_metadata[entry_id].marker != 0) {
        menu->copy_source_slot = entry_id;
        card_boot_refresh_copy_slot_markers(menu);
        (NODE_HEADER(menu))->update_callback = card_boot_update_copy_destination_selection;
    } else {
        menu->saved_callback = card_boot_handle_slot_selection_input;
        card_boot_show_no_saved_game_notice(NODE_HEADER(menu));
        (NODE_HEADER(menu))->update_callback = card_boot_poll_status_and_dismiss_dialog;
    }
}
