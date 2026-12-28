#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "frontend/libcard/save_menu.h"
#include "frontend/card/save_slot.h"
#include "frontend/card/save.h"
#include "frontend/card/save_operation.h"
#include "shared/object_node.h"
#include "frontend/card/service.h"



/* Chooses the next card operation and message callbacks from the selected slot header and table result. */
void card_dev_check_copy_destination(CardSaveOperationBody *base)
{
    ObjectNodeHeader *node;
    s32 index;
    s32 result;

    index = base->entry_index;
    node = NODE_HEADER(base);
    if (card_slot_header_cache[index].marker == 0) {
        result = card_dev_get_remaining_block_summary();
        node = 0;
        node = NODE_HEADER(base);
        if (result < 3) {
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
    NODE_HEADER(base)->update_callback = func_80405A64;
}
