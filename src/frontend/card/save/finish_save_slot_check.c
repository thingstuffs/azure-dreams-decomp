#include "shared/object_node.h"
#include "frontend/card/save_image.h"
#include "frontend/card/save_operation.h"
#include "common.h"
#include "frontend/card.h"
#include "frontend/card/service.h"
#include "frontend/card/save.h"
#include "frontend/card/server_aliases.h"

/* Selects the next callback based on the operation result and clears the operation's progress_dialog_active field. */
void card_dev_load_selected_save(CardSaveOperationBody *operation)
{
    void (*next_callback)();
    ObjectNodeHeader *object_base;
    s32 operation_result;

    operation_result = card_dev_read_save_and_rewrite_header(operation->entry_index, CARD_DEV_SAVE_WORK);
    object_base = NODE_HEADER(operation);
    if (operation_result == 0) {
        operation->completion_callback = card_dev_handle_load_and_manage_input;
        card_dev_show_load_failure_notice(object_base);
        next_callback = install_pending_completion_callback;
    } else {
        card_dev_no_op_save(CARD_DEV_SAVE_WORK);
        next_callback = card_dev_start_loaded_game_scene;
    }
    (NODE_HEADER(operation))->update_callback = next_callback;
    card_dev_recheck_selected_channel();
    operation->progress_dialog_active = 0;
}
