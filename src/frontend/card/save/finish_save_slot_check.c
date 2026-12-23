#include "shared/object_node.h"
#include "frontend/card/save_image.h"
#include "frontend/card/save_operation.h"
#include "common.h"
#include "frontend/card.h"
#include "frontend/card/service.h"
#include "frontend/card/save.h"
#include "frontend/card/server_aliases.h"

/* Selects the next callback based on the operation result and clears the operation's state field. */
void finish_save_slot_check(CardSaveOperationBody *operation)
{
    void (*next_callback)();
    ObjectNodeHeader *object_base;
    s32 operation_result;

    operation_result = read_and_update_indexed_record(operation->entry_index, CARD_DEV_SAVE_WORK);
    object_base = NODE_HEADER(operation);
    if (operation_result == 0) {
        operation->completion_callback = handle_object_menu_input;
        card_dev_show_load_failure_notice(object_base);
        next_callback = install_pending_completion_callback;
    } else {
        card_dev_no_op_save(CARD_DEV_SAVE_WORK);
        next_callback = set_object_state_and_select_action;
    }
    (NODE_HEADER(operation))->update_callback = next_callback;
    reset_card_selection_state();
    operation->state = 0;
}
