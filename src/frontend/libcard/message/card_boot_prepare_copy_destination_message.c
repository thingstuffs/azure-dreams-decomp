#include "common.h"
#include "frontend/card.h"
#include "frontend/libcard/state.h"

#include "modules/main_server_ship_interfaces.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"
#include "main.h"



/* Selects a record update based on its table entry and status and assigns data pointers. */
void card_boot_prepare_copy_destination_message(CardSlotMenuState *menu)
{
    void *header_context;
    s32 table_index;
    s32 status;

    table_index = menu->selected_slot;
    header_context = NODE_HEADER(menu);

    if (card_save_slot_metadata[table_index].marker == 0) {
        status = card_boot_get_remaining_block_summary();
        header_context = 0;
        header_context = NODE_HEADER(menu);
        if (status < 3) {
            menu->saved_callback = card_boot_resume_menu_after_slot_refresh;
            card_boot_show_no_space_card_notice(header_context);
        } else {
            card_boot_enter_copying_progress(menu);
            return;
        }
    } else {
        menu->saved_callback = card_boot_resume_menu_after_slot_refresh;
        card_boot_show_overwrite_protected_notice(header_context);
    }

    NODE_HEADER(menu)->update_callback = card_boot_poll_status_and_dismiss_dialog;
}
