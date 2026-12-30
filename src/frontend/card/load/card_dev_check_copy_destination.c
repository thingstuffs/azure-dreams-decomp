#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "frontend/libcard/save_menu.h"
#include "frontend/card/save_slot.h"
#include "frontend/card/save.h"
#include "frontend/card/save_operation.h"
#include "shared/object_node.h"
#include "frontend/card/service.h"

/* Start copying only to an empty slot with at least three free blocks. Show the space warning for too little room or
 * the overwrite warning for an occupied destination. */
void card_dev_check_copy_destination(CardSaveOperationBody *base) {
    ObjectNodeHeader *node;
    s32 index;
    s32 free_blocks;

    index = base->entry_index;
    node = NODE_HEADER(base);
    if (card_slot_header_cache[index].marker == 0) {
        free_blocks = card_dev_get_remaining_block_summary();
        node = NULL;
        node = NODE_HEADER(base);
        if (free_blocks < CARD_SAVE_BLOCKS) {
            base->completion_callback = card_dev_handle_load_and_manage_input;
            card_dev_show_insufficient_space_card_advice(node);
        } else {
            card_dev_enter_copying_progress(base);
            return;
        }
    } else {
        base->completion_callback = refresh_save_slot_selection_and_resume_menu_input;
        card_dev_show_overwrite_protected_notice(node);
    }
    NODE_HEADER(base)->update_callback = card_dev_poll_status_and_dismiss_dialog;
}
