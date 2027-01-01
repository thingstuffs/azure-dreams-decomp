#include "common.h"
#include "frontend/card.h"
#include "frontend/libcard/state.h"

#include "frontend/libcard/save_slot_files.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"
#include "main.h"

/* Starts the copy if the destination slot is empty and at least three blocks remain; else shows the no space or
 * overwrite protected notice. */
void card_boot_check_copy_destination(CardSlotMenuState *menu) {
    ObjectNodeHeader *header_context;
    s32 table_index;
    s32 free_blocks;

    table_index = menu->selected_slot;
    header_context = NODE_HEADER(menu);

    if (card_save_slot_metadata[table_index].marker == 0) {
        free_blocks = card_boot_get_remaining_block_summary();
        header_context = NULL;
        header_context = NODE_HEADER(menu);
        if (free_blocks < CARD_SAVE_BLOCKS) {
            menu->saved_callback = card_boot_resume_menu_after_slot_refresh;
            card_boot_show_no_space_card_notice(header_context);
        } else {
            enter_card_write_progress(menu);
            return;
        }
    } else {
        menu->saved_callback = card_boot_resume_menu_after_slot_refresh;
        card_boot_show_overwrite_protected_notice(header_context);
    }

    NODE_HEADER(menu)->update_callback = card_boot_poll_status_and_dismiss_dialog;
}
